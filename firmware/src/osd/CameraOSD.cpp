#include "CameraOSD.h"
#include "../log/LogBuffer.h"
#include "../camera/CameraBLE.h"
#include "../fc/FCInterface.h"

static constexpr uint8_t SYM_BATT_FULL  = 0x90;
static constexpr uint8_t SYM_BATT_3     = 0x93;
static constexpr uint8_t SYM_BATT_2     = 0x94;
static constexpr uint8_t SYM_BATT_1     = 0x95;
static constexpr uint8_t SYM_BATT_EMPTY = 0x96;

void CameraOSD::begin(CameraBLE &camera, FCInterface &fc)
{
    _camera = &camera;
    _fc = &fc;
    for (uint8_t i = 0; i < MESSAGE_COUNT; i++) _lastMessage[i] = "";
    _lastUpdate = 0;
    _lastResend = 0;
    Logger.println("[OSD] CameraOSD started");
}

void CameraOSD::update()
{
    if (_camera == nullptr || _fc == nullptr) return;
    unsigned long now = millis();

    if (now - _lastUpdate < UPDATE_INTERVAL) return;
    _lastUpdate = now;

    // Ogni RESEND_INTERVAL i messaggi si rimandano anche se uguali:
    // Betaflight li tiene in RAM e li perde se l'FC si riavvia.
    // Costo: 3 messaggi MSP ogni 5 s, contro le ~20 richieste/s del polling.
    bool resend = (now - _lastResend >= RESEND_INTERVAL);
    if (resend) _lastResend = now;

    updateMessage(0, buildCameraStatusMessage(), resend);
    updateMessage(1, buildCameraInfoMessage(), resend);
    updateMessage(2, buildCameraRemainingMessage(), resend);
}

String CameraOSD::buildCameraStatusMessage()
{
    if (!_camera->isConnected()) return "CAM CONNECT";

    if (_camera->isPhotoCaptureActive()) return "SHOT";

    if (_camera->isRecording())
    {
        String timer = _camera->getRecordingTimer();
        if (timer.length() > 0) return "REC " + timer;
        return "REC";
    }

    String mode = _camera->getModeName();
    mode.trim();
    if (mode.length() > 0)
    {
        mode.toUpperCase();
        if (mode.length() > 16) mode = mode.substring(0, 16);
        return mode;
    }
    return "CAM READY";
}

String CameraOSD::buildCameraInfoMessage()
{
    // Camera scollegata: i dati di modalita' sono quelli vecchi, non mostrarli.
    if (!_camera->isConnected()) return "-";

    String message;
    message += batteryGlyph();
    message += " ";

    String modeString = _camera->getModeString();
    modeString.trim();

    if (modeString.length() > 0)
        message += modeString;
    else
    {
        String resolution = _camera->getResolution();
        String setting = _camera->getSetting();
        String lens = _camera->getLensMode();

        if (resolution.length() > 0) message += resolution;
        if (setting.length() > 0)
        {
            if (message.length() > 1) message += "|";
            message += setting;
        }
        if (lens.length() > 0)
        {
            if (message.length() > 1) message += "|";
            message += lens;
        }
    }

    if (message.length() > 16) message = message.substring(0,16);
    return message;
}

String CameraOSD::buildCameraRemainingMessage()
{
    if (!_camera->isConnected()) return "REM --";

    // During an active photo capture, the photo count is authoritative.
    // Never show the video runtime in this state.
    if (_camera->isPhotoCaptureActive())
    {
        String photos = _camera->getRemainingPhotos();
        photos.trim();

        if (photos.length() == 0)
            return "REM --";

        String message = "REM " + photos;
        if (message.length() > 16)
            message = message.substring(0,16);

        return message;
    }

    String mode = _camera->getModeName();
    mode.trim();
    mode.toUpperCase();

    // Photo modes use the remaining-photo counter.
    if (mode == "PHOTO" || mode == "HDR PHOTO" || mode == "INTERVAL PHOTO")
    {
        String photos = _camera->getRemainingPhotos();
        photos.trim();

        if (photos.length() == 0)
            return "REM --";

        String message = "REM " + photos;
        if (message.length() > 16)
            message = message.substring(0,16);

        return message;
    }

    // Video / other modes use the remaining recording runtime.
    String remaining = _camera->getRemainingRuntime();
    remaining.trim();

    if (remaining.length() == 0)
        return "REM --";

    remaining.toUpperCase();

    String message = "REM " + remaining;
    if (message.length() > 16)
        message = message.substring(0,16);

    return message;
}

char CameraOSD::batteryGlyph()
{
    // Camera scollegata o livello non ancora ricevuto / codice sconosciuto:
    // nessuna icona, altrimenti l'OSD mostrerebbe "batteria scarica".
    if (!_camera->isConnected() || !_camera->isBatteryKnown())
        return '-';

    int bars = _camera->getBatteryBars();

    if (bars >= 4) return (char)SYM_BATT_FULL;
    if (bars == 3) return (char)SYM_BATT_3;
    if (bars == 2) return (char)SYM_BATT_2;
    if (bars == 1) return (char)SYM_BATT_1;

    return (char)SYM_BATT_EMPTY;
}

void CameraOSD::updateMessage(uint8_t slot, const String &message, bool force)
{
    if (!force && message == _lastMessage[slot]) return;

    // Si considera inviato solo se l'FC era collegato: altrimenti
    // si riprova al giro successivo.
    if (!_fc->setOsdMessage(slot, message)) return;

    if (message != _lastMessage[slot])
        Logger.printf("[OSD] MSG%u: %s\n", (unsigned)(slot + 1), message.c_str());

    _lastMessage[slot] = message;
}
