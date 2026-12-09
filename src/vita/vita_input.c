// This file has been hugely derived from https://github.com/Rinnegatamante/yoyoloader_vita/tree/master/loader/gamepad.c

#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/clib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vita_input.h"
#include "runner_gamepad.h"
#include "runner_keyboard.h"
#include "runner_mouse.h"
#include "input_recording.h"
#include "platformdefs.h"
#include "log.h"


#define VITA_MAX_CONTROLLERS 4
#define VITA_NUM_BUTTONS     16
#define VITA_ANALOG_DEADZONE 30

#define VITA_TOUCH_MAX_X 1920.0
#define VITA_TOUCH_MAX_Y 1088.0

enum {
    VITA_MAP_DISABLED = 0,
    VITA_MAP_CAMERA_MODE,
    VITA_MAP_CURSOR_MODE
};

enum {
    VITA_BTN_CROSS = 0,
    VITA_BTN_CIRCLE,
    VITA_BTN_SQUARE,
    VITA_BTN_TRIANGLE,
    VITA_BTN_L1,
    VITA_BTN_R1,
    VITA_BTN_L2,
    VITA_BTN_R2,
    VITA_BTN_SELECT,
    VITA_BTN_START,
    VITA_BTN_L3,
    VITA_BTN_R3,
    VITA_BTN_UP,
    VITA_BTN_DOWN,
    VITA_BTN_LEFT,
    VITA_BTN_RIGHT,
    VITA_BTN_LEFT_ANALOG,
    VITA_BTN_RIGHT_ANALOG
};

#define VITA_KEY_UNMAPPED (-1)
#define VITA_KEY_LMOUSE   (-2)
#define VITA_KEY_RMOUSE   (-3)

typedef struct {
    const char *name;
    int32_t keyCode;
} VitaSpecialKey;

static const VitaSpecialKey kSpecialKeys[] = {
    {"ENTER",       VK_ENTER},
    {"SHIFT",       VK_SHIFT},
    {"CTRL",        VK_CONTROL},
    {"ALT",         VK_ALT},
    {"ESC",         VK_ESCAPE},
    {"SPACE",       VK_SPACE},
    {"BACKSPACE",   VK_BACKSPACE},
    {"TAB",         VK_TAB},
    {"LEFT",        VK_LEFT},
    {"RIGHT",       VK_RIGHT},
    {"UP",          VK_UP},
    {"DOWN",        VK_DOWN},
    {"HOME",        VK_HOME},
    {"END",         VK_END},
    {"DEL",         VK_DELETE},
    {"INS",         VK_INSERT},
    {"PAGEUP",      VK_PAGEUP},
    {"PAGEDOWN",    VK_PAGEDOWN},
    {"F1",          VK_F1},
    {"F2",          VK_F2},
    {"F3",          VK_F3},
    {"F4",          VK_F4},
    {"F5",          VK_F5},
    {"F6",          VK_F6},
    {"F7",          VK_F7},
    {"F8",          VK_F8},
    {"F9",          VK_F9},
    {"F10",         VK_F10},
    {"F11",         VK_F11},
    {"F12",         VK_F12},
};

static bool s_hasKbMapping = false;
static int s_analogAsKeys = VITA_MAP_DISABLED;
static int s_analogAsMouse = VITA_MAP_DISABLED;
static int32_t s_keyboardMapping[VITA_NUM_BUTTONS];
static bool s_prevKeyPressed[VITA_NUM_BUTTONS];

static double s_mouseX = VITA_SCREEN_WIDTH * 0.5;
static double s_mouseY = VITA_SCREEN_HEIGHT * 0.5;
static bool s_prevLeftMouseDown = false;
static bool s_prevRightMouseDown = false;

static float stickByteToFloat(unsigned char raw) {
    float val = ((float)raw - 127.5f) / 127.5f;
    if (val < -1.0f) return -1.0f;
    if (val > 1.0f) return 1.0f;
    return val;
}

