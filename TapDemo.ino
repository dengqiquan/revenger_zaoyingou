#include <Arduino.h>

// ================= 引脚配置 =================
#define SENSOR_PIN 4
#define OUT_PIN 5

// ================= 参数配置 =================
const int THRESHOLD = 60;       // 触发阈值
const int FREQUENCY = 100;      // 振动频率 Hz
const int DURATION = 150;       // 单次振动时间 ms
const int INTERVAL = 200;       // 两次振动间隔 ms
const int REPEAT_COUNT = 3;     // 振动次数
const int SAMPLE_TIME = 50;     // 采样窗口 ms
const int COOLDOWN = 3000;      // 反馈后冷却时间 ms
const int PWM_RESOLUTION = 12;  // PWM分辨率

// ================= 振动反馈 =================
void vibrationFeedback() {
    for (int i = 0; i < REPEAT_COUNT; i++) {
        ledcWrite(OUT_PIN, 2048);
        delay(DURATION);

        ledcWrite(OUT_PIN, 0);

        if (i < REPEAT_COUNT - 1) {
            delay(INTERVAL);
        }
    }
}

// ================= 初始化 =================
void setup() {
    Serial.begin(115200);

    analogReadResolution(12);
    analogSetPinAttenuation(SENSOR_PIN, ADC_11db);

    if (!ledcAttach(OUT_PIN, FREQUENCY, PWM_RESOLUTION)) {
        Serial.println("LEDC initialization failed");
        while (true) {
            delay(1000);
        }
    }

    ledcWrite(OUT_PIN, 0);

    delay(1000);

    Serial.println("System Ready");
}

// ================= 持续检测 =================
void loop() {
    int maxVal = 0;
    int minVal = 4095;

    unsigned long start = millis();

    while (millis() - start < SAMPLE_TIME) {
        int value = analogRead(SENSOR_PIN);

        maxVal = max(maxVal, value);
        minVal = min(minVal, value);
    }

    int wave = maxVal - minVal;

    Serial.printf("Wave:%d\n", wave);

    if (wave >= THRESHOLD) {
        Serial.printf("Triggered! Wave:%d\n", wave);

        // 振动两次
        vibrationFeedback();

        // 等待振动衰减，减少自激误触发
        delay(COOLDOWN);

        Serial.println("Ready");
    }
}