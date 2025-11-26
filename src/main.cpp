#include <ModbusMaster.h>
#include <FirebaseESP32.h>
#include <WiFi.h>
#include <time.h>

// --------------------------------------------------------------
// USER CONFIGURATION
// --------------------------------------------------------------
#define WIFI_SSID "xxxxxxxxxxxxxxxxxxxx"
#define WIFI_PASSWORD "xxxxxxxxxxxxxxxxxxxx"

#define API_KEY "xxxxxxxxxxxxxxxxxxxxx"
#define DB_URL "www.example.com"

// --------------------------------------------------------------
#define nextion_tx 18
#define nextion_rx 19
#define modbus_rx 16
#define modbus_tx 17

ModbusMaster node;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// --------------------------------------------------------------
// NON-BLOCKING TIMERS
// --------------------------------------------------------------
unsigned long lastRead = 0;
const unsigned long readInterval = 1000; // 1 sec

unsigned long lastHourlyLog = 0;
const unsigned long hourlyInterval = 3600000UL; // 1 hour

// --------------------------------------------------------------
const float VOLTAGE_HIGH = 230.0;
const float VOLTAGE_LOW = 210.0;

// --------------------------------------------------------------
float currentVal = 0.0;
float voltageVal = 0.0;
float freqVal = 0.0;

// --------------------------------------------------------------
// Convert two registers → float
// --------------------------------------------------------------
float regsToFloat(uint16_t hi, uint16_t lo)
{
  uint32_t raw = ((uint32_t)hi << 16) | lo;
  float f;
  memcpy(&f, &raw, sizeof(f));
  return f;
}

// --------------------------------------------------------------
String getDateKey()
{
  time_t nowSec = time(nullptr);
  struct tm *tm_struct = localtime(&nowSec);

  char buf[20];
  sprintf(buf, "%02d-%02d-%04d",
          tm_struct->tm_mday,
          tm_struct->tm_mon + 1,
          tm_struct->tm_year + 1900);
  return String(buf);
}
// --------------------------------------------------------------
String getHourMinuteKey()
{
  time_t nowSec = time(nullptr);
  struct tm *tm_struct = localtime(&nowSec);

  char buf[10];
  sprintf(buf, "%02d-%02d", tm_struct->tm_hour, tm_struct->tm_min);
  return String(buf);
}

// --------------------------------------------------------------
void appendHistory(float v, float c, float f)
{
  String dateKey = getDateKey();
  String timeKey = getHourMinuteKey();
  String logPath = "/log/" + dateKey + "/" + timeKey;

  String existing = String(v, 2) + "-" + String(c, 2) + "|" + String(f, 2) + "+";
  Firebase.RTDB.setString(&fbdo, logPath, existing);
}

// --------------------------------------------------------------
// SETUP
// --------------------------------------------------------------
void setup()
{
  Serial.begin(115200);

  // MODBUS
  node.begin(1, Serial2);
  Serial2.begin(19200, SERIAL_8E1, modbus_rx, modbus_tx);

  // NEXTION
  Serial1.begin(9600, SERIAL_8N1, nextion_rx, nextion_tx);

  // WIFI
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi Connected!");

  // ----------------------------------------------------------
  // FIREBASE INIT (IMPORTANT!!)
  // ----------------------------------------------------------
  config.api_key = API_KEY;
  config.database_url = DB_URL;

  // Required for RTDB only (anonymous sign-in)
  auth.user.email = "";
  auth.user.password = "";

  // Inisialisasi firebase
  Firebase.begin(DB_URL, API_KEY);
  Firebase.reconnectWiFi(true);
  Firebase.setReadTimeout(fbdo, 1000 * 60);
  Firebase.setwriteSizeLimit(fbdo, "tiny");
  Firebase.setFloatDigits(2);

  Serial.println("Firebase Ready");

  // ----------------------------------------------------------
  // NTP
  // ----------------------------------------------------------
  configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  Serial.println("NTP sync started");
}

// --------------------------------------------------------------
// LOOP
// --------------------------------------------------------------
void loop()
{
  unsigned long now = millis();

  // 1 second realtime update
  if (now - lastRead >= readInterval)
  {
    lastRead = now;

    // --- MODBUS READ ---
    uint8_t voltresult = node.readHoldingRegisters(3035, 2);
    if (voltresult == node.ku8MBSuccess)
    {
      // currentVal = regsToFloat(node.getResponseBuffer(0), node.getResponseBuffer(1));
      uint16_t highWord = node.getResponseBuffer(0); // register 3035
      uint16_t lowWord = node.getResponseBuffer(1);  // register 3036
      uint32_t raw = ((uint32_t)highWord << 16) | lowWord;

      // Konversi ke float IEEE754
      float val;
      memcpy(&val, &raw, sizeof(val));
      voltageVal = val;
    }

    uint8_t currresult = node.readHoldingRegisters(2999, 2);

    if (currresult == node.ku8MBSuccess)
    {
      uint16_t highWord = node.getResponseBuffer(0); // register 2999
      uint16_t lowWord = node.getResponseBuffer(1);  // register 3000
      uint32_t raw = ((uint32_t)highWord << 16) | lowWord;

      // Konversi ke float IEEE754
      float cur;
      memcpy(&cur, &raw, sizeof(cur));
      currentVal = cur;
    }

    uint8_t freqresult = node.readHoldingRegisters(3109, 2);
    if (freqresult == node.ku8MBSuccess)
    {
      uint16_t highWord = node.getResponseBuffer(0); // register 3109
      uint16_t lowWord = node.getResponseBuffer(1);  // register 3110
      uint32_t raw = ((uint32_t)highWord << 16) | lowWord;

      // Konversi ke float IEEE754
      float f;
      memcpy(&f, &raw, sizeof(f));
      freqVal = f;
    }

    // TEST MODE: random values
    // currentVal = random(10, 49 + 1) / 10.0;
    // voltageVal = random(2008, 2309 + 1) / 10.0;
    // freqVal = random(500, 506 + 1) / 10.0;

    Serial.println("----- REALTIME -----");
    Serial.printf("Current : %.2f\n", currentVal);
    Serial.printf("Voltage : %.2f\n", voltageVal);
    Serial.printf("Freq    : %.2f\n", freqVal);

    if (WiFi.status() == WL_CONNECTED)
    {
      // --- SEND REALTIME TO FIREBASE ---
      String parent = "/realtime";

      Firebase.RTDB.setFloat(&fbdo, parent + "/current", currentVal);
      Firebase.RTDB.setFloat(&fbdo, parent + "/voltage", voltageVal);
      Firebase.RTDB.setFloat(&fbdo, parent + "/freq", freqVal);
      Firebase.RTDB.setBool(&fbdo, parent + "/state", true);
      Firebase.RTDB.setString(&fbdo, parent + "/date", getDateKey());
      Firebase.RTDB.setString(&fbdo, parent + "/time", getHourMinuteKey());
      // ----------------------------------------------------------
      // HOURLY LOG
      // ----------------------------------------------------------
      if (millis() - lastHourlyLog >= hourlyInterval)
      {
        appendHistory(voltageVal, currentVal, freqVal);
        Serial.println("Hourly history logged.");
        lastHourlyLog = millis();
      }

      // ----------------------------------------------------------
      // ABNORMAL VOLTAGE LOG
      // ----------------------------------------------------------
      if (voltageVal > VOLTAGE_HIGH || voltageVal < VOLTAGE_LOW)
      {
        appendHistory(voltageVal, currentVal, freqVal);
        Serial.println("⚠ Abnormal voltage logged!");
      }
    }
  }
}
