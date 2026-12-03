#pragma once

#include <cstddef>
#ifndef _WIN32
#include <cstring>
#endif

namespace dwhbll::cryptography::detail {
    inline void secure_zero(void* data, std::size_t size) noexcept {
#ifdef _WIN32
        // Keep the stores observable even when the buffer is about to be discarded.
        auto* bytes = static_cast<volatile unsigned char*>(data);
        for (std::size_t i = 0; i < size; ++i)
            bytes[i] = 0;
#else
        explicit_bzero(data, size);
#endif
    }
}
