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
#define APP_STATS
#define APP_STATS_LAYOUT "usb_alt 1 host_active 1 button_edges 1 encoder_events 1 touch_edges 1 usb_packets 2"
#define APP_STATS_QUIET
#define APP_HOST_EXPECT
#define APP_USB_STATS

/* Keep existing object IDs stable. Eight independent A/B pairs occupy the
 * checked 0x97000..0xA6FFF user-data window. */
enum {
    OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE,
    OBJ_USER_PATCH0, OBJ_USER_PATCH1, OBJ_USER_PATCH2, OBJ_USER_PATCH3,
    OBJ_USER_PATCH4, OBJ_USER_PATCH5, OBJ_USER_PATCH6, OBJ_USER_PATCH7,
    OBJ_NOBJ
};
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0x97000u, 0x99000u, 0x9B000u, 0x9D000u, 0x9F000u, 0xA1000u, 0xA3000u, 0xA5000u}

void app_init(void);
void app_stats(uint8_t out[PLAT_STATS_APP]);
int app_stats_quiet(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
int app_expect(const char *what, int *got);
