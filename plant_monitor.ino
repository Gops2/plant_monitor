#include <WiFiNINA.h>
#include <PubSubClient.h>
#include "Personal_ids.h"



WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);


void connectWiFi() {
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    delay(10000);
  }
  Serial.println("WiFi connected");
  Serial.println(WiFi.localIP());
  Serial.println(WiFi.gatewayIP());
  Serial.println(WiFi.status());
}

void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.println("Connecting to MQTT...");
    if (mqtt.connect("plant-nano", "plant/status", 0, true, "offline"))
     {
      mqtt.publish("plant/status", "online",true);
    } else {
      delay(2000);
    }
  }
  Serial.println("MQTT connected");
}

const int N = 10;          // how many samples

int readSmooth() {
  long sum = 0;
  for (int i = 0; i < N; i++) {
    sum += analogRead(A0);
    delay(50);             // small gap between samples
  }
  return sum / N;
}



void setup() {
  Serial.begin(115200);
  mqtt.setServer(broker, port);
}

void loop() {

  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

 int k = readSmooth();

 float perc = (845-k)*100/500;

 perc = constrain(perc,0,100);



char msg[16];
snprintf(msg, sizeof(msg), "%.1f", perc);
  mqtt.publish("plant/moisture", msg);

   Serial.println(perc);
    delay(5000);
}
