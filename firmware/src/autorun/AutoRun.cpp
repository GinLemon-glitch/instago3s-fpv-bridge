#include "AutoRun.h"
#include "../log/LogBuffer.h"


// ============================================================
// BEGIN
// ============================================================

void AutoRun::begin(
    CameraBLE &camera,
    FCInterface &fc,
    CameraBridge &bridge
)
{
    _camera = &camera;
    _fc = &fc;
    _bridge = &bridge;

    _state = BOOT;

    _lastArmed = false;

    _manualPowerOff = false;

    _stateStartedAt = millis();
    _lastReconnectAttempt = 0;
    _lastWaitMessage = 0;

    _startVerificationPending = false;
    _startVerificationStartedAt = 0;


    Logger.println();
    Logger.println("[AUTORUN] ========================================");
    Logger.println("[AUTORUN] AutoRun initialized");
    Logger.println("[AUTORUN] ========================================");
    Logger.println();

    Logger.println(
        "[AUTORUN] Automatic startup sequence enabled"
    );


    Logger.println(
        "[AUTORUN] Starting automatic camera wake..."
    );

    Logger.println();


    _camera->wake();


    Logger.println();

    Logger.println(
        "[AUTORUN] Wake advertising sequence finished"
    );

    Logger.println(
        "[AUTORUN] Waiting for GATT + CE82 command channel..."
    );

    Logger.println();


    enterState(
        WAIT_CONNECTION
    );
}


// ============================================================
// UPDATE
// ============================================================

