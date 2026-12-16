#ifndef DSOMO_INPUT_H
#define DSOMO_INPUT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Button bit assignments shared by the JNI bridge and the NDS key register. */
#define NDS_KEY_A      (1u << 0)
#define NDS_KEY_B      (1u << 1)
#define NDS_KEY_SELECT (1u << 2)
#define NDS_KEY_START  (1u << 3)
#define NDS_KEY_RIGHT  (1u << 4)
#define NDS_KEY_LEFT   (1u << 5)
#define NDS_KEY_UP     (1u << 6)
#define NDS_KEY_DOWN   (1u << 7)
#define NDS_KEY_R      (1u << 8)
#define NDS_KEY_L      (1u << 9)
#define NDS_KEY_X      (1u << 10)
#define NDS_KEY_Y      (1u << 11)
#define NDS_KEY_LID    (1u << 12)

#define NDS_TOUCH_WIDTH  256u
#define NDS_TOUCH_HEIGHT 192u

typedef struct nds_input_t {
    uint32_t keys;
    uint16_t touch_x;
    uint16_t touch_y;
    uint8_t touch_down;
} nds_input_t;

void nds_input_reset(nds_input_t *input);
void nds_input_set_state(nds_input_t *input, uint32_t keys, uint16_t touch_x,
                         uint16_t touch_y, uint8_t touch_down);


#ifdef __cplusplus
}
#endif
#endif
