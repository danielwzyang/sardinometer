#define SDA_PIN 8 // blue wire (data)
#define SCL_PIN 9 // yellow wire (clock)

#define TOF_RES 64

#define BMP_FREQ 5
#define BMP_MS (1000 / BMP_FREQ)
#define TOF_FREQ 1
#define TOF_MS (1000 / TOF_FREQ)

#define FLOORS 11
#define UNDEFINED_FLOOR 0

#define HISTORY_MS 3000 // last 3 seconds
#define HISTORY_SIZE (HISTORY_MS / BMP_MS)
#define STATIONARY_THRES 0.035 // experimental max change in pressure when sir dean is still (hPa)

#define WIFI_SSID "cooper"
#define WIFI_PASSWORD "coopercu"
