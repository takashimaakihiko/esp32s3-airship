// XIAO ESP32S3 ESP-NOW serial bridge
// Reads 9-byte packets (0xAA header + 4 little-endian int16) from USB serial
// and forwards the 8 payload bytes via ESP-NOW (broadcast).

#include <WiFi.h>
#include <esp_now.h>

const uint8_t BROADCAST_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const uint8_t HEADER = 0xAA;

uint8_t rxBuf[8];
uint8_t rxCount = 0;
bool inPacket = false;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST_ADDR, 6);
  peer.channel = 0;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("Peer add failed");
    return;
  }

  Serial.println("ESP-NOW sender ready");
}

void loop() {
  while (Serial.available()) {
    uint8_t c = Serial.read();
    if (!inPacket) {
      if (c == HEADER) {
        inPacket = true;
        rxCount = 0;
      }
    } else {
      rxBuf[rxCount++] = c;
      if (rxCount == 8) {
        esp_now_send(BROADCAST_ADDR, rxBuf, 8);
        inPacket = false;
        rxCount = 0;
      }
    }
  }
}
