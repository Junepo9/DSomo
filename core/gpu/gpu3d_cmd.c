#include "gpu/gpu3d.h"
#include "gpu/gpu3d_ops.h"

#include <string.h>

/*
 * Parameter bytes follow the opcode byte inside the command word and spill
 * into the following FIFO words, little-endian, exactly like the GXFIFO.
 */
typedef struct byte_stream_t {
    const uint32_t *words;
    unsigned word_count;
    unsigned word;
    unsigned byte;
} byte_stream_t;

static unsigned stream_byte(byte_stream_t *s)
{
    unsigned value;

    if (s->word >= s->word_count) {
        return 0u;
    }
    value = (unsigned)((s->words[s->word] >> (s->byte * 8u)) & 0xFFu);
    if (++s->byte >= (s->word == 0u ? 3u : 4u)) {
        s->byte = 0u;
        ++s->word;
    }
    return value;
}

static uint32_t stream_uint(byte_stream_t *s, unsigned bytes)
{
    uint32_t value = 0u;
    unsigned i;

    for (i = 0u; i < bytes; ++i) {
        value |= (uint32_t)stream_byte(s) << (i * 8u);
    }
    return value;
}

static int32_t stream_sint(byte_stream_t *s, unsigned bytes)
{
    const uint32_t raw = stream_uint(s, bytes);
    const unsigned shift = 32u - bytes * 8u;
    return (int32_t)(raw << shift) >> shift;
}

static unsigned words_for(unsigned bytes)
{
    /* The opcode byte shares the first word with the first three params. */
    return (bytes + 4u) / 4u;
}

unsigned gpu3d_op_param_bytes(unsigned op)
{
    switch (op) {
    case 0x10u: case 0x12u: case 0x13u: case 0x14u: case 0x40u:
        return 1u;
    case 0x11u: case 0x15u: case 0x41u:
        return 0u;
    case 0x16u: case 0x19u: return 64u;
    case 0x17u: case 0x1Au: return 48u;
    case 0x18u: case 0x1Bu: return 36u;
    case 0x20u: case 0x21u: case 0x28u: case 0x30u: case 0x31u:
    case 0x32u: case 0x33u: case 0x34u: case 0x60u: case 0x61u:
    case 0x62u: case 0x70u:
        return 4u;
    case 0x22u: return 6u;
    case 0x23u: return 4u;
    case 0x24u: case 0x25u: case 0x26u: return 4u;
    case 0x27u: return 6u;
    case 0x50u: return 8u;
    default: return 0xFFu;
    }
}

static void load_matrix(gpu3d_t *g3d, byte_stream_t *s, unsigned rows,
                        unsigned cols, int multiply)
{
    gpu3d_matrix_t in;
    unsigned r;
    unsigned c;

    gpu3d_matrix_identity(&in);
    for (r = 0u; r < rows; ++r) {
        for (c = 0u; c < cols; ++c) {
            in.m[r * 4u + c] = stream_sint(s, 4u);
        }
    }
    if (multiply != 0) {
        gpu3d_matrix_multiply(&in, &in, &g3d->matrix);
        g3d->matrix = in;
    } else {
        g3d->matrix = in;
    }
}

static void exec_command(gpu3d_t *g3d, const nds_bus_t *bus,
                         byte_stream_t *s, unsigned op, unsigned bytes)
{
    switch (op) {
    case 0x10u: g3d->matrix_mode = stream_uint(s, 1u) & 3u; break;
    case 0x11u: gpu3d_matrix_push(g3d); break;
    case 0x12u: {
        gpu3d_matrix_pop(g3d, stream_uint(s, 1u));
        break;
    }
    case 0x15u: gpu3d_matrix_identity(&g3d->matrix); break;
    case 0x16u: load_matrix(g3d, s, 4u, 4u, 0); break;
    case 0x17u: case 0x1Au: load_matrix(g3d, s, 4u, 3u, 0); break;
    case 0x18u: case 0x1Bu: load_matrix(g3d, s, 3u, 3u, 0); break;
    case 0x19u: load_matrix(g3d, s, 4u, 4u, 1); break;
    case 0x50u:
        g3d->viewport[0] = stream_sint(s, 4u);
        g3d->viewport[1] = stream_sint(s, 4u);
        break;
    case 0x60u: g3d->polygon_attr = stream_uint(s, 4u); break;
    case 0x61u: g3d->tex_image_param = stream_uint(s, 4u); break;
    case 0x62u: g3d->texture_pal_base = stream_uint(s, 4u); break;
    case 0x70u: g3d->tex_palette = stream_uint(s, 4u); break;
    default: {
        uint8_t params[8];
        unsigned i;

        for (i = 0u; i < bytes && i < sizeof(params); ++i) {
            params[i] = (uint8_t)stream_byte(s);
        }
        gpu3d_vertex_command(g3d, bus, op, params, bytes);
        break;
    }
    }
}

void gpu3d_execute(gpu3d_t *g3d, const nds_bus_t *bus)
{
    unsigned word = 0u;

    if (g3d == NULL) {
        return;
    }
    while (word < g3d->fifo_count) {
        const uint32_t cmd = g3d->fifo[word];
        const unsigned op = cmd & 0xFFu;
        const unsigned bytes = gpu3d_op_param_bytes(op);
        byte_stream_t s;

        if (bytes == 0xFFu) {
            break;
        }
        s.words = &g3d->fifo[word];
        s.word_count = g3d->fifo_count - word;
        s.word = 0u;
        s.byte = 1u;
        exec_command(g3d, bus, &s, op, bytes);
        word += words_for(bytes);
    }
    g3d->fifo_count = 0u;
}
