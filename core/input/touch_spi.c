#include "input/input.h"

#include <stddef.h>
#include <string.h>

uint8_t nds_input_extkeyin(const nds_input_t *input)
{
    uint8_t value = 0x3Cu; /* Bits 2..5 are set/unused on hardware. */

    if (input == NULL) {
        return 0x7Fu;
    }
    if ((input->keys & NDS_KEY_X) == 0u) {
        value |= 0x01u;
    }
    if ((input->keys & NDS_KEY_Y) == 0u) {
        value |= 0x02u;
    }
    if (input->touch_down == 0u) {
        value |= 0x40u; /* Bit 6 /PENIRQ: 0=Pen down, 1=Released. */
    }
    if ((input->keys & NDS_KEY_LID) != 0u) {
        value |= 0x80u; /* Bit 7 hinge: 0=Open, 1=Closed. */
    }
    return value;
}

void nds_touch_spi_reset(nds_touch_spi_t *spi)
{
    if (spi != NULL) {
        memset(spi, 0, sizeof(*spi));
    }
}

static uint16_t scale_adc(unsigned value, unsigned max_value, unsigned lo,
                          unsigned hi)
{
    if (max_value == 0u) {
        return (uint16_t)lo;
    }
    return (uint16_t)(lo + (value * (hi - lo)) / max_value);
}

static uint16_t touch_adc(const nds_input_t *input, unsigned channel)
{
    const unsigned down = input != NULL && input->touch_down != 0u;

    switch (channel) {
    case 1u: /* Y-Position: FFFh when released. */
        if (down == 0u) {
            return 0xFFFu;
        }
        return scale_adc(input->touch_y, NDS_TOUCH_HEIGHT - 1u, 0x0B0u,
                         0xF20u);
    case 3u: /* Z1 pressure. */
        return down != 0u ? 0x600u : 0x000u;
    case 4u: /* Z2 pressure. */
        return down != 0u ? 0x700u : 0x000u;
    case 5u: /* X-Position: 000h when released. */
        if (down == 0u) {
            return 0x000u;
        }
        return scale_adc(input->touch_x, NDS_TOUCH_WIDTH - 1u, 0x100u, 0xED0u);
    case 6u: /* AUX/microphone. */
        return 0x800u;
    default: /* Temperature and battery channels. */
        return 0x000u;
    }
}

uint16_t nds_touch_spi_read_control(const nds_touch_spi_t *spi)
{
    if (spi == NULL) {
        return 0u;
    }
    return (uint16_t)(spi->control & 0xCF03u);
}

uint8_t nds_touch_spi_read_data(const nds_touch_spi_t *spi)
{
    return spi != NULL ? spi->data : 0u;
}

void nds_touch_spi_write_control(nds_touch_spi_t *spi, uint16_t value)
{
    if (spi != NULL) {
        spi->control = (uint16_t)(value & 0xCF03u);
    }
}

void nds_touch_spi_write_data(nds_touch_spi_t *spi, const nds_input_t *input,
                              uint8_t value)
{
    if (spi == NULL) {
        return;
    }
    if ((spi->control & 0x8000u) == 0u || ((spi->control >> 8) & 3u) != 2u) {
        spi->data = 0u;
        return;
    }
    if ((value & 0x80u) != 0u) {
        const unsigned channel = (value >> 4) & 7u;
        unsigned bits = (value & 0x08u) != 0u ? 8u : 12u;
        uint16_t adc = touch_adc(input, channel);

        spi->reply_bits = (uint8_t)bits;
        spi->reply_index = 0u;
        if (bits == 8u) {
            adc >>= 4;
        }
        spi->reply_value = (uint16_t)(adc & (bits == 8u ? 0xFFu : 0xFFFu));
        spi->data = 0x00u;
        return;
    }
    if (spi->reply_index == 0u) {
        spi->data = spi->reply_bits == 8u
                        ? (uint8_t)(spi->reply_value >> 1)
                        : (uint8_t)((spi->reply_value >> 5) & 0x7Fu);
        spi->reply_index = 1u;
    } else if (spi->reply_index == 1u) {
        spi->data = spi->reply_bits == 8u
                        ? (uint8_t)((spi->reply_value & 1u) << 7)
                        : (uint8_t)((spi->reply_value & 0x1Fu) << 3);
        spi->reply_index = 2u;
    } else {
        spi->data = 0x00u;
    }
}
