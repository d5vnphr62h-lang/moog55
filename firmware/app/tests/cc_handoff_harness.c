/*
 * Host characterization of the production app-level MIDI CC patch handoff.
 * Includes app.c so the real midi_apply_control_cc()/flush_patch_update()
 * functions are exercised. This is a deterministic single-thread host test.
 */
#include "app.h"

static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *pixels)
{ (void)x; (void)y; (void)w; (void)h; (void)pixels; }
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t color)
{ (void)x; (void)y; (void)w; (void)h; (void)color; }

#include "gfx.c"
#include "../app.c"

#include <stdio.h>
#include <stdlib.h>

uint32_t plat_lock(void) { return 0u; }
void plat_unlock(uint32_t state) { (void)state; }
uint32_t touch_keys(void) { return 0u; }
void plat_midi_send(uint32_t packet, uint32_t destinations)
{ (void)packet; (void)destinations; }

static int fail(const char *message)
{
    fprintf(stderr, "FAIL M55-CC-HANDOFF-01: %s\\n", message);
    return 1;
}

int main(void)
{
    unsigned i;
    unsigned head;
    unsigned tail;
    float original_init_cutoff;

    memset(&engine, 0, sizeof engine);
    m55_engine_init(&engine, 48000.0f);
    ui_patch = engine.current_patch;
    base_patch = engine.current_patch;
    original_init_cutoff = base_patch.vcf_cutoff_hz;

    /* INIT edits update the RAM working buffer, never persistent storage. */
    preset_index = M55_INIT_PATCH_INDEX;
    patch_pending = 0u;
    midi_apply_control_cc(40u, 127u);
    if (!patch_pending) return fail("INIT CC did not mark the patch dirty");
    if (base_patch.vcf_cutoff_hz != ui_patch.vcf_cutoff_hz)
        return fail("INIT edit did not update the INIT working mirror");
    if (base_patch.vcf_cutoff_hz == original_init_cutoff)
        return fail("INIT edit did not change the expected parameter");

    /* A non-INIT patch edit must not mutate the INIT working mirror. */
    preset_index = 0u;
    ui_patch = engine.current_patch;
    patch_pending = 0u;
    base_patch.vcf_cutoff_hz = original_init_cutoff;
    midi_apply_control_cc(40u, 0u);
    if (base_patch.vcf_cutoff_hz != original_init_cutoff)
        return fail("non-INIT CC changed the INIT working mirror");

    /* A burst of CC updates before the main-loop flush must coalesce into
     * one pending patch snapshot, not one queue entry per MIDI message. */
    memset(&engine, 0, sizeof engine);
    m55_engine_init(&engine, 48000.0f);
    ui_patch = engine.current_patch;
    preset_index = 0u;
    patch_pending = 0u;
    for (i = 0u; i < 128u; ++i)
        midi_apply_control_cc(40u, (uint8_t)(i & 0x7Fu));
    if (!patch_pending)
        return fail("CC burst did not leave a pending patch update");
    head = atomic_load_explicit(&engine.patch_head, memory_order_acquire);
    tail = atomic_load_explicit(&engine.patch_tail, memory_order_acquire);
    if (head != tail)
        return fail("CC burst published snapshots before the main-loop flush");
    flush_patch_update();
    head = atomic_load_explicit(&engine.patch_head, memory_order_acquire);
    tail = atomic_load_explicit(&engine.patch_tail, memory_order_acquire);
    if ((head - tail) != 1u)
        return fail("CC burst did not coalesce to exactly one patch snapshot");
    if (patch_pending)
        return fail("successful patch flush left the dirty flag set");

    printf("PASS M55-CC-HANDOFF-01: INIT mirror isolation and 128-message CC burst coalesced to one patch snapshot.\\n");
    printf("LIMITATION: deterministic host test of app-level handoff; no ISR timing, physical MIDI, or flash-write instrumentation claim.\\n");
    return 0;
}
