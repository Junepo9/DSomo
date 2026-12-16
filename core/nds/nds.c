#include "nds/nds.h"

#include <stdlib.h>
#include <string.h>

#define NDS_CONTEXT_MAGIC UINT32_C(0x44534F4D) /* "DSOM" */

int nds_init(nds_t *nds)
{
    if (nds == NULL) {
        return NDS_ERR_INVALID_ARG;
    }
    memset(nds, 0, sizeof(*nds));

    if (nds_gpu_init(&nds->gpu) != 0) {
        return NDS_ERR_OUT_OF_MEMORY;
    }
    if (nds_bus_init(&nds->bus) != 0) {
        nds_gpu_destroy(&nds->gpu);
        return NDS_ERR_OUT_OF_MEMORY;
    }

    nds_arm9_reset(&nds->arm9);
    nds_arm7_reset(&nds->arm7);
    nds_audio_init(&nds->audio);
    nds_cart_reset(&nds->cart);
    nds_input_reset(&nds->input);
    nds_rtc_reset(&nds->rtc);
    nds_bios_reset(&nds->bios);
    nds->frame_count = 0;
    nds->magic = NDS_CONTEXT_MAGIC;
    return NDS_OK;
}

void nds_shutdown(nds_t *nds)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return;
    }
    nds_bus_destroy(&nds->bus);
    nds_gpu_destroy(&nds->gpu);
    memset(nds, 0, sizeof(*nds));
}

nds_t *nds_create(void)
{
    nds_t *nds = (nds_t *)calloc(1, sizeof(*nds));
    if (nds == NULL) {
        return NULL;
    }
    if (nds_init(nds) != NDS_OK) {
        free(nds);
        return NULL;
    }
    return nds;
}

void nds_destroy(nds_t *nds)
{
    if (nds == NULL) {
        return;
    }
    nds_shutdown(nds);
    free(nds);
}

void nds_reset(nds_t *nds)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return;
    }
    nds_arm9_reset(&nds->arm9);
    nds_arm7_reset(&nds->arm7);
    nds_bus_reset(&nds->bus);
    nds_gpu_reset(&nds->gpu);
    nds_audio_reset(&nds->audio);
    nds_cart_reset(&nds->cart);
    nds_input_reset(&nds->input);
    nds_rtc_reset(&nds->rtc);
    nds_bios_reset(&nds->bios);
    nds->frame_count = 0;
}

int nds_load_rom(nds_t *nds, const uint8_t *rom_data, size_t rom_size)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return NDS_ERR_INVALID_STATE;
    }
    if (rom_data == NULL || rom_size == 0) {
        return NDS_ERR_INVALID_ARG;
    }
    if (rom_size > (size_t)NDS_MAX_ROM_SIZE) {
        return NDS_ERR_BAD_ROM;
    }
    return NDS_ERR_NOT_IMPLEMENTED;
}

int nds_run_frame(nds_t *nds)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return NDS_ERR_INVALID_ARG;
    }
    /*
     * Phase 0 presents the cleared framebuffer. The dual-CPU scheduler and
     * scanline callbacks are connected here in Phase 1/2.
     */
    nds_gpu_end_frame(&nds->gpu);
    ++nds->frame_count;
    return NDS_OK;
}

const uint32_t *nds_get_framebuffer(const nds_t *nds)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return NULL;
    }
    return nds->gpu.framebuffer;
}

int nds_set_input(nds_t *nds, uint32_t key_mask, uint16_t touch_x,
                  uint16_t touch_y, uint8_t touch_down)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return NDS_ERR_INVALID_STATE;
    }
    if (touch_down != 0u &&
        (touch_x >= NDS_TOUCH_WIDTH || touch_y >= NDS_TOUCH_HEIGHT)) {
        return NDS_ERR_INVALID_ARG;
    }
    nds_input_set_state(&nds->input, key_mask, touch_x, touch_y, touch_down);
    return NDS_OK;
}