void AutoRun::update()
{
    if (!_camera || !_fc || !_bridge)
        return;


    // ========================================================
    // MANUAL POWER-OFF LOCK
    // ========================================================

    if (_manualPowerOff)
    {
        if (_bridge->isShutterEvent())
        {
            Logger.println(
                "[AUTORUN] RC SHUTTER ignored: manual camera power-off lock active"
            );
        }


        return;
    }


    const unsigned long now =
        millis();


    // ========================================================
    // START VERIFICATION
    // ========================================================

    if (
        _startVerificationPending &&
        _state == READY
    )
    {
        verifyStartCommand();
    }


    switch (_state)
    {
        // ====================================================
        // BOOT
        // ====================================================

        case BOOT:
        {
            if (now - _stateStartedAt < 500)
                return;


            Logger.println();

            Logger.println(
                "[AUTORUN] BOOT"
            );

            Logger.println(
                "[AUTORUN] Starting automatic camera wake..."
            );

            Logger.println();


            enterState(
                WAKE
            );

            break;
        }


        // ====================================================
        // WAKE
        // ====================================================

        case WAKE:
        {
            Logger.println(
                "[AUTORUN] WAKE"
            );

            Logger.println(
                "[AUTORUN] Sending verified GO 3S wake beacon..."
            );

            Logger.println();


            _camera->wake();


            Logger.println();

            Logger.println(
                "[AUTORUN] Wake advertising sequence finished"
            );

            Logger.println(
                "[AUTORUN] Waiting for command channel..."
            );

            Logger.println();


            enterState(
                WAIT_CONNECTION
            );

            break;
        }


        // ====================================================
        // WAIT CONNECTION
        // ====================================================

        case WAIT_CONNECTION:
        {
            if (_camera->isCommandChannelReady())
            {
                Logger.println();

                Logger.println(
                    "========================================"
                );

                Logger.println(
                    "[AUTORUN] GATT + CE82 COMMAND CHANNEL READY"
                );

                Logger.println(
                    "[AUTORUN] Waiting for BLE stack to settle..."
                );

                Logger.println(
                    "========================================"
                );

                Logger.println();


                enterState(
                    CONNECTION_SETTLE
                );


                break;
            }


            const bool ce81Active =
                cameraCommunicating();


            if (ce81Active)
            {
                Logger.println();

                Logger.println(
                    "[AUTORUN] CAMERA_AWAKE_GATT_OFFLINE"
                );

                Logger.println(
                    "[AUTORUN] CE81 telemetry is active"
                );


                if (_camera->isConnected())
                {
                    Logger.println(
                        "[AUTORUN] GATT connected but CE82 command channel is not subscribed"
                    );
                }
                else
                {
                    Logger.println(
                        "[AUTORUN] GATT connection is not present"
                    );
                }


                Logger.println(
                    "[AUTORUN] Camera state remains readable"
                );

                Logger.println(
                    "[AUTORUN] Camera is NOT commandable yet"
                );

                Logger.println();


                enterState(
                    CAMERA_AWAKE_GATT_OFFLINE
                );


                break;
            }


            if (
                now - _lastWaitMessage >=
                2000
            )
            {
                _lastWaitMessage = now;


                Logger.println(
                    "[AUTORUN] No recent CE81 telemetry"
                );

                Logger.println(
                    "[AUTORUN] Waiting for GATT + CE82 command channel..."
                );
            }


            if (
                now - _stateStartedAt >=
                GATT_CONNECT_TIMEOUT
            )
            {
                Logger.println();

                Logger.println(
                    "[AUTORUN] GATT/telemetry connection timeout"
                );

                Logger.println(
                    "[AUTORUN] Camera may be offline"
                );

                Logger.println(
                    "[AUTORUN] Preparing automatic reconnect..."
                );

                Logger.println();


                enterState(
                    RECONNECT_WAIT
                );
            }

            break;
        }


        // ====================================================
        // CAMERA AWAKE / GATT OFFLINE
        // ====================================================

        case CAMERA_AWAKE_GATT_OFFLINE:
        {
            const bool ce81Active =
                cameraCommunicating();


            if (_camera->isCommandChannelReady())
            {
                Logger.println();

                Logger.println(
                    "========================================"
                );

                Logger.println(
                    "[AUTORUN] COMMAND CHANNEL READY"
                );

                Logger.println(
                    "[AUTORUN] CE81 telemetry + GATT + CE82 subscription confirmed"
                );

                Logger.println(
                    "========================================"
                );

                Logger.println();


                enterState(
                    CONNECTION_SETTLE
                );


                break;
            }


            if (ce81Active)
            {
                if (
                    now - _lastWaitMessage >=
                    1000
                )
                {
                    _lastWaitMessage = now;


                    Logger.println(
                        "[AUTORUN] Camera awake - CE81 active"
                    );


                    if (_camera->isConnected())
                    {
                        Logger.println(
                            "[AUTORUN] GATT connected"
                        );

                        Logger.println(
                            "[AUTORUN] CE82 command channel NOT subscribed"
                        );
                    }
                    else
                    {
                        Logger.println(
                            "[AUTORUN] GATT offline"
                        );

                        Logger.println(
                            "[AUTORUN] Waiting for GATT connection..."
                        );
                    }


                    Logger.println(
                        "[AUTORUN] Recording telemetry remains available"
                    );

                    Logger.println(
                        "[AUTORUN] Commands remain blocked until CE82 is subscribed"
                    );
                }


                if (
                    now - _stateStartedAt >=
                    GATT_WAIT_WHILE_CE81_ACTIVE
                )
                {
                    Logger.println();

                    Logger.println(
                        "[AUTORUN] Extended command-channel wait expired"
                    );

                    Logger.println(
                        "[AUTORUN] CE81 is active but command channel is still unavailable"
                    );

                    Logger.println(
                        "[AUTORUN] Preparing automatic reconnect..."
                    );

                    Logger.println();


                    enterState(
                        RECONNECT_WAIT
                    );
                }


                break;
            }


            if (
                now - _lastWaitMessage >=
                2000
            )
            {
                _lastWaitMessage = now;


                Logger.println(
                    "[AUTORUN] CE81 telemetry timeout"
                );

                Logger.println(
                    "[AUTORUN] Camera may no longer be awake"
                );
            }


            if (
                now - _stateStartedAt >=
                GATT_CONNECT_TIMEOUT
            )
            {
                Logger.println();

                Logger.println(
                    "[AUTORUN] Camera awake/command wait ended without recent CE81"
                );

                Logger.println(
                    "[AUTORUN] Preparing automatic reconnect..."
                );

                Logger.println();


                enterState(
                    RECONNECT_WAIT
                );
            }


            break;
        }


        // ====================================================
        // CONNECTION SETTLE
        // ====================================================

        case CONNECTION_SETTLE:
        {
            if (!_camera->isCommandChannelReady())
            {
                if (cameraCommunicating())
                {
                    Logger.println(
                        "[AUTORUN] GATT present but CE82 command channel is not ready"
                    );


                    enterState(
                        CAMERA_AWAKE_GATT_OFFLINE
                    );
                }
                else
                {
                    Logger.println(
                        "[AUTORUN] Command channel disappeared during settle"
                    );


                    enterState(
                        CAMERA_OFFLINE
                    );
                }


                break;
            }


            if (
                now - _stateStartedAt <
                CONNECTION_SETTLE_TIME
            )
            {
                break;
            }


            Logger.println();

            Logger.println(
                "========================================"
            );

            Logger.println(
                "[AUTORUN] CAMERA READY"
            );

            Logger.println(
                "[AUTORUN] GATT connected"
            );

            Logger.println(
                "[AUTORUN] CE82 command channel subscribed"
            );


            if (cameraCommunicating())
            {
                Logger.println(
                    "[AUTORUN] CE81 telemetry active"
                );
            }
            else
            {
                Logger.println(
                    "[AUTORUN] Waiting for CE81 telemetry"
                );
            }


            Logger.println(
                "========================================"
            );

            Logger.println();


            enterState(
                READY
            );


            synchronizeCameraWithAircraft();


            break;
        }


        // ====================================================
        // READY
        // ====================================================

        case READY:
        {
            if (!_camera->isCommandChannelReady())
            {
                Logger.println();

                Logger.println(
                    "========================================"
                );

                Logger.println(
                    "[AUTORUN] COMMAND CHANNEL LOST"
                );

                Logger.println(
                    "[AUTORUN] Camera telemetry and commandability are now separated"
                );

                Logger.println(
                    "========================================"
                );

                Logger.println();


                if (cameraCommunicating())
                {
                    enterState(
                        CAMERA_AWAKE_GATT_OFFLINE
                    );
                }
                else
                {
                    enterState(
                        CAMERA_OFFLINE
                    );
                }


                break;
            }


            handleShutterEvent();


            handleArmState();


            serviceDecision();


            break;
        }


        // ====================================================
        // CAMERA OFFLINE
        // ====================================================

        case CAMERA_OFFLINE:
        {
            if (_camera->isCommandChannelReady())
            {
                Logger.println();

                Logger.println(
                    "[AUTORUN] GATT + CE82 command channel restored"
                );

                Logger.println();


                enterState(
                    CONNECTION_SETTLE
                );


                break;
            }


            if (cameraCommunicating())
            {
                Logger.println(
                    "[AUTORUN] Camera telemetry restored"
                );

                Logger.println(
                    "[AUTORUN] Moving to CAMERA_AWAKE_GATT_OFFLINE"
                );


                enterState(
                    CAMERA_AWAKE_GATT_OFFLINE
                );


                break;
            }


            if (
                now - _stateStartedAt <
                RECONNECT_DELAY
            )
            {
                break;
            }


            Logger.println(
                "[AUTORUN] Camera offline"
            );

            Logger.println(
                "[AUTORUN] Preparing automatic reconnect..."
            );

            Logger.println();


            enterState(
                RECONNECT_WAIT
            );


            break;
        }


        // ====================================================
        // RECONNECT WAIT
        // ====================================================

        case RECONNECT_WAIT:
        {
            if (_camera->isCommandChannelReady())
            {
                Logger.println();

                Logger.println(
                    "========================================"
                );

                Logger.println(
                    "[AUTORUN] CAMERA RECONNECTED"
                );

                Logger.println(
                    "[AUTORUN] GATT + CE82 command channel confirmed"
                );

                Logger.println(
                    "========================================"
                );

                Logger.println();


                enterState(
                    CONNECTION_SETTLE
                );


                break;
            }


            if (cameraCommunicating())
            {
                if (
                    now - _lastWaitMessage >=
                    1000
                )
                {
                    _lastWaitMessage = now;


                    Logger.println(
                        "[AUTORUN] Camera awake - CE81 active"
                    );


                    if (_camera->isConnected())
                    {
                        Logger.println(
                            "[AUTORUN] GATT connected"
                        );

                        Logger.println(
                            "[AUTORUN] Waiting for CE82 subscription..."
                        );
                    }
                    else
                    {
                        Logger.println(
                            "[AUTORUN] GATT offline"
                        );

                        Logger.println(
                            "[AUTORUN] Waiting for command channel..."
                        );
                    }
                }


                break;
            }


            if (
                now - _stateStartedAt <
                RECONNECT_DELAY
            )
            {
                break;
            }


            if (
                now - _lastReconnectAttempt <
                RECONNECT_DELAY
            )
            {
                break;
            }


            _lastReconnectAttempt = now;


            Logger.println();

            Logger.println(
                "========================================"
            );

            Logger.println(
                "[AUTORUN] AUTOMATIC RECONNECT"
            );

            Logger.println(
                "[AUTORUN] Sending Wake-on..."
            );

            Logger.println(
                "========================================"
            );

            Logger.println();


            _camera->wake();


            Logger.println();

            Logger.println(
                "[AUTORUN] Wake advertising sequence finished"
            );

            Logger.println(
                "[AUTORUN] Waiting for telemetry + GATT + CE82..."
            );

            Logger.println();


            enterState(
                WAIT_CONNECTION
            );


            break;
        }
    }
}


