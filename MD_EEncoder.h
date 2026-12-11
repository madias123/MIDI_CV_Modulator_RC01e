#pragma once

#include <Arduino.h>
#include <functional>

#define DEFAULT_DEBOUNCE_MS 10
#define DEFAULT_LONG_PRESS_MS 500
#define ENCODER_IDLE_TIMEOUT_MS 100
#define DEFAULT_COUNTS_PER_DETENT 4
#define ACCELERATION_THRESHOLD_MS 65     // Strenger als 100ms, damit normales Drehen fein bleibt
#define MIN_DETENT_INTERVAL_MS 12        // Prellschutz: alles darunter ist mechanisches Prellen
#define ACCELERATION_START_STEPS 3       // Erst ab 3 schnellen Klicks hintereinander beschleunigen
#define DEFAULT_ACCELERATION_RATE 5

class EEncoder;

using EncoderCallback = std::function<void(EEncoder& encoder)>;
using ButtonCallback  = std::function<void(EEncoder& encoder)>;

class EEncoder {
public:
    EEncoder(uint8_t pinA, uint8_t pinB, uint8_t buttonPin, uint8_t countsPerDetent = DEFAULT_COUNTS_PER_DETENT);
    EEncoder(uint8_t pinA, uint8_t pinB, uint8_t countsPerDetent = DEFAULT_COUNTS_PER_DETENT);
    
    void update();
    
    void setEncoderHandler(EncoderCallback callback);
    void setButtonHandler(ButtonCallback callback);
    void setLongPressHandler(ButtonCallback callback);
    
    int8_t getIncrement() const { return _increment; }
    
    void setDebounceInterval(uint16_t intervalMs);
    void setLongPressDuration(uint16_t durationMs);
    void setAcceleration(bool enabled);
    void setAccelerationRate(uint8_t rate);
    
    void enable(bool enabled = true);
    bool isEnabled() const { return _enabled; }
    
private:
    uint8_t _pinA;
    uint8_t _pinB;
    uint8_t _buttonPin;
    bool _hasButton;
    
    uint8_t _lastEncoderState;
    uint8_t _encoderState;
    int8_t _increment;
    
    int8_t _position;
    uint32_t _lastStateChangeTime;
    uint8_t _countsPerDetent;
    
    bool _buttonState;
    bool _lastButtonState;
    uint32_t _buttonStateChangeTime;
    uint32_t _buttonPressTime;
    bool _longPressHandled;
    
    uint16_t _debounceInterval;
    uint16_t _longPressDuration;
    
    bool _accelerationEnabled;
    uint8_t _accelerationRate;
    uint32_t _lastRotationTime;
    int8_t _lastDirection;
    uint8_t _fastStepCount;
    
    EncoderCallback _encoderCallback;
    ButtonCallback _buttonCallback;
    ButtonCallback _longPressCallback;
    
    bool _enabled;
    
    void readEncoder();
    void readButton();
    uint8_t getEncoderState();
};
