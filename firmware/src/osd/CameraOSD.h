#pragma once

#include <Arduino.h>

class CameraBLE;
class FCInterface;

class CameraOSD
{
public:
    void begin(
        CameraBLE &camera,
        FCInterface &fc
    );

    void update();

private:

    CameraBLE *_camera = nullptr;
    FCInterface *_fc = nullptr;

    static constexpr uint8_t MESSAGE_COUNT = 3;

    String _lastMessage[MESSAGE_COUNT];

    unsigned long _lastUpdate = 0;
    unsigned long _lastResend = 0;

    static constexpr unsigned long UPDATE_INTERVAL = 1000;
    static constexpr unsigned long RESEND_INTERVAL = 5000;

    String buildCameraStatusMessage();
    String buildCameraInfoMessage();
    String buildCameraRemainingMessage();

    void updateMessage(
        uint8_t slot,
        const String &message,
        bool force
    );

    char batteryGlyph();
};