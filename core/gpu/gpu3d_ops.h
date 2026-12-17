#ifndef DSOMO_GPU3D_OPS_H
#define DSOMO_GPU3D_OPS_H

#include <stdint.h>

#include "bus/bus.h"
#include "gpu/gpu3d.h"

unsigned gpu3d_op_param_bytes(unsigned op);
void gpu3d_vertex_command(gpu3d_t *g3d, const nds_bus_t *bus, unsigned op,
                          const uint8_t *params, unsigned count);

#endif
