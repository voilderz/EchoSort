#include <Arduino.h>

constexpr uint8_t triggerPin = 18;
constexpr uint8_t echoPin = 19;

void setup() {
    Serial.begin(115200);
    pinMode(triggerPin, OUTPUT);
    digitalWrite(triggerPin, LOW);
    pinMode(echoPin, INPUT);
}

void loop() {
    delay(65);
    digitalWrite(triggerPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(triggerPin, LOW);
    const unsigned long echoUs = pulseIn(echoPin, HIGH, 30000);
    Serial.printf("%lu us | %.2f cm\n", echoUs, echoUs / 58.0f);
}
