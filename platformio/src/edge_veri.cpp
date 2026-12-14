#include <Arduino.h>

constexpr uint8_t triggerPin = 18;
constexpr uint8_t echoPin = 19;
constexpr uint32_t periodUs = 1000000UL / 15;
constexpr unsigned long echoTimeoutUs = 5000;
uint32_t lastTriggerUs;

void setup() {
    Serial.begin(115200);
    pinMode(triggerPin, OUTPUT);
    digitalWrite(triggerPin, LOW);
    pinMode(echoPin, INPUT);
    lastTriggerUs = micros();
}

void loop() {
    const uint32_t elapsedUs = micros() - lastTriggerUs;
    if (elapsedUs < periodUs) {
        delay(1);
        return;
    }
    // Zaman aşımına uğrayan yankılar da aynı örnekleme hızında 0.00 olarak kaydedilir.
    lastTriggerUs += (elapsedUs / periodUs) * periodUs;
    digitalWrite(triggerPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(triggerPin, LOW);
    const unsigned long echoUs = pulseIn(echoPin, HIGH, echoTimeoutUs);
    Serial.println(echoUs / 58.0f, 2);
}