static void parseKeyMappingValue(int btn, const char *val) {
    size_t len = strlen(val);
    while (len > 0 && (val[len - 1] == '\r' || val[len - 1] == '\n' || val[len - 1] == ' ')) {
        len--;
    }
    if (len == 0) return;

    if (len > 1) {
        if (strncmp("CODE", val, 4) == 0) {
            s_keyboardMapping[btn] = (int32_t)strtol(&val[4], NULL, 10);
            return;
        }
        if (strcmp("LMOUSE", val) == 0 || strncmp("LMOUSE", val, 6) == 0) {
            s_keyboardMapping[btn] = VITA_KEY_LMOUSE;
            return;
        }
        if (strcmp("RMOUSE", val) == 0 || strncmp("RMOUSE", val, 6) == 0) {
            s_keyboardMapping[btn] = VITA_KEY_RMOUSE;
            return;
        }
        size_t numSpecials = sizeof(kSpecialKeys) / sizeof(kSpecialKeys[0]);
        for (size_t i = 0; i < numSpecials; i++) {
            size_t nameLen = strlen(kSpecialKeys[i].name);
            if (len == nameLen && strncmp(kSpecialKeys[i].name, val, nameLen) == 0) {
                s_keyboardMapping[btn] = kSpecialKeys[i].keyCode;
                return;
            }
        }
    }

    // Single ASCII character (GML expects uppercase 'A'-'Z' for letter keys)
    unsigned char ch = (unsigned char)val[0];
    if (ch >= 'a' && ch <= 'z') {
        ch = (unsigned char)(ch - 'a' + 'A');
    }
    s_keyboardMapping[btn] = (int32_t)ch;
}

static void parseAnalogMapping(int idx, const char *val) {
    if (strncmp("ON", val, 2) == 0) {
        if (idx == VITA_BTN_LEFT_ANALOG) {
            s_analogAsKeys = 1;
        } else if (idx == VITA_BTN_RIGHT_ANALOG) {
            s_analogAsMouse = (val[2] == '2') ? VITA_MAP_CURSOR_MODE : VITA_MAP_CAMERA_MODE;
        }
    }
}

