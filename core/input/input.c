#include "input/input.h"

#include <string.h>

void nds_input_reset(nds_input_t *input)
{
    if (input == NULL) {
        return;
    }
    memset(input, 0, sizeof(*input));
}

void nds_input_set_state(nds_input_t *input, uint32_t keys, uint16_t touch_x,
                         uint16_t touch_y, uint8_t touch_down)
{
    if (input == NULL) {
        return;
    }
    input->keys = keys;
    input->touch_down = touch_down != 0u ? 1u : 0u;
    if (input->touch_down != 0u) {
        input->touch_x = touch_x;
        input->touch_y = touch_y;
    } else {
        input->touch_x = 0;
        input->touch_y = 0;
    }
}
