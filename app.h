/* SPDX-License-Identifier: MPL-2.0 */
/* Helm & Ito: the app's half of the contract with fm1-base. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "HELM & ITO"
#define APP_SPLASH_RGB RGB(255, 170, 196)
#define APP_BLOCK 256u                   /* 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define APP_CANVAS_PX (240u * 140u)
#define APP_OVERLOAD                     /* the render ran long: a voice fewer, never a dropout for good */

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BANK, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDA000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
void app_overload(void);

#define APP_HOST_EXPECT                  /* the simulator's checks: any parameter by number (pN), page, voices .. */
int app_expect(const char *what, int *got);
