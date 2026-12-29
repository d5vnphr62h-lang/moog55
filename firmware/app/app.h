/* M55 Pocket app contract for fm1-base. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "M55 POCKET"
#define APP_SPLASH_RGB RGB(112, 42, 68)
#define APP_BLOCK 256u
/* Full 240x240 canvas; fm1-base defaults to 240x144 and cuts the rest. Costs 115200 B of pool. */
#define APP_CANVAS_PX (240u * 240u)
#define APP_TOUCH
#define APP_HOST_EXPECT
#define APP_USB_STATS

/* Keep the first three object IDs stable: settings, panel calibration, BLE bonds.
 * Four independent A/B pairs occupy the checked 0x97000..0x9EFFF user-data window. */
enum {
    OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE,
    OBJ_USER_PATCH0, OBJ_USER_PATCH1, OBJ_USER_PATCH2, OBJ_USER_PATCH3,
    OBJ_NOBJ
};
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0x97000u, 0x99000u, 0x9B000u, 0x9D000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
int app_expect(const char *what, int *got);
