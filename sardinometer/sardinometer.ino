#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include <Adafruit_BMP5xx.h>
#include <SparkFun_VL53L5CX_Library.h>
#include <ArduinoJson.h>

#include <config.h>
#include <secrets.h>


SparkFun_VL53L5CX tof;
VL53L5CX_ResultsData tofData;

Adafruit_BMP5xx barometer;

float heights[FLOORS] = {0.00, 4.10, 8.87, 12.54, 15.44, 19.92, 24.32, 28.66, 32.48, 36.57, 41.00};
int floor_numbers[FLOORS] = {-2, -1, 1, 2, 3, 4, 5, 6, 7, 8, 9};

int base_floor_index = 2; // esp starts up on ground floor
float base_pressure = 0;

float history[HISTORY_SIZE] = {0}; // ring buffer
unsigned int sample_index = 0;
unsigned int samples_taken = 0;

int floor_index = UNDEFINED_FLOOR_INDEX;
int direction = 0;
bool grid[TOF_RES] = {0};

unsigned long prev_millis_bmp = 0;
unsigned long prev_millis_tof = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("\nConnecting to Wifi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");

  Serial.println("Initializing ToF (up to 10s)");
  if (!tof.begin()) {
    Serial.println("ToF not found");
    while (1) ;
  }

  tof.setResolution(TOF_RES);
  tof.setRangingFrequency(TOF_FREQ);
  tof.setRangingMode(SF_VL53L5CX_RANGING_MODE::CONTINUOUS);
  tof.startRanging();

  Serial.println("ToF setup complete");

  if (!barometer.begin(BMP5XX_ALTERNATIVE_ADDRESS, &Wire)) {
    Serial.println("Barometer not found");
    while (1) ;
  }

  // reduce overhead since we don't need temp
  barometer.setTemperatureOversampling(BMP5XX_OVERSAMPLING_1X);
  // average 8 consecutive samples to reduce noise
  barometer.setPressureOversampling(BMP5XX_OVERSAMPLING_8X);

  Serial.println("Calibrating barometer (3s)");
  // flush faulty readings (usually the first few)
  for (int i = 0; i < 10; i++) {
    barometer.readPressure();
    delay(50);
  }

  // get average for base pressure
  float sum = 0;
  int n = 2000 / BMP_MS;
  for (int i = 0; i < n; i++) {
    sum += barometer.readPressure();
    delay(BMP_MS);
  }
  base_pressure = sum / n;
  Serial.printf("Starting base pressure: %.2f hPa\n", base_pressure);

  prev_millis_bmp = millis();
  prev_millis_tof = millis();
  
  // repeating task to update supabase
  // 16 * 1024 = 16 kib reserved
  // first NULL is value passed to uploadTask(void* arg); we dont use arg
  // 1 is priority, loop() is also priority 1
  // second NULL is handler we don't need
  // 0 is running task on core 0; loop() is core 1
  xTaskCreatePinnedToCore(uploadTask, "uploadTask", 16 * 1024, NULL, 1, NULL, 0);
}

void add_sample(float pressure) {
  history[sample_index] = pressure;
  sample_index = (sample_index + 1) % HISTORY_SIZE;
  if (samples_taken < HISTORY_SIZE) samples_taken++;
}

float getRelativeHeight(float pressure) {
  return 44330.0 * (1.0 - pow(pressure / base_pressure, 0.1903));
}

int getFloorIndex(float height) {
  float min_dist = 1000; // arbitrary big number
  int best_floor = UNDEFINED_FLOOR_INDEX;

  for (int i = 0; i < FLOORS; i++) {
    float dist = fabs(heights[i] - height);
    if (dist < min_dist) {
      min_dist = dist;
      best_floor = i;
    }
  }

  return best_floor;
}

int getDisplayFloor() {
  return (floor_index != UNDEFINED_FLOOR_INDEX) ? floor_numbers[floor_index] : UNDEFINED_FLOOR;
}

bool getTOFData() {
  if (tof.isDataReady()) {
    tof.getRangingData(&tofData);

    for (int i = 0; i < TOF_RES; i++) {
      // each reading has a status code reporting info like confidence level
      // 5 is best, 9 is okay
      bool confident = tofData.target_status[i] == 5 || tofData.target_status[i] == 9;
      // nb_target_detected is 0 if no light bounced back
      bool detected = tofData.nb_target_detected[i] > 0;
      bool valid = confident && detected && tofData.distance_mm[i] > 0;
      grid[i] = valid && tofData.distance_mm[i] < MAX_DISTANCE_MM;
    }

    return true;
  }

  return false;
}