// ============================================================
// MANUAL POWER TOGGLE
// ============================================================

void AutoRun::manualPowerToggle()
{
    if (!_camera)
        return;


    if (_manualPowerOff)
    {
        Logger.println();

        Logger.println(
            "========================================"
        );

        Logger.println(
            "[AUTORUN] MANUAL POWER/WAKE"
        );

        Logger.println(
            "[AUTORUN] Camera is manually OFF"
        );

        Logger.println(
            "[AUTORUN] Sending Wake-on..."
        );

        Logger.println(
            "========================================"
        );

        Logger.println();


        _manualPowerOff = false;


        _camera->wake();


        Logger.println();

        Logger.println(
            "[AUTORUN] Manual Wake completed"
        );

        Logger.println(
            "[AUTORUN] Automatic camera management restored"
        );

        Logger.println();


        enterState(
            WAIT_CONNECTION
        );


        return;
    }


    const bool cameraAwake =
        _camera->isCommandChannelReady() ||
        cameraCommunicating();


    if (cameraAwake)
    {
        Logger.println();

        Logger.println(
            "========================================"
        );

        Logger.println(
            "[AUTORUN] MANUAL POWER/WAKE"
        );

        Logger.println(
            "[AUTORUN] Camera appears ON"
        );

        Logger.println(
            "[AUTORUN] Sending POWER OFF..."
        );

        Logger.println(
            "========================================"
        );

        Logger.println();


        _startVerificationPending = false;


        _lastArmed =
            _fc
                ? _fc->isArmed()
                : false;


        _camera->powerOff();


        _manualPowerOff = true;


        Logger.println();

        Logger.println(
            "[AUTORUN] Camera POWER OFF command sent"
        );

        Logger.println(
            "[AUTORUN] AutoRun automatic Wake/reconnect is LOCKED"
        );

        Logger.println(
            "[AUTORUN] Press POWER/WAKE again to wake the camera"
        );

        Logger.println();


        return;
    }


    Logger.println();

    Logger.println(
        "========================================"
    );

    Logger.println(
        "[AUTORUN] MANUAL POWER/WAKE"
    );

    Logger.println(
        "[AUTORUN] Camera appears OFFLINE/OFF"
    );

    Logger.println(
        "[AUTORUN] Sending Wake-on..."
    );

    Logger.println(
        "========================================"
    );

    Logger.println();


    _manualPowerOff = false;


    _camera->wake();


    Logger.println();

    Logger.println(
        "[AUTORUN] Manual Wake completed"
    );

    Logger.println(
        "[AUTORUN] Automatic camera management restored"
    );

    Logger.println();


    enterState(
        WAIT_CONNECTION
    );
}


