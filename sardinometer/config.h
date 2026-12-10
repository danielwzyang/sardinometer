#define VERBOSE false

#define SDA_PIN 8 // blue wire (data)
#define SCL_PIN 9 // yellow wire (clock)

#define TOF_RES 64

#define BMP_FREQ 5
#define BMP_MS (1000 / BMP_FREQ)
#define TOF_FREQ 1
#define TOF_MS (1000 / TOF_FREQ)

#define FLOORS 11
#define UNDEFINED_FLOOR 0
#define UNDEFINED_FLOOR_INDEX -1

#define HISTORY_MS 3000 // last 3 seconds
#define HISTORY_SIZE (HISTORY_MS / BMP_MS)

#define ELEVATOR_HEIGHT_MM 3048 // ~10 ft
#define MIN_BLOCKED_HEIGHT_MM 914 // 3 ft
#define MAX_DISTANCE_MM (ELEVATOR_HEIGHT_MM - MIN_BLOCKED_HEIGHT_MM) // ~7 ft

// thresholds picked based on testing
#define STATIONARY_THRES 0.035 // max change in pressure over 3s when sir dean is still (hPa)
#define DIRECTION_THRES 0.02 // min change in pressure over 1s to find sir dean's moving direction (hPa)
#define DIRECTION_MS 1000
#define DIRECTION_SAMPLES (DIRECTION_MS / BMP_MS)

#define WIFI_SSID "cooper"
#define WIFI_PASSWORD "coopercu"

#define UPDATE_MS 2000 // update supabase every 2 seconds

#define SUPABASE_URL "https://fmafdmexgjiitxppgzbb.supabase.co/rest/v1/elevator_status?id=eq.1"
#define ELEVATOR_ID 1

// gts root r4 cert (pem)
static const char* SUPABASE_ROOT_CA = R"EOF(
-----BEGIN CERTIFICATE-----
MIICCTCCAY6gAwIBAgINAgPlwGjvYxqccpBQUjAKBggqhkjOPQQDAzBHMQswCQYD
VQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2VzIExMQzEUMBIG
A1UEAxMLR1RTIFJvb3QgUjQwHhcNMTYwNjIyMDAwMDAwWhcNMzYwNjIyMDAwMDAw
WjBHMQswCQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2Vz
IExMQzEUMBIGA1UEAxMLR1RTIFJvb3QgUjQwdjAQBgcqhkjOPQIBBgUrgQQAIgNi
AATzdHOnaItgrkO4NcWBMHtLSZ37wWHO5t5GvWvVYRg1rkDdc/eJkTBa6zzuhXyi
QHY7qca4R9gq55KRanPpsXI5nymfopjTX15YhmUPoYRlBtHci8nHc8iMai/lxKvR
HYqjQjBAMA4GA1UdDwEB/wQEAwIBhjAPBgNVHRMBAf8EBTADAQH/MB0GA1UdDgQW
BBSATNbrdP9JNqPV2Py1PsVq8JQdjDAKBggqhkjOPQQDAwNpADBmAjEA6ED/g94D
9J+uHXqnLrmvT/aDHQ4thQEd0dlq7A/Cr8deVl5c1RxYIigL9zC2L7F8AjEA8GE8
p/SgguMh1YQdc4acLa/KNJvxn7kjNuK8YAOdgLOaVsjh4rsUecrNIdSUtUlD
-----END CERTIFICATE-----
)EOF";