void printTOFData() {
  Serial.print("["); 
  for (int i = 0; i < TOF_RES; i++) {
    Serial.print(tofData.distance_mm[i]);
    if (i != TOF_RES - 1) Serial.print(",");
  }
  Serial.println("]");
}

void updateSupabase() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Not connected to WiFi, can't send PATCH");
    return;
  }

  int congestion = 0; 
  for (int i = 0; i < TOF_RES; i++) {
    congestion += (int) grid[i];
  }
  
  congestion = (congestion * 100) / TOF_RES;

  JsonDocument payload;

  payload["congestion"] = congestion;
  payload["floor"] = getDisplayFloor();
  payload["direction"] = direction;

  JsonArray json_grid = payload["grid"].to<JsonArray>();
  for (size_t i = 0; i < TOF_RES; i++)
    json_grid.add(grid[i]);
  
  String body;
  serializeJson(payload, body);
  
  static WiFiClientSecure client;
  static HTTPClient http;
  client.setCACert(SUPABASE_ROOT_CA);
  http.setReuse(true);
  
  if (!http.begin(client, SUPABASE_URL)) {
    Serial.println("HTTPClient begin() failed");
    return;
  }

  http.addHeader("apikey", SUPABASE_SECRET_KEY);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Prefer", "return=minimal");

  int code = http.PATCH(body);

  if (code > 0) {
    Serial.printf("PATCH code: %d\n", code);
  } else {
    Serial.printf("PATCH failed: %s\n", http.errorToString(code).c_str());
  }
  
  http.end();
}

// freertos is the os that runs on the esp
// signature requires void* arg even though we aren't using it
void uploadTask(void* arg) {
  while (true) {
    updateSupabase();
    vTaskDelay(pdMS_TO_TICKS(UPDATE_MS)); // only pause this task so other tasks can run e.g. barometer, tof
  }
}

void loop() {
  unsigned long cur_millis = millis();
  if (cur_millis - prev_millis_bmp >= BMP_MS) {
    float pressure = barometer.readPressure();
    prev_millis_bmp += BMP_MS;
    add_sample(pressure);

    if (samples_taken == HISTORY_SIZE) {
      float min_pressure = 5000; // arbitrary big number
      float max_pressure = -5000;
      float mean_pressure = 0;

      for (int i = 0; i < HISTORY_SIZE; i++) {
        min_pressure = min(min_pressure, history[i]);
        max_pressure = max(max_pressure, history[i]);
        mean_pressure += history[i];
      }

      mean_pressure /= HISTORY_SIZE;

      if (max_pressure - min_pressure < STATIONARY_THRES) {
        // not moving, set base pressure
        float mean_height = heights[base_floor_index] + getRelativeHeight(mean_pressure);
        base_floor_index = getFloorIndex(mean_height);
        base_pressure = mean_pressure;    
        direction = 0;
      } else {
        // moving, find direction
        // look at sample from before
        int newest = (int) sample_index - 1;
        int before = (newest - DIRECTION_SAMPLES + HISTORY_SIZE) % HISTORY_SIZE;

        float pressure_change = pressure - history[before];
        if (pressure_change < -DIRECTION_THRES) direction = 1; // pressure dropping (up)
        else if (pressure_change > DIRECTION_THRES) direction = -1; // pressure increasing (down)
      }
    }

    float relative_height = getRelativeHeight(pressure);
    float height = relative_height + heights[base_floor_index];
    floor_index = getFloorIndex(height);
    if (VERBOSE) {
      Serial.printf("pressure = %.2f hPa\n", pressure);
      Serial.printf("base pressure = %.2f hPa\n", base_pressure);
      Serial.printf("relative height = %.2f meters\n", relative_height);
      Serial.printf("height above LL2 = %.2f meters\n", height);
      Serial.printf("floor = %d\n", getDisplayFloor());
      Serial.printf("direction = %d\n", direction);
    }
  }

  if (cur_millis - prev_millis_tof >= TOF_MS && getTOFData()) {
    prev_millis_tof += TOF_MS;
    if (VERBOSE) printTOFData();
  }
}