// ============================================================
// MANUAL WAKE
// ============================================================

void AutoRun::manualWake()
{
    if (!_camera)
        return;


    Logger.println();

    Logger.println(
        "========================================"
    );

    Logger.println(
        "[AUTORUN] MANUAL WAKE"
    );

    Logger.println(
        "[AUTORUN] Clearing manual power-off lock"
    );

    Logger.println(
        "[AUTORUN] Sending Wake-on..."
    );

    Logger.println(
        "========================================"
    );

    Logger.println();


    _manualPowerOff = false;


    _camera->wake();


    Logger.println();

    Logger.println(
        "[AUTORUN] Manual Wake completed"
    );

    Logger.println(
        "[AUTORUN] Automatic camera management restored"
    );

    Logger.println();


    enterState(
        WAIT_CONNECTION
    );
}


// ============================================================
// MANUAL POWER-OFF STATE
// ============================================================

bool AutoRun::isManualPowerOff() const
{
    return _manualPowerOff;
}


// ============================================================
// CAMERA COMMUNICATION
// ============================================================

bool AutoRun::cameraCommunicating() const
{
    if (!_camera)
        return false;


    return _camera->hasRecentPacket(
        CE81_RECENT_TIMEOUT
    );
}


// ============================================================
// CAMERA READY
// ============================================================

