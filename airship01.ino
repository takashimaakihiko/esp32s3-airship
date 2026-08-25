// XIAO ESP32S3 + 2x DRV8833 4-motor drone
// Receives 4 signed motor speeds via ESP-NOW and drives each motor.

#include <WiFi.h>
#include <esp_now.h>

// Motor pin assignments (DRV8833 input pins).
// XIAO ESP32S3 D to GPIO mapping:
// Motor A: D00(GPIO1) -> A1, D01(GPIO2) -> A2
// Motor B: D02(GPIO3) -> B1, D03(GPIO4) -> B2
// Motor C: D06(GPIO43) -> C1, D07(GPIO44) -> C2
// Motor D: D08(GPIO7) -> D1, D09(GPIO8) -> D2
const int M1_IN1 = 1;
const int M1_IN2 = 2;
const int M2_IN1 = 3;
const int M2_IN2 = 4;
const int M3_IN1 = 43;
const int M3_IN2 = 44;
const int M4_IN1 = 7;
const int M4_IN2 = 8;

const int IN1[4] = {M1_IN1, M2_IN1, M3_IN1, M4_IN1};
const int IN2[4] = {M1_IN2, M2_IN2, M3_IN2, M4_IN2};

const int MOTOR_PINS[] = {
  M1_IN1, M1_IN2, M2_IN1, M2_IN2,
  M3_IN1, M3_IN2, M4_IN1, M4_IN2
};

// PWM settings
const int PWM_FREQ = 20000;  // 20 kHz
const int PWM_RES  = 8;      // 8-bit duty: 0..255
const int RAMP_STEP    = 1;  // per-loop speed change (signed)
const int RAMP_DELAY   = 20; // ms per ramp step
const int MAX_DUTY     = 255;

// Target / current speed per motor (-255 .. 255)
volatile int16_t incoming[4] = {0, 0, 0, 0};
volatile bool newData = false;
int16_t target[4] = {0, 0, 0, 0};
int16_t current[4] = {0, 0, 0, 0};

// Debug LED
const int LED_PIN = 21;

void setMotor(int in1, int in2, int duty, bool reverse = false) {
  duty = constrain(duty, 0, MAX_DUTY);
  if (reverse) {
    ledcWrite(in1, 0);
    ledcWrite(in2, duty);
  } else {
    ledcWrite(in1, duty);
    ledcWrite(in2, 0);
  }
}

void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len == 8) {
    for (int i = 0; i < 4; i++) {
      uint16_t u = data[i * 2] | (data[i * 2 + 1] << 8);
      incoming[i] = (int16_t)u;
    }
    newData = true;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN, OUTPUT);

  // Attach all motor pins to PWM channels (Arduino-ESP32 v3 API)
  for (int i = 0; i < 8; i++) {
    ledcAttach(MOTOR_PINS[i], PWM_FREQ, PWM_RES);
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() == ESP_OK) {
    Serial.println("ESP-NOW receiver ready");
  } else {
    Serial.println("ESP-NOW init failed");
  }
  esp_now_register_recv_cb(onDataRecv);
}

void loop() {
  static bool ledState = false;
  static unsigned long prevLedMs = 0;

  if (newData) {
    for (int i = 0; i < 4; i++) {
      target[i] = incoming[i];
    }
    newData = false;
  }

  for (int i = 0; i < 4; i++) {
    if (current[i] < target[i]) current[i] += RAMP_STEP;
    else if (current[i] > target[i]) current[i] -= RAMP_STEP;

    if (abs(current[i] - target[i]) <= RAMP_STEP) {
      current[i] = target[i];
    }

    int duty = abs(current[i]);
    if (duty > MAX_DUTY) duty = MAX_DUTY;
    setMotor(IN1[i], IN2[i], duty, current[i] < 0);
  }

  // Debug LED blink every 500 ms without blocking ramp
  if (millis() - prevLedMs >= 500) {
    prevLedMs = millis();
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }

  delay(RAMP_DELAY);
}