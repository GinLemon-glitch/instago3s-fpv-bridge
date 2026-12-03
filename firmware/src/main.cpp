#include <Arduino.h>
#include "log/LogBuffer.h"
#include <ArduinoOTA.h>

#include "Version.h"

#include "camera/CameraBLE.h"
#include "autorun/AutoRun.h"
#include "fc/FCInterface.h"
#include "bridge/CameraBridge.h"
#include "osd/CameraOSD.h"
#include "web/WebUI.h"
#include "led/LedStatus.h"


// ============================================================
// OBJECTS
// ============================================================

CameraBLE camera;
FCInterface fc;
CameraBridge bridge;
AutoRun autorun;
CameraOSD osd;
WebUI web;
LedStatus led;


// ============================================================
// OTA
// ============================================================

void setupOTA()
{
    // --------------------------------------------------------
    // OTA hostname
    // --------------------------------------------------------

    ArduinoOTA.setHostname("GO3S-CAM-BRIDGE");


    // --------------------------------------------------------
    // OTA password
    // Same password used by the WebUI AP
    // --------------------------------------------------------

    ArduinoOTA.setPassword("12345678");


    // --------------------------------------------------------
    // OTA callbacks
    // --------------------------------------------------------

    ArduinoOTA.onStart([]()
    {
        Logger.println();
        Logger.println("========================================");
        Logger.println("[OTA] Update started");
        Logger.println("========================================");
    });


    ArduinoOTA.onEnd([]()
    {
        Logger.println();
        Logger.println();
        Logger.println("[OTA] Update finished");
        Logger.println("[OTA] Rebooting...");
    });


    ArduinoOTA.onProgress([](unsigned int progress,
                              unsigned int total)
    {
        static unsigned int lastPercent = 999;

        unsigned int percent =
            (progress * 100U) / total;

        if (percent != lastPercent)
        {
            lastPercent = percent;

            Logger.printf(
                "[OTA] Progress: %u%%\r",
                percent
            );
        }
    });


    ArduinoOTA.onError([](ota_error_t error)
    {
        Logger.println();
        Logger.println();

        Logger.printf(
            "[OTA] Error[%u]: ",
            error
        );

        switch (error)
        {
            case OTA_AUTH_ERROR:
                Logger.println("Authentication failed");
                break;

            case OTA_BEGIN_ERROR:
                Logger.println("Begin failed");
                break;

            case OTA_CONNECT_ERROR:
                Logger.println("Connect failed");
                break;

            case OTA_RECEIVE_ERROR:
                Logger.println("Receive failed");
                break;

            case OTA_END_ERROR:
                Logger.println("End failed");
                break;

            default:
                Logger.println("Unknown error");
                break;
        }
    });


    // --------------------------------------------------------
    // Start OTA service
    // --------------------------------------------------------

    ArduinoOTA.begin();


    Logger.println();
    Logger.println("[OTA] OTA service started");
    Logger.println("[OTA] Hostname: GO3S-CAM-BRIDGE");
    Logger.println("[OTA] IP: 192.168.4.1");
    Logger.println("[OTA] Port: 3232");
    Logger.println();
}


// ============================================================
// SERIAL COMMAND HANDLER
// ============================================================

static void printHelp()
{
    Logger.println();
    Logger.println("Commands:");
    Logger.println("  t = SHUTTER");
    Logger.println("  m = MODE");
    Logger.println("  s = SCREEN");
    Logger.println("  x = POWER / WAKE TOGGLE");
    Logger.println("  w = FORCE WAKE-ON");
    Logger.println("  p = PRINT STATUS");
    Logger.println("  v = DEBUG ON/OFF");
    Logger.println();
    Logger.println("Simulation:");
    Logger.println("  a = SIMULATE ARM");
    Logger.println("  d = SIMULATE DISARM");
    Logger.println();
    Logger.println("  ? = HELP");
    Logger.println();
}


