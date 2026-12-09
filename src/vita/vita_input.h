#ifndef _BS_VITA_INPUT_H_
#define _BS_VITA_INPUT_H_

#include <stdbool.h>
#include "runner.h"

#define VITA_SCREEN_WIDTH  960
#define VITA_SCREEN_HEIGHT 544

/**
 * Initialize PSVita controller, touch sampling, and optional keys.ini mapping.
 */
void VitaInput_init(void);

/**
 * Poll PSVita physical controls, rear touchpad (L2/R2/L3/R3), front touchscreen,
 * and optional keys.ini keyboard/mouse mappings into the Runner's input state.
 */
void VitaInput_poll(Runner *runner);

/**
 * Get the current mouse/touch cursor position in Vita screen coordinates (960x544).
 */
void VitaInput_getMousePos(double *xPos, double *yPos);

#endif /* _BS_VITA_INPUT_H_ */
