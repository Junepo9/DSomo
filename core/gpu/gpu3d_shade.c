#include "gpu/gpu3d.h"

/*
 * Fixed-pipeline shading: the polygon vertex colour is combined with the
 * diffuse/ambient and specular/emission material registers. Reflections use
 * the 32-entry toon table (0x04000360) indexed by the normal/light dot
 * product, which is what the hardware highlight/toon ramp does.
 */
void gpu3d_shade_poly(const gpu3d_t *g3d, uint8_t rgb[3], int32_t ndotl)
{
    const int32_t dif = g3d->dif_amb & 0x7FFFu;
    const int32_t amb = (g3d->dif_amb >> 16) & 0x1FFFu;
    const int32_t spe = g3d->spe_emi & 0x7FFFu;
    int32_t lit;
    unsigned i;

    if (ndotl < 0) {
        ndotl = 0;
    }
    if (ndotl > 4096) {
        ndotl = 4096;
    }
    lit = (dif * ndotl) >> 12;
    lit += amb >> 3;
    if (lit > 31) {
        lit = 31;
    }
    if (ndotl >= 3072 && (spe & 0x7FFFu) != 0u) {
        const uint32_t toon = g3d->toon_table[(unsigned)(ndotl >> 7) & 31u];
        lit = (lit + (int32_t)(toon & 31u)) / 2;
    }
    for (i = 0u; i < 3u; ++i) {
        unsigned c = rgb[i];
        c = (c * (unsigned)lit) / 31u;
        if (c > 255u) {
            c = 255u;
        }
        if (c < 8u) {
            c = 8u;
        }
        rgb[i] = (uint8_t)c;
    }
}
