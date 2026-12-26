#pragma once
#include "shar_mods.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// One bounded view shared by radFile, FMV and video textures. Open takes
// ownership of a consumed Lua buffer even when opening the stream fails.
class ModStream
{
public:
    explicit ModStream(const SharModFile& file)
        : bytes(file.generated), start(file.offset), length(file.size)
    {
        if (!bytes) stream = fopen(file.path, "rb");
    }
    ~ModStream()
    {
        if (stream) fclose(stream);
        free(bytes);
    }
    ModStream(const ModStream&) = delete;
    ModStream& operator=(const ModStream&) = delete;

    int64_t Size() const { return length; }
    int64_t Seek(int64_t offset, int whence)
    {
        const int64_t base = whence == SEEK_CUR ? position : whence == SEEK_END ? length : 0;
        if (offset < -base || offset > length - base) return -1;
        if (!bytes)
        {
            if (!stream) return -1;
#ifdef _WIN32
            if (_fseeki64(stream, start + base + offset, SEEK_SET)) return -1;
#else
            if (fseeko(stream, start + base + offset, SEEK_SET)) return -1;
#endif
        }
        return position = base + offset;
    }
    size_t Read(void* dest, size_t size, size_t count)
    {
        if (!size || (!stream && !bytes)) return 0;
        size_t remaining = size_t(length - position) / size;
        if (count > remaining) count = remaining;
        if (!count) return 0;
        if (bytes) memcpy(dest, bytes + position, size * count);
        else count = fread(dest, size, count, stream);
        position += size * count;
        return count;
    }

private:
    FILE* stream = nullptr;
    char* bytes;
    int64_t start, length, position = 0;
};
