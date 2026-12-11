#include "MD_EEncoder.h"
#include <hardware/gpio.h>

EEncoder::EEncoder(uint8_t pinA, uint8_t pinB, uint8_t buttonPin, uint8_t countsPerDetent) :
    _pinA(pinA),
    _pinB(pinB),
    _buttonPin(buttonPin),
    _hasButton(true),
    _lastEncoderState(0),
    _encoderState(0),
    _increment(0),
    _position(0),
    _lastStateChangeTime(0),
    _countsPerDetent(countsPerDetent),
    _buttonState(HIGH),
    _lastButtonState(HIGH),
    _buttonStateChangeTime(0),
    _buttonPressTime(0),
    _longPressHandled(false),
    _debounceInterval(DEFAULT_DEBOUNCE_MS),
    _longPressDuration(DEFAULT_LONG_PRESS_MS),
    _accelerationEnabled(false),
    _accelerationRate(DEFAULT_ACCELERATION_RATE),
    _lastRotationTime(0),
    _lastDirection(0),
    _fastStepCount(0),
    _encoderCallback(nullptr),
    _buttonCallback(nullptr),
    _longPressCallback(nullptr),
    _enabled(true)
{
    pinMode(_pinA, INPUT_PULLUP);
    pinMode(_pinB, INPUT_PULLUP);
    pinMode(_buttonPin, INPUT_PULLUP);
    
    delayMicroseconds(50);
    
    _lastEncoderState = getEncoderState();
    _lastStateChangeTime = millis();
    _lastRotationTime = _lastStateChangeTime;
}

EEncoder::EEncoder(uint8_t pinA, uint8_t pinB, uint8_t countsPerDetent) :
    _pinA(pinA),
    _pinB(pinB),
    _buttonPin(0),
    _hasButton(false),
    _lastEncoderState(0),
    _encoderState(0),
    _increment(0),
    _position(0),
    _lastStateChangeTime(0),
    _countsPerDetent(countsPerDetent),
    _buttonState(HIGH),
    _lastButtonState(HIGH),
    _buttonStateChangeTime(0),
    _buttonPressTime(0),
    _longPressHandled(false),
    _debounceInterval(DEFAULT_DEBOUNCE_MS),
    _longPressDuration(DEFAULT_LONG_PRESS_MS),
    _accelerationEnabled(false),
    _accelerationRate(DEFAULT_ACCELERATION_RATE),
    _lastRotationTime(0),
    _lastDirection(0),
    _fastStepCount(0),
    _encoderCallback(nullptr),
    _buttonCallback(nullptr),
    _longPressCallback(nullptr),
    _enabled(true)
{
    pinMode(_pinA, INPUT_PULLUP);
    pinMode(_pinB, INPUT_PULLUP);
    
    delayMicroseconds(50);
    
    _lastEncoderState = getEncoderState();
    _lastStateChangeTime = millis();
    _lastRotationTime = _lastStateChangeTime;
}

void EEncoder::update() {
    if (!_enabled) return;
    
    readEncoder();
    
    if (_hasButton) {
        readButton();
    }
}

uint8_t EEncoder::getEncoderState() {
    uint32_t gpioAll = sio_hw->gpio_in;
    uint8_t stateA = (gpioAll >> _pinA) & 1U;
    uint8_t stateB = (gpioAll >> _pinB) & 1U;
    return (stateA << 1) | stateB;
}