static void loadKeysIni(void) {
    for (int i = 0; i < VITA_NUM_BUTTONS; i++) {
        s_keyboardMapping[i] = VITA_KEY_UNMAPPED;
        s_prevKeyPressed[i] = false;
    }

    FILE *f = fopen("ux0:data/butterscotch/keys.ini", "r");
    if (!f) {
        f = fopen("app0:keys.ini", "r");
    }
    if (!f) {
        return;
    }

    logInfo("VitaInput: Loaded keys.ini mapping\n");
    char keyBuf[32];
    char valBuf[64];
    while (fscanf(f, "%31[^=]=%63[^\n]\n", keyBuf, valBuf) == 2) {
        if (strcmp("CROSS", keyBuf) == 0)         parseKeyMappingValue(VITA_BTN_CROSS, valBuf);
        else if (strcmp("CIRCLE", keyBuf) == 0)   parseKeyMappingValue(VITA_BTN_CIRCLE, valBuf);
        else if (strcmp("SQUARE", keyBuf) == 0)   parseKeyMappingValue(VITA_BTN_SQUARE, valBuf);
        else if (strcmp("TRIANGLE", keyBuf) == 0) parseKeyMappingValue(VITA_BTN_TRIANGLE, valBuf);
        else if (strcmp("UP", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_UP, valBuf);
        else if (strcmp("DOWN", keyBuf) == 0)     parseKeyMappingValue(VITA_BTN_DOWN, valBuf);
        else if (strcmp("LEFT", keyBuf) == 0)     parseKeyMappingValue(VITA_BTN_LEFT, valBuf);
        else if (strcmp("RIGHT", keyBuf) == 0)    parseKeyMappingValue(VITA_BTN_RIGHT, valBuf);
        else if (strcmp("SELECT", keyBuf) == 0)   parseKeyMappingValue(VITA_BTN_SELECT, valBuf);
        else if (strcmp("START", keyBuf) == 0)    parseKeyMappingValue(VITA_BTN_START, valBuf);
        else if (strcmp("L1", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_L1, valBuf);
        else if (strcmp("R1", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_R1, valBuf);
        else if (strcmp("L2", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_L2, valBuf);
        else if (strcmp("R2", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_R2, valBuf);
        else if (strcmp("L3", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_L3, valBuf);
        else if (strcmp("R3", keyBuf) == 0)       parseKeyMappingValue(VITA_BTN_R3, valBuf);
        else if (strcmp("LANALOG", keyBuf) == 0)  parseAnalogMapping(VITA_BTN_LEFT_ANALOG, valBuf);
        else if (strcmp("RANALOG", keyBuf) == 0)  parseAnalogMapping(VITA_BTN_RIGHT_ANALOG, valBuf);
    }
    fclose(f);
    s_hasKbMapping = true;
}

static const char *controllerDescriptionForType(uint8_t portType) {
    switch (portType) {
        case SCE_CTRL_TYPE_DS3:  return "DualShock 3 Controller";
        case SCE_CTRL_TYPE_DS4:  return "DualShock 4 Controller";
        case SCE_CTRL_TYPE_VIRT: return "PS TV Virtual Controller";
        case SCE_CTRL_TYPE_PHY:
        default:                 return "PS Vita Controller";
    }
}

void VitaInput_init(void) {
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);
    loadKeysIni();
}

void VitaInput_getMousePos(double *xPos, double *yPos) {
    if (xPos) *xPos = s_mouseX;
    if (yPos) *yPos = s_mouseY;
}

void VitaInput_poll(Runner *runner) {
    if (!runner) return;

    RunnerGamepadState *gp = runner->gamepads;
    RunnerKeyboardState *kb = runner->keyboard;
    RunnerMouseState *mouse = runner->mouse;
    bool playbackActive = InputRecording_isPlaybackActive(globalInputRecording);

    bool multiSupported = (sceCtrlIsMultiControllerSupported() != 0);
    SceCtrlPortInfo portInfo;
    int activePorts[VITA_MAX_CONTROLLERS];
    uint8_t portTypes[VITA_MAX_CONTROLLERS];
    int numControllers = 0;

    if (multiSupported) {
        sceCtrlGetControllerPortInfo(&portInfo);
        for (int i = 0; i < VITA_MAX_CONTROLLERS; i++) {
            uint8_t ptype = portInfo.port[i + 1];
            portTypes[i] = ptype;
            if (ptype != SCE_CTRL_TYPE_UNPAIRED) {
                activePorts[i] = 1;
                numControllers++;
            } else {
                activePorts[i] = 0;
            }
        }
    } else {
        activePorts[0] = 1;
        portTypes[0] = SCE_CTRL_TYPE_PHY;
        numControllers = 1;
        for (int i = 1; i < VITA_MAX_CONTROLLERS; i++) {
            activePorts[i] = 0;
            portTypes[i] = SCE_CTRL_TYPE_UNPAIRED;
        }
    }

    if (gp) {
        gp->connectedCount = 0;
    }

    bool anyLeftMouse = false;
    bool anyRightMouse = false;

    for (int i = 0; i < MAX_GAMEPADS; i++) {
        GamepadSlot *slot = gp ? &gp->slots[i] : NULL;
        if (slot) {
            sceClibMemcpy(slot->buttonDownPrev, slot->buttonDown, sizeof(slot->buttonDown));
            sceClibMemset(slot->buttonDown, 0, sizeof(slot->buttonDown));
            sceClibMemset(slot->buttonValue, 0, sizeof(slot->buttonValue));
            sceClibMemset(slot->axisValue, 0, sizeof(slot->axisValue));
        }

        if (i >= VITA_MAX_CONTROLLERS || !activePorts[i]) {
            if (slot) {
                slot->connected = false;
                slot->guid[0] = '\0';
            }
            continue;
        }

        SceCtrlData pad;
        sceClibMemset(&pad, 0, sizeof(pad));
        int ctrlPort = (numControllers == 1 && i == 0) ? 0 : (i + 1);
        int res = sceCtrlPeekBufferPositiveExt2(ctrlPort, &pad, 1);
        if (res < 0) {
            if (ctrlPort == 0) {
                res = sceCtrlPeekBufferPositive(0, &pad, 1);
            }
            if (res < 0) {
                if (slot) {
                    slot->connected = false;
                    slot->guid[0] = '\0';
                }
                continue;
            }
        }

        bool btnStates[VITA_NUM_BUTTONS] = {
            (pad.buttons & SCE_CTRL_CROSS) != 0,
            (pad.buttons & SCE_CTRL_CIRCLE) != 0,
            (pad.buttons & SCE_CTRL_SQUARE) != 0,
            (pad.buttons & SCE_CTRL_TRIANGLE) != 0,
            (pad.buttons & SCE_CTRL_L1) != 0,
            (pad.buttons & SCE_CTRL_R1) != 0,
            (pad.buttons & SCE_CTRL_L2) != 0,
            (pad.buttons & SCE_CTRL_R2) != 0,
            (pad.buttons & SCE_CTRL_SELECT) != 0,
            (pad.buttons & SCE_CTRL_START) != 0,
            (pad.buttons & SCE_CTRL_L3) != 0,
            (pad.buttons & SCE_CTRL_R3) != 0,
            (pad.buttons & SCE_CTRL_UP) != 0,
            (pad.buttons & SCE_CTRL_DOWN) != 0,
            (pad.buttons & SCE_CTRL_LEFT) != 0,
            (pad.buttons & SCE_CTRL_RIGHT) != 0,
        };

        // Rear touchpad emulation for L2/R2/L3/R3 on handheld Vita (single controller)
        if (numControllers == 1 && i == 0) {
            SceTouchData backTouch;
            if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &backTouch, 1) > 0) {
                for (uint32_t j = 0; j < backTouch.reportNum && j < SCE_TOUCH_MAX_REPORT; j++) {
                    int16_t tx = backTouch.report[j].x;
                    int16_t ty = backTouch.report[j].y;
                    if (tx > 960) {
                        if (ty > 544) btnStates[VITA_BTN_R3] = true;
                        else          btnStates[VITA_BTN_R2] = true;
                    } else {
                        if (ty > 544) btnStates[VITA_BTN_L3] = true;
                        else          btnStates[VITA_BTN_L2] = true;
                    }
                }
            }
        }

        // Optional keys.ini keyboard & right-analog mouse mapping (applied for primary controller)
        if (i == 0 && !playbackActive && s_hasKbMapping) {
            for (int j = 0; j < VITA_NUM_BUTTONS; j++) {
                int32_t mapped = s_keyboardMapping[j];
                if (mapped == VITA_KEY_UNMAPPED) {
                    if (slot) slot->buttonDown[j] = btnStates[j];
                    continue;
                }

                bool pressed = btnStates[j];
                if (s_analogAsKeys && j >= VITA_BTN_UP && j <= VITA_BTN_RIGHT) {
                    if (j == VITA_BTN_LEFT  && pad.lx < 127 - VITA_ANALOG_DEADZONE) pressed = true;
                    if (j == VITA_BTN_RIGHT && pad.lx > 127 + VITA_ANALOG_DEADZONE) pressed = true;
                    if (j == VITA_BTN_UP    && pad.ly < 127 - VITA_ANALOG_DEADZONE) pressed = true;
                    if (j == VITA_BTN_DOWN  && pad.ly > 127 + VITA_ANALOG_DEADZONE) pressed = true;
                }

                if (mapped == VITA_KEY_LMOUSE) {
                    if (pressed) anyLeftMouse = true;
                } else if (mapped == VITA_KEY_RMOUSE) {
                    if (pressed) anyRightMouse = true;
                } else if (kb) {
                    if (pressed && !s_prevKeyPressed[j]) {
                        RunnerKeyboard_onKeyDown(kb, mapped);
                    } else if (!pressed && s_prevKeyPressed[j]) {
                        RunnerKeyboard_onKeyUp(kb, mapped);
                    }
                }
                s_prevKeyPressed[j] = pressed;
            }
        } else if (slot) {
            for (int j = 0; j < VITA_NUM_BUTTONS; j++) {
                slot->buttonDown[j] = btnStates[j];
            }
        }

        if (i == 0 && s_analogAsMouse != VITA_MAP_DISABLED) {
            if (s_analogAsMouse == VITA_MAP_CAMERA_MODE) {
                s_mouseX = (pad.rx > 127 - VITA_ANALOG_DEADZONE && pad.rx < 127 + VITA_ANALOG_DEADZONE)
                    ? (VITA_SCREEN_WIDTH * 0.5)
                    : (((double)pad.rx * VITA_SCREEN_WIDTH) / 255.0);
                s_mouseY = (pad.ry > 127 - VITA_ANALOG_DEADZONE && pad.ry < 127 + VITA_ANALOG_DEADZONE)
                    ? (VITA_SCREEN_HEIGHT * 0.5)
                    : (((double)pad.ry * VITA_SCREEN_HEIGHT) / 255.0);
            } else if (s_analogAsMouse == VITA_MAP_CURSOR_MODE) {
                if (pad.rx <= 127 - VITA_ANALOG_DEADZONE || pad.rx >= 127 + VITA_ANALOG_DEADZONE) {
                    s_mouseX += (double)((int)pad.rx - 127) * 0.25;
                }
                if (pad.ry <= 127 - VITA_ANALOG_DEADZONE || pad.ry >= 127 + VITA_ANALOG_DEADZONE) {
                    s_mouseY += (double)((int)pad.ry - 127) * 0.25;
                }
                if (s_mouseX < 0.0) s_mouseX = 0.0;
                if (s_mouseX > VITA_SCREEN_WIDTH) s_mouseX = VITA_SCREEN_WIDTH;
                if (s_mouseY < 0.0) s_mouseY = 0.0;
                if (s_mouseY > VITA_SCREEN_HEIGHT) s_mouseY = VITA_SCREEN_HEIGHT;
            }
        }

        if (slot) {
            slot->buttonDown[16] = (pad.buttons & SCE_CTRL_PSBUTTON) != 0;

            slot->axisValue[0] = stickByteToFloat(pad.lx);
            slot->axisValue[1] = stickByteToFloat(pad.ly);
            slot->axisValue[2] = stickByteToFloat(pad.rx);
            slot->axisValue[3] = stickByteToFloat(pad.ry);

            for (int btn = 0; btn < GP_BUTTON_COUNT; btn++) {
                slot->buttonValue[btn] = slot->buttonDown[btn] ? 1.0f : 0.0f;
                bool wasDown = slot->buttonDownPrev[btn];
                if (slot->buttonDown[btn] && !wasDown) slot->buttonPressed[btn] = true;
                if (!slot->buttonDown[btn] && wasDown) slot->buttonReleased[btn] = true;
            }

            if (!slot->connected) {
                snprintf(slot->description, sizeof(slot->description), "%s", controllerDescriptionForType(portTypes[i]));
                snprintf(slot->guid, sizeof(slot->guid), "psvita-%d", i);
                slot->jid = i;
            }
            slot->connected = true;
            gp->connectedCount++;
        }
    }

    // Front touchscreen -> mouse position & left click
    if (!playbackActive) {
        SceTouchData frontTouch;
        if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &frontTouch, 1) > 0 && frontTouch.reportNum > 0) {
            s_mouseX = ((double)frontTouch.report[0].x / VITA_TOUCH_MAX_X) * VITA_SCREEN_WIDTH;
            s_mouseY = ((double)frontTouch.report[0].y / VITA_TOUCH_MAX_Y) * VITA_SCREEN_HEIGHT;
            if (s_mouseX < 0.0) s_mouseX = 0.0;
            if (s_mouseX > VITA_SCREEN_WIDTH) s_mouseX = VITA_SCREEN_WIDTH;
            if (s_mouseY < 0.0) s_mouseY = 0.0;
            if (s_mouseY > VITA_SCREEN_HEIGHT) s_mouseY = VITA_SCREEN_HEIGHT;
            anyLeftMouse = true;
        }

        if (mouse) {
            if (anyLeftMouse && !s_prevLeftMouseDown) {
                RunnerMouse_onButtonDown(mouse, GML_MB_LEFT);
            } else if (!anyLeftMouse && s_prevLeftMouseDown) {
                RunnerMouse_onButtonUp(mouse, GML_MB_LEFT);
            }

            if (anyRightMouse && !s_prevRightMouseDown) {
                RunnerMouse_onButtonDown(mouse, GML_MB_RIGHT);
            } else if (!anyRightMouse && s_prevRightMouseDown) {
                RunnerMouse_onButtonUp(mouse, GML_MB_RIGHT);
            }
        }
        s_prevLeftMouseDown = anyLeftMouse;
        s_prevRightMouseDown = anyRightMouse;
    }
}
