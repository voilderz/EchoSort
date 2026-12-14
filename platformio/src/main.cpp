#include <Arduino.h>
#include <conveyor_belt_ai_inferencing.h>
#include <cmath>
#include <cstring>

static_assert(EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE == 1 && EI_CLASSIFIER_LABEL_COUNT == 2,
              "Expected a single event minimum and two size classes");

namespace {
constexpr uint8_t triggerPin = 18, echoPin = 19, servoPin = 25;
constexpr uint8_t servoChannel = 0, servoBits = 16;
constexpr uint32_t pingIntervalMs = 65;
constexpr uint32_t travelMs = 3000, servoLeadMs = 300, holdAfterArrivalMs = 4000;
constexpr unsigned long echoTimeoutUs = 5000;

// Geçiş başına en düşük geçerli mesafeden öğrenilen tek bölmeli karar ağacı.
constexpr float nearLimitCm = 1.80f, objectLimitCm = 3.75f;
constexpr uint32_t observationMs = 2000;
enum class Phase { ready, candidate, tracking, waitForBelt };
Phase phase = Phase::ready;
uint32_t firstSeenMs;
float minimumCm;
unsigned clearCount = 0;
uint32_t lastPingMs;

enum class Position { straight, right, left };
Position position = Position::straight;
struct Command {
    Position side;
    uint32_t detectedMs;
};
constexpr size_t capacity = 16;
Command queue[capacity];
size_t head = 0, count = 0;
uint32_t lastArrivalBaseMs;

void moveGate(Position next) {
    unsigned pulseUs = 1500;
    const char *name = "DUZ";
    if (next == Position::right) {
        pulseUs = 1000;
        name = "SAG";
    } else if (next == Position::left) {
        pulseUs = 2000;
        name = "SOL";
    }
    ledcWrite(servoChannel, pulseUs * (1UL << servoBits) / 20000);
    position = next;
    Serial.printf("Kapak: %s\n", name);
}

bool classifyEvent(float cm, Position &side) {
    signal_t signal{};
    ei_impulse_result_t result{};
    if (numpy::signal_from_buffer(&cm, 1, &signal) != 0) return false;
    const auto status = run_classifier(&signal, &result, false);
    if (status != EI_IMPULSE_OK) {
        Serial.printf("Edge Impulse hata kodu: %d\n", static_cast<int>(status));
        return false;
    }
    float large = -1, small = -1;
    for (const auto &prediction : result.classification) {
        if (!prediction.label || !std::isfinite(prediction.value)) return false;
        if (strcmp(prediction.label, "buyuk_parca") == 0) large = prediction.value;
        if (strcmp(prediction.label, "kucuk_parca") == 0) small = prediction.value;
    }
    if (large < 0 || small < 0) return false;
    Serial.printf("Edge Impulse | buyuk %.3f | kucuk %.3f\n", large, small);
    side = large >= small ? Position::left : Position::right;
    return true;
}

void observe(float cm, uint32_t now) {
    const bool near = cm >= nearLimitCm && cm < objectLimitCm;
    const bool belt = cm >= objectLimitCm && cm <= 6.50f;
    if (belt) {
        if (clearCount < 3) ++clearCount;
    } else {
        clearCount = 0;
    }

    if (phase == Phase::tracking) {
        if (now - firstSeenMs < observationMs) {
            if (near && cm < minimumCm) minimumCm = cm;
            return;
        }
        Position side;
        if (!classifyEvent(minimumCm, side)) {
            Serial.println("Model sonucu alinamadi: parca atlandi.");
        } else if (count < capacity) {
            queue[(head + count) % capacity] = {side, firstSeenMs};
            ++count;
            Serial.printf("Min %.2f cm | %s\n", minimumCm,
                          side == Position::left ? "BUYUK -> SOL" : "KUCUK -> SAG");
        } else {
            Serial.println("Sira dolu: parca atlandi.");
        }
        phase = Phase::waitForBelt;
    }
    if (phase == Phase::waitForBelt) {
        if (clearCount >= 3) phase = Phase::ready;
        return;
    }
    if (phase == Phase::candidate && now - firstSeenMs > 2 * pingIntervalMs + 5)
        phase = Phase::ready;
    if (!near) return;
    if (phase == Phase::candidate) {
        if (cm < minimumCm) minimumCm = cm;
        phase = Phase::tracking;
    } else {
        firstSeenMs = now;
        minimumCm = cm;
        phase = Phase::candidate;
    }
}

void updateGate(uint32_t now) {
    const bool holding = position != Position::straight &&
                         now - lastArrivalBaseMs < travelMs + holdAfterArrivalMs;
    if (count && now - queue[head].detectedMs >= travelMs - servoLeadMs) {
        const Command next = queue[head];
        if (holding && next.side != position) {
            if (now - next.detectedMs < travelMs) return;
            Serial.println("Parcalar cok yakin: bu parca icin yon degisemedi.");
        } else {
            if (position != next.side) moveGate(next.side);
            lastArrivalBaseMs = next.detectedMs;
        }
        head = (head + 1) % capacity;
        --count;
    }
    if (position != Position::straight && now - lastArrivalBaseMs >= travelMs + holdAfterArrivalMs) {
        moveGate(Position::straight);
    }
}
} // namespace

void setup() {
    Serial.begin(115200);
    pinMode(triggerPin, OUTPUT);
    digitalWrite(triggerPin, LOW);
    pinMode(echoPin, INPUT);
    ledcSetup(servoChannel, 50, servoBits);
    ledcAttachPin(servoPin, servoChannel);
    Serial.println("AYIRMA MODU");
    moveGate(Position::straight);
}

void loop() {
    const uint32_t now = millis();
    updateGate(now);
    if (now - lastPingMs >= pingIntervalMs) {
        lastPingMs = now;
        digitalWrite(triggerPin, HIGH);
        delayMicroseconds(10);
        digitalWrite(triggerPin, LOW);
        const unsigned long echoUs = pulseIn(echoPin, HIGH, echoTimeoutUs);
        const float cm = echoUs / 58.0f;
        Serial.printf("%lu us | %.2f cm\n", echoUs, cm);
        observe(cm, now);
    }
    delay(1);
}