void EEncoder::readEncoder() {
    _encoderState = getEncoderState();
    
    if (_encoderState != _lastEncoderState) {
        uint32_t currentTime = millis();
        uint8_t combined = (_lastEncoderState << 2) | _encoderState;
        int8_t direction = 0;
        
        if (combined == 0b0001 || combined == 0b0111 || 
            combined == 0b1110 || combined == 0b1000) {
            direction = 1;
        }
        else if (combined == 0b0010 || combined == 0b1011 || 
                 combined == 0b1101 || combined == 0b0100) {
            direction = -1;
        }
        
        if (direction != 0) {
            _position += direction;
            _lastStateChangeTime = currentTime;
            
            if (abs(_position) >= _countsPerDetent) {
                int8_t stepDir = (_position > 0) ? 1 : -1;
                _increment = stepDir;
                _position = 0;
                
                uint32_t dt = currentTime - _lastRotationTime;
                _lastRotationTime = currentTime;
                
                // Bei Richtungswechsel Beschleunigung sofort abbrechen
                if (stepDir != _lastDirection) {
                    _fastStepCount = 0;
                    _lastDirection = stepDir;
                }
                
                if (_accelerationEnabled) {
                    // Nur werten, wenn es kein Prellen (>= 12ms) und wirklich schnell (< 65ms) ist
                    if (dt >= MIN_DETENT_INTERVAL_MS && dt < ACCELERATION_THRESHOLD_MS) {
                        if (_fastStepCount < 255) _fastStepCount++;
                        
                        // Sanfte zweistufige Beschleunigung nach Anlauf
                        if (_fastStepCount >= ACCELERATION_START_STEPS + 2) {
                            _increment *= _accelerationRate;
                        } else if (_fastStepCount >= ACCELERATION_START_STEPS) {
                            uint8_t midRate = (_accelerationRate > 2) ? (_accelerationRate / 2) : 2;
                            _increment *= midRate;
                        }
                    } else if (dt >= ACCELERATION_THRESHOLD_MS) {
                        // Langsames Drehen setzt den Schwung sofort zurück
                        _fastStepCount = 0;
                    }
                }
                
                if (_encoderCallback) {
                    _encoderCallback(*this);
                }
            }
        }
        
        _lastEncoderState = _encoderState;
    }
    else if (_position != 0) {
        uint32_t currentTime = millis();
        if ((currentTime - _lastStateChangeTime) > ENCODER_IDLE_TIMEOUT_MS) {
            _position = 0;
            _fastStepCount = 0;
        }
    }
}

void EEncoder::readButton() {
    bool currentState = gpio_get(_buttonPin);
    
    if (currentState != _lastButtonState) {
        _buttonStateChangeTime = millis();
    }
    
    if ((millis() - _buttonStateChangeTime) >= _debounceInterval) {
        if (currentState != _buttonState) {
            _buttonState = currentState;
            
            if (_buttonState == LOW) {
                _buttonPressTime = millis();
                _longPressHandled = false;
            }
            else {
                if (!_longPressHandled && _buttonCallback) {
                    _buttonCallback(*this);
                }
                _longPressHandled = false;
            }
        }
    }
    
    if (_buttonState == LOW && !_longPressHandled && _longPressCallback) {
        if ((millis() - _buttonPressTime) >= _longPressDuration) {
            _longPressHandled = true;
            _longPressCallback(*this);
        }
    }
    
    _lastButtonState = currentState;
}

void EEncoder::setEncoderHandler(EncoderCallback callback) { _encoderCallback = callback; }
void EEncoder::setButtonHandler(ButtonCallback callback) { _buttonCallback = callback; }
void EEncoder::setLongPressHandler(ButtonCallback callback) { _longPressCallback = callback; }
void EEncoder::setDebounceInterval(uint16_t intervalMs) { _debounceInterval = intervalMs; }
void EEncoder::setLongPressDuration(uint16_t durationMs) { _longPressDuration = durationMs; }
void EEncoder::setAcceleration(bool enabled) {
    _accelerationEnabled = enabled;
    _fastStepCount = 0;
}
void EEncoder::setAccelerationRate(uint8_t rate) { _accelerationRate = rate; }
void EEncoder::enable(bool enabled) {
    _enabled = enabled;
    if (!_enabled) {
        _increment = 0;
        _position = 0;
        _fastStepCount = 0;
    }
}
