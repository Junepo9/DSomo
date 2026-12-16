#include "nds/nds.h"

#include <stdlib.h>
#include <string.h>

#include "dma/dma.h"
#include "nds/nds_internal.h"
#include "nds/scheduler.h"

void nds_scheduler_before_instruction(struct nds_t *nds, nds_cpu_t *cpu)
{
    (void)nds;
    (void)cpu;
}

void nds_scheduler_after_instruction(struct nds_t *nds, nds_cpu_t *cpu)
{
    if (nds == NULL || cpu == NULL) {
        return;
    }
    nds_timer_tick(nds, cpu->cpu_id, cpu->last_cycles);
}

void nds_scheduler_raise_irq(struct nds_t *nds, int is_arm9, uint32_t bit)
{
    if (nds == NULL) {
        return;
    }
    nds_irq_raise(&nds->bus.irq[is_arm9 != 0 ? 0 : 1], bit);
}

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
    nds_cart_reset(&nds->cart);
    nds_arm9_reset(&nds->arm9);
    nds_arm7_reset(&nds->arm7);
    nds_audio_init(&nds->audio);
    nds_input_reset(&nds->input);
    nds_rtc_reset(&nds->rtc);
    nds_bios_reset(&nds->bios);
    nds->frame_count = 0u;
    nds->magic = NDS_CONTEXT_MAGIC;
    return NDS_OK;
}

void nds_shutdown(nds_t *nds)
{
    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return;
    }
    nds_cart_unload(&nds->cart);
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
    nds->frame_count = 0u;
}

int nds_load_rom(nds_t *nds, const uint8_t *rom_data, size_t rom_size)
{
    nds_cart_header_t header;
    uint8_t *copy;

    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return NDS_ERR_INVALID_STATE;
    }
    if (rom_data == NULL || rom_size == 0u) {
        return NDS_ERR_INVALID_ARG;
    }
    if (nds_cart_parse_header(rom_data, rom_size, &header) != 0) {
        return NDS_ERR_BAD_ROM;
    }
    copy = (uint8_t *)malloc(rom_size);
    if (copy == NULL) {
        return NDS_ERR_OUT_OF_MEMORY;
    }
    memcpy(copy, rom_data, rom_size);
    free(nds->cart.rom);
    nds->cart.rom = copy;
    nds->cart.rom_size = rom_size;
    nds->cart.header = header;
    nds->cart.loaded = 1u;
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
