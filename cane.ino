#include <Wire.h>
#include <U8g2lib.h>

HardwareSerial US100Serial(2);

#define US100_RX 18
#define US100_TX 19

#define SDA_PIN 22
#define SCL_PIN 21

#define MOTOR_PIN 23
#define BUZZER_PIN 33

#define MPU_ADDR 0x68

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(
  U8G2_R0,
  U8X8_PIN_NONE,
  SCL_PIN,
  SDA_PIN
);

float distance_cm = 0;
float angleX = 0;

void clearUS100() {
  while (US100Serial.available()) {
    US100Serial.read();
  }
}

void setupMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission(true);
}

float readAngle() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU_ADDR, 6, true);

  int16_t AcX = Wire.read() << 8 | Wire.read();
  int16_t AcY = Wire.read() << 8 | Wire.read();
  int16_t AcZ = Wire.read() << 8 | Wire.read();

  float ay = AcY / 16384.0;
  float az = AcZ / 16384.0;

  float angle = atan2(ay, az) * 180.0 / PI;

  return angle;
}

bool readDistance() {

  clearUS100();

  US100Serial.write(0x55);

  unsigned long t = millis();

  while (US100Serial.available() < 2) {
    if (millis() - t > 200) {
      return false;
    }
  }

  byte highByte = US100Serial.read();
  byte lowByte  = US100Serial.read();

  int distance_mm = highByte * 256 + lowByte;

  if (distance_mm > 20 && distance_mm < 4500) {
    distance_cm = distance_mm / 10.0;
    return true;
  }

  return false;
}

void drawOLED(bool distanceOK) {

  u8g2.clearBuffer();

  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 12, "US100 + MPU6050");

  u8g2.setCursor(0, 34);

  if (distanceOK) {
    u8g2.print("Dist: ");
    u8g2.print(distance_cm, 1);
    u8g2.print(" cm");
  } else {
    u8g2.print("US100 Error");
  }

  u8g2.setCursor(0, 58);
  u8g2.print("Angle: ");
  u8g2.print(angleX, 1);

  u8g2.sendBuffer();
}

void setup() {

  Serial.begin(115200);

  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(MOTOR_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);

  u8g2.begin();

  setupMPU();

  US100Serial.begin(9600, SERIAL_8N1, US100_RX, US100_TX);

  delay(1000);

  Serial.println("SYSTEM START");
}

void loop() {

  bool distanceOK = readDistance();

  angleX = readAngle();

  // MOTOR CONTROL
  if (distanceOK && distance_cm <= 50.0) {
    digitalWrite(MOTOR_PIN, HIGH);
  } else {
    digitalWrite(MOTOR_PIN, LOW);
  }

  // BUZZER CONTROL
  if (angleX >= -5.0 && angleX <= 5.0) {
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }

  drawOLED(distanceOK);

  Serial.print("Distance: ");

  if (distanceOK) {
    Serial.print(distance_cm);
    Serial.print(" cm");
  } else {
    Serial.print("ERROR");
  }

  Serial.print(" | Angle: ");
  Serial.println(angleX);

  delay(150);
}