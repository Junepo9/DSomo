#include "cart/cart.h"

#include <string.h>

void nds_cart_reset(nds_cart_t *cart)
{
    if (cart == NULL) {
        return;
    }
    memset(cart, 0, sizeof(*cart));
}
