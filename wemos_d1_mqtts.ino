/*
  format ID tiap perangkat menyesuaiakan nama simpang dan posisi tiang
  


*/

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <WiFiClientSecure.h>

// Konfigurasi WiFi
const char* ssid = "GRAHA PRIMA";
const char* password = "bismillah2025";

// const char* ssid = "CC2025";
// const char* password = "bidtiK123";

// bedakan ID_TIANG dan SIMPANG untuk tiap device 
// #define ID_TIANG "3"
// #define SIMPANG  "jihad"

#define ID_TIANG "8"
#define SIMPANG  "tanray"

// #define ID_TIANG "3"
// #define SIMPANG  "tanhul"

// Konfigurasi broker MQTT
const char* mqtt_server = "sffe8440.ala.asia-southeast1.emqxsl.com";
const int mqtt_port = 8883;

const char* mqtt_topic = "grahaprima2026/" SIMPANG "/" ID_TIANG;
const char* mqtt_client_id = SIMPANG "Client" ID_TIANG; // agar tiap client punya ID unik 

const char* emqx_username = "wemos-tlc-combo";
const char* emqx_password = "wemostlccombo";

const char fingerprint[] PROGMEM = "94:3F:FB:BF:41:59:EF:CA:D8:23:4C:F7:DA:F5:27:04:84:2D:22:AD";

// Inisialisasi WiFi & MQTT client
WiFiClientSecure espClient;
PubSubClient client(espClient);

Adafruit_INA219 ina219;

float batteryCapacity_Ah = 100.0;
float remainingCapacity_Ah = 100.0;
unsigned long lastMillis = 0;

float maxTegangan = 14;
float minTegangan = 10;

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi terkoneksi");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke MQTT...");
    if (client.connect(mqtt_client_id, emqx_username, emqx_password)) {
      Serial.println("connected to EMQX V5!");
    } else {
      Serial.print("gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi 5 detik");

      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.print("client ID: ");
  Serial.println(mqtt_client_id);
  Serial.print("topic: ");
  Serial.println(mqtt_topic);
  setup_wifi();

  espClient.setFingerprint(fingerprint);

  client.setServer(mqtt_server, mqtt_port);

  // sensor219.begin();
  if (!ina219.begin()) {
    Serial.println("Gagal menemukan INA219. Cek koneksi!");
    while (1) { delay(10); }
  }

  Serial.println("INA219 berhasil diinisialisasi");

  lastMillis = millis();
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  float dt_h = (now - lastMillis) / 3600000.0;
  lastMillis = now;

  float tegangan  = 0;   // 11.5 - 13.0 V
  float arus      = 0;    // 0.5 - 2.5 A
  float power     = 0;  
  // float kapasitas = 0;  

  tegangan  = ina219.getBusVoltage_V();   // 11.5 - 13.0 V
  // arus      = ina219.getCurrent_mA() / 1000.0;    // 0.5 - 2.5 A
  arus      = ina219.getCurrent_mA();    // 0.5 - 2.5 A
  power = tegangan * (arus/1000);   

  remainingCapacity_Ah -= arus * dt_h;
  if (remainingCapacity_Ah < 0) remainingCapacity_Ah = 0;
  if (remainingCapacity_Ah > batteryCapacity_Ah) remainingCapacity_Ah = batteryCapacity_Ah;

  float socPercent = ( (tegangan - minTegangan) / (maxTegangan - minTegangan) ) * 100.0;

  // if (tegangan > 14.4) {
  //   remainingCapacity_Ah = batteryCapacity_Ah;
  //   socPercent = 100.0;
  // }
  // if (tegangan < 11.0) {
  //   remainingCapacity_Ah = 0;
  //   socPercent = 0.0;
  // }

  // Format JSON
  String payload = "{";
  payload += "\"tiangId\": \"" + String(ID_TIANG) + "\","; 
  payload += "\"tegangan\": " + String(tegangan, 2) + ",";
  payload += "\"arus\": " + String(arus, 2) + ",";
  payload += "\"power\": " + String(power) + ",";
  payload += "\"kapasitas\": " + String(socPercent, 1) + "}";
  
  // Publish ke broker
  client.publish(mqtt_topic, payload.c_str());

  Serial.print("Data terkirim: ");
  Serial.println(payload);

  delay(3000); // kirim tiap 3 detik
}
