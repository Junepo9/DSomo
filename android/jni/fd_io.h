#ifndef DSOMO_FD_IO_H
#define DSOMO_FD_IO_H

#include <cstddef>
#include <cstdint>

/*
 * Read exactly `size` bytes from the start of a Storage Access Framework file
 * descriptor into a malloc'ed buffer. No path-based loading is supported in the
 * JNI layer. Caller frees *out on success. Savestate and BIOS JNI loaders must
 * use this same fd+size contract when those phases land.
 */
int dsomo_read_fd(int fd, uint64_t size, size_t max_size,
                  uint8_t **out) noexcept;

#endif