void handleSerial()
{
    if (!Serial.available())
        return;


    char c = Serial.read();


    switch (c)
    {
        case 't':
        case 'T':
            camera.shutter();
            break;


        case 'm':
        case 'M':
            camera.mode();
            break;


        case 's':
        case 'S':
            camera.screenToggle();
            break;


        case 'x':
        case 'X':
            autorun.manualPowerToggle();
            break;


        case 'w':
        case 'W':
            autorun.manualWake();
            break;


        case 'p':
        case 'P':
            camera.printStatus();
            break;


        case 'v':
        case 'V':
            camera.toggleDebug();
            break;


        case 'a':
        case 'A':
            fc.simulateArm();
            break;


        case 'd':
        case 'D':
            fc.simulateDisarm();
            break;


        case '?':
            printHelp();
            break;


        default:
            break;
    }
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);


    delay(1000);


    Logger.println();

    Logger.println(
        "========================================"
    );

    Logger.println(
        "  Insta360 GO 3S Remote"
    );

    Logger.println(
        "  CAMERA BRIDGE + AUTORUN + FC MSP"
    );

    Logger.print(
        "  Firmware "
    );

    Logger.println(
        FIRMWARE_VERSION
    );

    Logger.println(
        "========================================"
    );

    Logger.println();


    Logger.println(
        "Camera: GO 3S (08XR4E)"
    );

    Logger.println();


    // --------------------------------------------------------
    // Camera
    // --------------------------------------------------------

    camera.begin();


    // --------------------------------------------------------
    // Flight controller
    // --------------------------------------------------------

    fc.begin();


    // --------------------------------------------------------
    // Camera Bridge
    // --------------------------------------------------------

    bridge.begin(
        fc
    );


    // --------------------------------------------------------
    // AutoRun
    // --------------------------------------------------------

    autorun.begin(
        camera,
        fc,
        bridge
    );


    // --------------------------------------------------------
    // OSD
    // --------------------------------------------------------

    osd.begin(
        camera,
        fc
    );


    // --------------------------------------------------------
    // Web UI
    // This starts the GO3S-FPV-BRIDGE access point.
    // OTA is initialized AFTER the AP exists.
    // --------------------------------------------------------

    web.begin(
        camera,
        fc,
        bridge,
        autorun
    );


    // --------------------------------------------------------
    // LED STATUS
    // --------------------------------------------------------

    led.begin();


    // --------------------------------------------------------
    // OTA
    // --------------------------------------------------------

    setupOTA();


    Logger.println();

    Logger.println(
        "[READY] Camera BLE initialized"
    );

    Logger.println(
        "[READY] FC MSP interface initialized"
    );

    Logger.println(
        "[READY] Camera Bridge initialized"
    );

    Logger.println(
        "[AUTORUN] Automatic startup sequence enabled"
    );

    Logger.println(
        "[OSD] Camera OSD initialized"
    );

    Logger.println(
        "[WEB] Web interface initialized"
    );

    Logger.println(
        "[LED] Status LED initialized"
    );

    Logger.println(
        "[OTA] OTA interface initialized"
    );

    Logger.println();


    printHelp();


    Logger.println(
        "[WEB] Connect to Wi-Fi:"
    );

    Logger.println(
        "      GO3S-FPV-BRIDGE"
    );

    Logger.println(
        "      http://192.168.4.1"
    );

    Logger.println();


    Logger.println(
        "[OTA] Connect to OTA:"
    );

    Logger.println(
        "      GO3S-CAM-BRIDGE"
    );

    Logger.println(
        "      192.168.4.1:3232"
    );

    Logger.println();


    Logger.println(
        "[SNIFFER] CE81 RX active"
    );

    Logger.println();
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
    handleSerial();


    // --------------------------------------------------------
    // OTA
    // Must be serviced continuously.
    // --------------------------------------------------------

    ArduinoOTA.handle();


    // --------------------------------------------------------
    // Camera BLE
    // --------------------------------------------------------

    camera.update();


    // --------------------------------------------------------
    // Flight controller MSP
    // --------------------------------------------------------

    fc.update();


    // --------------------------------------------------------
    // Camera Bridge
    // --------------------------------------------------------

    bridge.update();


    // --------------------------------------------------------
    // OSD
    // --------------------------------------------------------

    osd.update();


    // --------------------------------------------------------
    // AutoRun
    // --------------------------------------------------------

    autorun.update();


    // --------------------------------------------------------
    // Web UI
    // --------------------------------------------------------

    web.update();


    // --------------------------------------------------------
    // LED STATUS
    // Non-blocking
    // --------------------------------------------------------

    led.update(
        camera,
        autorun
    );


    delay(5);
}