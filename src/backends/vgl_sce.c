#include <ctype.h>
#include <vitaGL.h>
#include <psp2/kernel/processmgr.h>

#include "stdio_compat.h"
#include "common.h"
#include "platformdefs.h"
#include "gettime.h"
#include "runner_mouse.h"
#include "dialog.h"
#include "vita_input.h"


#define SCREEN_WIDTH VITA_SCREEN_WIDTH
#define SCREEN_HEIGHT VITA_SCREEN_HEIGHT

static Runner *g_runner;
static bool ime_active = false;
static bool msg_active = false;

bool platformInit(int32_t reqW, int32_t reqH, const char *title, bool headless, bool fullscreen) {
    (void)reqW;
    (void)reqH;
    (void)title;
    (void)headless;
    (void)fullscreen;
    VitaInput_init();
    return true;
}

bool platformGetWindowFullscreen(void) {
    return true;
}

void platformSetWindowFullscreen(bool fullscreen) {
    (void)fullscreen;
}

bool platformGetWindowFocus(void) {
    return true;
}

void platformSetWindowFocus(bool focus) {
    (void)focus;
}

bool platformGetWindowPosition(int32_t* xPos, int32_t* yPos) {
    if (xPos) *xPos = 0;
    if (yPos) *yPos = 0;
    return true;
}

void platformSetWindowPosition(int32_t xPos, int32_t yPos) {
    (void)xPos;
    (void)yPos;
}

void platformGetCursor(int* cursor) {
    if (cursor) *cursor = GML_CR_DEFAULT;
}

void platformSetCursor(int cursor) {
    (void)cursor;
}

void platformInitFunctions(Runner *runner) {
    g_runner = runner;
    runner->windowHasFocus = platformGetWindowFocus;
    runner->setCursor = platformSetCursor;
    runner->getWindowPosition = platformGetWindowPosition;
    runner->setWindowPosition = platformSetWindowPosition;
    runner->getWindowFullscreen = platformGetWindowFullscreen;
    runner->setWindowFullscreen = platformSetWindowFullscreen;
    runner->currentCursor = GML_CR_DEFAULT;
}

void platformExit(void) {
    sceKernelExitProcess(0);
}

void platformSwapBuffers(void) {
	if (ime_active) {
		char *r = get_ime_dialog_result();
		if (r) {
			//get_string_async
			ime_active = false;
		}
		vglSwapBuffers(GL_TRUE);
	} else if (msg_active) {
		if (get_msg_dialog_result()) {
			//show_question_async
			msg_active = false;
		}
		vglSwapBuffers(GL_TRUE);
	} else {
		vglSwapBuffers(GL_FALSE);
	}
}

void *platformGetProcAddress(const char *name) {
    return vglGetProcAddress(name);
}

bool platformHandleEvents(void) {
    VitaInput_poll(g_runner);
    return false;
}

void platformGetMousePos(double *xPos, double *yPos) {
    VitaInput_getMousePos(xPos, yPos);
}

bool platformGetWindowSize(int32_t* outW, int32_t* outH) {
    if (!outW || !outH) return false;
    *outW = SCREEN_WIDTH;
    *outH = SCREEN_HEIGHT;
    return true;
}

bool platformGetScaledWindowSize(int32_t* outW, int32_t* outH) {
        if (!outW || !outH) return false;
        *outW = SCREEN_WIDTH;
        *outH = SCREEN_HEIGHT;
        return true;


}
void platformSetWindowSize(int32_t width, int32_t height) {
    (void)width;
    (void)height;
}
void platformSetWindowTitle(const char* title) {
    (void)title;
}

void platformSleepUntil(uint64_t time) {
    uint64_t now = nowNanos();
    if (time <= now) {
        return;
    }
    uint64_t diffUs = (time - now) / 1000ULL;
    if (diffUs > 1000000ULL) {
        diffUs = 1000000ULL;
    }
    if (diffUs > 0) {
        sceKernelDelayThread((uint32_t)diffUs);
    }
}
