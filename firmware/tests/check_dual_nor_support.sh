#!/usr/bin/env sh
set -eu

BASE_DIR=${1:?usage: check_dual_nor_support.sh PATH_TO_FM1_BASE}
BSP_DIR="$BASE_DIR/bsp"
ALLOWLIST="$BASE_DIR/device/fm1_flash_ok.h"
APP="$BASE_DIR/device/main_fm1.c"
PLAT="$BASE_DIR/device/plat_fm1.c"
DRIVER="$BSP_DIR/chip/fm1_flash.h"
LOADER="$BSP_DIR/loader/loader.c"
TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

# The exact two 1 MiB FM-1 NOR parts are accepted; unknown IDs fail closed.
grep -Fq '0x856014u' "$ALLOWLIST"
grep -Fq '0xB36014u' "$ALLOWLIST"
cat > "$TMP_DIR/jedec_contract.c" <<'EOF'
#include "fm1_flash_ok.h"
_Static_assert(FM1B_FLASH_JEDEC_OK(0x856014u), "Puya P25Q80 must be accepted");
_Static_assert(FM1B_FLASH_JEDEC_OK(0xB36014u), "UC25HQ80 must be accepted");
_Static_assert(!FM1B_FLASH_JEDEC_OK(0x000000u), "unknown JEDEC ID must be rejected");
_Static_assert(!FM1B_FLASH_JEDEC_OK(0xFFFFFFu), "all-ones JEDEC read must be rejected");
int main(void) { return 0; }
EOF
cc -std=c11 -Wall -Wextra -Werror -I "$BASE_DIR/device" "$TMP_DIR/jedec_contract.c" -o "$TMP_DIR/jedec_contract"
"$TMP_DIR/jedec_contract"

# App-side detection gates persistent storage, data writes and OTA.
grep -Fq 'flash_ok = FM1B_FLASH_JEDEC_OK(id)' "$APP"
grep -Fq 'return flash_ok ? st_save(obj, src, len) : -9;' "$PLAT"
grep -Fq 'return flash_ok && PLAT_DATA_OK(off, n)' "$PLAT"

# The newer UC25HQ80 board uses its newer panel clock selection.
grep -Fq 'if (id == 0xB36014u)' "$APP"
grep -Fq 'lcd_baud_run = LCD_BAUD_NEWER' "$APP"

# The common RAM SPI driver identifies both parts and uses common read/program/erase paths.
grep -Fq '0x856014 (Puya P25Q80) or 0xB36014 (UC25HQ80)' "$DRIVER"
grep -Fq 'fl_erase4k_ram' "$DRIVER"
grep -Fq 'fl_prog_ram' "$DRIVER"
grep -Fq 'fl_read_ram' "$DRIVER"

# The reset-started loader must independently enforce the same allowlist.
grep -Fq 'FM1B_FLASH_JEDEC_OK' "$LOADER"
grep -Fq 'ldr_screen_unsupported();' "$LOADER"
grep -Fq 'if (!ldr_flash_ok)' "$LOADER"

echo "DUAL-NOR CONTRACT PASS: Puya 0x856014, UC25HQ80 0xB36014; unknown IDs fail closed"