bool AutoRun::cameraReady() const
{
    if (!_camera)
        return false;


    return _camera->isCommandChannelReady();
}


// ============================================================
// ENTER STATE
// ============================================================

void AutoRun::enterState(
    State newState
)
{
    _state = newState;

    _stateStartedAt = millis();

    _lastWaitMessage = 0;
}


// ============================================================
// RC SHUTTER EVENT
// ============================================================

void AutoRun::handleShutterEvent()
{
    if (!_camera || !_fc || !_bridge)
        return;


    if (!_bridge->isShutterEvent())
        return;


    Logger.println();

    Logger.println(
        "========================================"
    );

    Logger.println(
        "[AUTORUN] RC SHUTTER EVENT"
    );

    Logger.println(
        "[AUTORUN] Camera command channel READY"
    );

    Logger.println(
        "[AUTORUN] Sending CAMERA SHUTTER"
    );

    Logger.println(
        "========================================"
    );

    Logger.println();


    _startVerificationPending = false;


    _camera->shutter();


    Logger.println(
        "[AUTORUN] RC SHUTTER command sent."
    );

    Logger.println();
}


// ============================================================
// ARM / DISARM STATE
// ============================================================

void AutoRun::handleArmState()
{
    if (!_camera || !_fc)
        return;

    // Link FC perso / bit ARM ignoto: NON e' un disarmo, non fare nulla.
    if (!_fc->isArmKnown())
    {
        _disarmPending = false;
        return;
    }

    const bool armed = _fc->isArmed();
    const unsigned long now = millis();

    if (armed)
    {
        _disarmPending = false;

        if (!_lastArmed)
        {
            _lastArmed = true;
            Logger.println("[AUTORUN] AIRCRAFT -> ARMED");
            decideStartRecording("ARM event");
        }
        return;
    }

    if (_lastArmed)
    {
        if (!_disarmPending)
        {
            _disarmPending = true;
            _disarmPendingSince = now;
            return;
        }

        if (now - _disarmPendingSince >= DISARM_CONFIRM_TIME)
        {
            _disarmPending = false;
            _lastArmed = false;
            _decisionPending = false;
            handleDisarmState();
        }
    }
}

