#include "fd_io.h"

#include <cerrno>
#include <cstdlib>
#include <unistd.h>

#include "nds/nds.h"

int dsomo_read_fd(int fd, uint64_t size, size_t max_size,
                  uint8_t **out) noexcept
{
    uint8_t *buffer;
    size_t done = 0u;
    const size_t total = static_cast<size_t>(size);

    if (out == nullptr) {
        return NDS_ERR_INVALID_ARG;
    }
    *out = nullptr;
    if (fd < 0 || size == 0u || size > static_cast<uint64_t>(max_size)) {
        return NDS_ERR_INVALID_ARG;
    }
    if (lseek(fd, 0, SEEK_SET) < 0) {
        return NDS_ERR_IO;
    }
    buffer = static_cast<uint8_t *>(std::malloc(total));
    if (buffer == nullptr) {
        return NDS_ERR_OUT_OF_MEMORY;
    }
    while (done < total) {
        const ssize_t count = read(fd, buffer + done, total - done);
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::free(buffer);
            return NDS_ERR_IO;
        }
        if (count == 0) {
            std::free(buffer);
            return NDS_ERR_IO;
        }
        done += static_cast<size_t>(count);
    }
    *out = buffer;
    return NDS_OK;
}
