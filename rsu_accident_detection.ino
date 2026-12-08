#include <Wire.h>
#include <TinyGPSPlus.h>

const char* EMERGENCY_NUMBER = "+91XXXXXXXXXX";
const float IMPACT_THRESHOLD_G = 2.5;
const unsigned long CANCEL_WINDOW_MS = 10000;
const unsigned long COOLDOWN_MS = 60000;

const int BUZZER_PIN = 25;
const int CANCEL_PIN = 4;
const int GPS_RX = 16, GPS_TX = 17;
const int GSM_RX = 26, GSM_TX = 27;

const uint8_t MPU_ADDR = 0x68;
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
HardwareSerial gsmSerial(1);

unsigned long lastAlertTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(CANCEL_PIN, INPUT_PULLUP);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(21, 22);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  gsmSerial.begin(9600, SERIAL_8N1, GSM_RX, GSM_TX);

  delay(3000);
  sendAT("AT");
  sendAT("AT+CMGF=1");
  Serial.println("RSU ready.");
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  float g = readTotalG();

  if (g > IMPACT_THRESHOLD_G && millis() - lastAlertTime > COOLDOWN_MS) {
    Serial.print("Impact detected: ");
    Serial.print(g);
    Serial.println(" g");

    if (!cancelledByUser()) {
      sendEmergencyAlert(g);
      lastAlertTime = millis();
    } else {
      Serial.println("Alert cancelled by user.");
    }
  }
  delay(50);
}

float readTotalG() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)6, (uint8_t)true);

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();

  float x = ax / 16384.0;
  float y = ay / 16384.0;
  float z = az / 16384.0;
  return sqrt(x * x + y * y + z * z);
}

bool cancelledByUser() {
  unsigned long start = millis();
  while (millis() - start < CANCEL_WINDOW_MS) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(150);
    digitalWrite(BUZZER_PIN, LOW);
    delay(150);
    if (digitalRead(CANCEL_PIN) == LOW) {
      return true;
    }
  }
  return false;
}

void sendEmergencyAlert(float g) {
  digitalWrite(BUZZER_PIN, HIGH);

  String msg = "ACCIDENT DETECTED! Impact: " + String(g, 1) + " g. ";
  if (gps.location.isValid()) {
    msg += "Location: https://maps.google.com/?q=";
    msg += String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  } else {
    msg += "GPS location not available.";
  }

  Serial.println("Sending SMS: " + msg);

  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(EMERGENCY_NUMBER);
  gsmSerial.println("\"");
  delay(1000);
  gsmSerial.print(msg);
  delay(500);
  gsmSerial.write(26);
  delay(5000);

  Serial.println("Alert sent.");
  digitalWrite(BUZZER_PIN, LOW);
}

void sendAT(const char* cmd) {
  gsmSerial.println(cmd);
  delay(500);
  while (gsmSerial.available()) {
    Serial.write(gsmSerial.read());
  }
}