void AutoRun::decideStartRecording(const char *reason)
{
    if (!_camera)
        return;

    if (!_camera->isCommandChannelReady())
    {
        Logger.println("[AUTORUN] Cannot START: CE82 command channel not ready.");
        return;
    }

    if (_camera->isRecordingKnown())
    {
        if (_camera->isRecording())
        {
            Logger.println("[AUTORUN] Camera already recording - no command.");
            return;
        }

        startRecordingWithVerification(reason);
        return;
    }

    // Stato ignoto: aspetta CE81 prima di inviare uno shutter (toggle!)
    Logger.println("[AUTORUN] Camera state UNKNOWN - waiting for CE81...");
    _decisionPending = true;
    _decisionStartedAt = millis();
    _decisionReason = reason;
}

void AutoRun::serviceDecision()
{
    if (!_decisionPending)
        return;

    if (!_camera || !_fc || !_fc->isArmKnown() || !_fc->isArmed())
    {
        _decisionPending = false;
        return;
    }

    if (_camera->isRecordingKnown())
    {
        _decisionPending = false;

        if (_camera->isRecording())
            Logger.println("[AUTORUN] CE81 received: already recording - no command.");
        else
            startRecordingWithVerification(_decisionReason);
        return;
    }

    if (millis() - _decisionStartedAt >= UNKNOWN_STATE_WAIT)
    {
        _decisionPending = false;
        Logger.println("[AUTORUN] Camera state still UNKNOWN - sending START once.");
        startRecordingWithVerification("state UNKNOWN after wait");
    }
}

// ============================================================
// DISARM
// ============================================================

void AutoRun::handleDisarmState()
{
    Logger.println();

    Logger.println(
        "========================================"
    );

    Logger.println(
        "[AUTORUN] AIRCRAFT -> DISARMED"
    );

    Logger.println(
        "[AUTORUN] New camera decision pending."
    );

    Logger.println(
        "========================================"
    );

    Logger.println();


    _startVerificationPending = false;


    if (_camera->isRecordingKnown())
    {
        if (_camera->isRecording())
        {
            Logger.println(
                "[AUTORUN] Camera:   RECORDING"
            );

            Logger.println(
                "[AUTORUN] Camera still recording after DISARM."
            );

            Logger.println(
                "[AUTORUN] Sending STOP recording..."
            );


            _camera->shutter();


            Logger.println(
                "[AUTORUN] STOP command sent."
            );

            Logger.println(
                "[AUTORUN] Decision completed."
            );
        }
        else
        {
            Logger.println(
                "[AUTORUN] Camera:   STOPPED"
            );

            Logger.println(
                "[AUTORUN] Camera already stopped."
            );

            Logger.println(
                "[AUTORUN] No command required."
            );
        }


        return;
    }


    Logger.println(
        "[AUTORUN] Camera:   UNKNOWN"
    );

    Logger.println(
        "[AUTORUN] Camera recording state UNKNOWN."
    );

    Logger.println(
        "[AUTORUN] No STOP command sent."
    );

    Logger.println(
        "[AUTORUN] Decision completed."
    );
}


// ============================================================
// START RECORDING + VERIFICATION
// ============================================================

