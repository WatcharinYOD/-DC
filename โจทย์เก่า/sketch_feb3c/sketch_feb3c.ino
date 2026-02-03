#include <WiFi.h>
#include <MQTT.h>

/* ================= WiFi ================= */
const char ssid[] = "@Game_WiFi";
const char pass[] = "WCR@2025#Game!";

/* ================= MQTT ================= */
const char mqtt_broker[] = "test.mosquitto.org";
const int  MQTT_PORT = 1883;
const char mqtt_client_id[] = "group11_lab_final";

/* ================= Topic ================= */
const char topic_control[] = "group11/control";
const char topic_ldr[]     = "group11/ldr";
const char topic_motor[]   = "group11/motor";
const char topic_led1[]    = "group11/led1";
const char topic_led2[]    = "group11/led2";

/* ================= Pin ================= */
#define LDR_PIN     32
#define MOTOR_PIN   27
#define LED1_PIN    18
#define LED2_PIN    19

/* ================= Variable ================= */
WiFiClient net;
MQTTClient client;

int ldrValue = 0;
bool emergencyStop = false;   // สถานะ Emergency
bool motorState = false;      // true = หมุน

unsigned long lastPublish = 0;

/* ================= MQTT Callback ================= */
void messageReceived(String &topic, String &payload) {

  // ปุ่ม Emergency Stop จาก Dashboard
  if (topic == topic_control && payload == "STOP") {
    emergencyStop = true;
  }

  // ปุ่ม Reset ระบบ
  if (topic == topic_control && payload == "RESET") {
    emergencyStop = false;
  }
}

/* ================= Connect ================= */
void connect() {
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  while (!client.connect(mqtt_client_id)) {
    delay(500);
  }

  client.subscribe(topic_control);
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(9600);

  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);

  // สถานะเริ่มต้น
  digitalWrite(MOTOR_PIN, LOW);
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);

  WiFi.begin(ssid, pass);
  client.begin(mqtt_broker, MQTT_PORT, net);
  client.onMessage(messageReceived);

  connect();
}

/* ================= LOOP ================= */
void loop() {
  client.loop();

  if (!client.connected()) {
    connect();
  }

  /* ===== อ่านค่า LDR ===== */
  ldrValue = analogRead(LDR_PIN);

  /* ===== Logic การควบคุม ===== */
  if (emergencyStop) {
    // Emergency Stop → หยุดทุกอย่าง
    motorState = false;
  }
  else {
    // เงื่อนไขจากโจทย์
    if (ldrValue < 300) {
      motorState = true;
    } else {
      motorState = false;
    }
  }

  /* ===== ควบคุมมอเตอร์ ===== */
  digitalWrite(MOTOR_PIN, motorState ? HIGH : LOW);

  /* ===== ควบคุม LED ===== */
  if (motorState) {
    digitalWrite(LED1_PIN, HIGH); // มอเตอร์หมุน
    digitalWrite(LED2_PIN, LOW);
  } else {
    digitalWrite(LED1_PIN, LOW);  // มอเตอร์หยุด
    digitalWrite(LED2_PIN, HIGH);
  }

  /* ===== ส่งข้อมูลไป MQTT ทุก 1 วินาที ===== */
  if (millis() - lastPublish > 1000) {
    lastPublish = millis();

    client.publish(topic_ldr, String(ldrValue));
    client.publish(topic_motor, motorState ? "หมุน" : "หยุด");
    client.publish(topic_led1, digitalRead(LED1_PIN) ? "ON" : "OFF");
    client.publish(topic_led2, digitalRead(LED2_PIN) ? "ON" : "OFF");
  }
}