void AutoRun::startRecordingWithVerification(
    const char *reason
)
{
    if (!_camera)
        return;


    if (!_camera->isCommandChannelReady())
    {
        Logger.println(
            "[AUTORUN] Cannot START: CE82 command channel not ready."
        );

        return;
    }


    Logger.println();

    Logger.println(
        "[AUTORUN] ----------------------------------------"
    );

    Logger.println(
        "[AUTORUN] START recording"
    );

    Logger.printf(
        "[AUTORUN] Reason: %s\n",
        reason
    );

    Logger.println(
        "[AUTORUN] Sending SHUTTER..."
    );

    Logger.println(
        "[AUTORUN] ----------------------------------------"
    );


    _startVerificationPending = true;

    _startVerificationStartedAt =
        millis();

_startBaselinePacket = _camera->getLastPacketTime();


    _camera->shutter();


    Logger.println(
        "[AUTORUN] START command sent."
    );

    Logger.println(
        "[AUTORUN] Waiting for CE81 recording confirmation..."
    );
}


// ============================================================
// VERIFY START
// ============================================================

void AutoRun::verifyStartCommand()
{
    if (!_startVerificationPending)
        return;

    const unsigned long now = millis();
    const bool timedOut = (now - _startVerificationStartedAt) >= START_VERIFY_TIMEOUT;

    // Considera solo pacchetti CE81 arrivati DOPO l'invio dello shutter.
    if (_camera->getLastPacketTime() <= _startBaselinePacket)
    {
        if (timedOut)
        {
            Logger.println("[AUTORUN] START verification timeout: no new CE81.");
            _startVerificationPending = false;
        }
        return;
    }

    if (_camera->isRecordingKnown() && _camera->isRecording())
    {
        Logger.printf("[AUTORUN] START CONFIRMED by CE81. Timer: %s\n",
                      _camera->getRecordingTimer().c_str());
        _startVerificationPending = false;
        return;
    }

    const String timer = _camera->getRecordingTimer();
    if (timer.length() > 0 && timer != "00:00:00")
    {
        Logger.printf("[AUTORUN] START CONFIRMED by timer: %s\n", timer.c_str());
        _startVerificationPending = false;
        return;
    }

    if (timedOut)
    {
        Logger.println("[AUTORUN] WARNING: new CE81 received but camera NOT recording.");
        _startVerificationPending = false;
    }
}

// ============================================================
// SYNCHRONIZE CAMERA WITH AIRCRAFT
// ============================================================

void AutoRun::synchronizeCameraWithAircraft()
{
    if (!_camera || !_fc)
        return;

    if (!_camera->isCommandChannelReady())
    {
        Logger.println("[AUTORUN] Synchronization aborted: CE82 not ready");
        return;
    }

    if (!_fc->isArmKnown())
    {
        Logger.println("[AUTORUN] Synchronization: aircraft state unknown, skipped");
        return;
    }

    const bool armed = _fc->isArmed();

    Logger.printf("[AUTORUN] Synchronizing: aircraft %s\n",
                  armed ? "ARMED" : "DISARMED");

    // Allinea _lastArmed: evita un secondo evento ARM e un secondo shutter.
    _lastArmed = armed;
    _disarmPending = false;

    if (armed)
        decideStartRecording("startup synchronization");
}

// ============================================================
// STATE NAME
// ============================================================

const char *AutoRun::getStateName() const
{
    switch (_state)
    {
        case BOOT:
            return "BOOT";

        case WAKE:
            return "WAKE";

        case WAIT_CONNECTION:
            return "WAIT_CONNECTION";

        case CAMERA_AWAKE_GATT_OFFLINE:
            return "CAMERA_AWAKE_GATT_OFFLINE";

        case CONNECTION_SETTLE:
            return "CONNECTION_SETTLE";

        case READY:
            return "READY";

        case CAMERA_OFFLINE:
            return "CAMERA_OFFLINE";

        case RECONNECT_WAIT:
            return "RECONNECT_WAIT";

        default:
            return "UNKNOWN";
    }
}