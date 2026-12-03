#include <dwhbll/cryptography/hash/sha1.h>

#include <cstring>
#include <dwhbll/cryptography/detail/secure_zero.h>
#include <dwhbll/debug/debug.h>

namespace dwhbll::cryptography {
    void SHA1::digest_chunk() {
        for (std::uint8_t i = 0; i < 64; i += 4)
            w[i / 4] = ((static_cast<std::uint32_t>(block[i]) << 24) & 0xFF000000) |
                       ((static_cast<std::uint32_t>(block[i + 1]) << 16) & 0x00FF0000) |
                       ((static_cast<std::uint32_t>(block[i + 2]) << 8) & 0x0000FF00) |
                       (static_cast<std::uint32_t>(block[i + 3]) & 0x000000FF);

        for (std::uint8_t i = 16; i < 80; i++)
            w[i] = std::rotl<std::uint32_t>(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];

        for (std::uint8_t i = 0; i < 80; i++) {
            std::uint32_t f, k;
            if (i <= 19) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            } else if (i <= 39) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (i <= 59) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }

            const std::uint32_t temp = std::rotl<std::uint32_t>(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = std::rotl<std::uint32_t>(b, 30);
            b = a;
            a = temp;
        }

        // wipe the message schedule before returning
        detail::secure_zero(w, sizeof(w));
        detail::secure_zero(block, sizeof(block));

        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;

        detail::secure_zero(&a, sizeof(a));
        detail::secure_zero(&b, sizeof(b));
        detail::secure_zero(&c, sizeof(c));
        detail::secure_zero(&d, sizeof(d));
        detail::secure_zero(&e, sizeof(e));
    }

    SHA1::SHA1() {
        initialize();
    }

    SHA1::~SHA1() {
        // erase all state.
        initialize();
    }

    void SHA1::initialize() {
        message_length = 0;
        block_head = 0;
        detail::secure_zero(w, sizeof(w));
        detail::secure_zero(block, sizeof(block));
        h[0] = 0x67452301;
        h[1] = 0xEFCDAB89;
        h[2] = 0x98BADCFE;
        h[3] = 0x10325476;
        h[4] = 0xC3D2E1F0;
    }

    void SHA1::update(const std::span<const std::uint8_t> &in) {
        auto length = in.size();
        auto data = in.data();

        if (length == 0)
            return;

        if (length + block_head < 64) {
            // not enough to fill full buffer
            std::memcpy(block + block_head, data, length);
            block_head += length;
            message_length += length;
            return;
        }
        auto copied = static_cast<std::uint64_t>(64 - block_head);
        std::memcpy(block + block_head, data, copied);
        length -= copied;
        data += copied;
        message_length += copied;
        block_head = 0;
        digest_chunk(); // process the chunk

        while (length >= 64) {
            std::memcpy(block, data, 64);
            length -= 64;
            data += 64;
            message_length += 64;
            digest_chunk(); // process another chunk
        }

        detail::secure_zero(block, 64); // explicitly zero the entire block
        if (length > 0) {
            std::memcpy(block, data, length);
            block_head = length;
            message_length += length;
        }
    }

    void SHA1::finalize(std::span<std::uint8_t> output) {
        if (output.size() < HASHLEN)
            debug::panic("SHA-1 finalize buffer cannot fit hash!");

        // add the 1 bit, if this was 64 it would have already been consumed by
        // update, therefore less than 64 in length.
        block[block_head++] = 0x80;

        if (block_head >= (64 - 8)) {
            // we need to consume this whole block

            while (block_head < 64)
                block[block_head++] = 0;

            digest_chunk();

            block_head = 0;
        }

        while (block_head < (64 - 8))
            block[block_head++] = 0;

        // this is the part block, we now have to append the 64-bit message bit length in big-endian
        message_length *= 8; // we computed this in bytes originally, we need to extend to bits.

        block[56] = (message_length >> 56) & 0xFF;
        block[57] = (message_length >> 48) & 0xFF;
        block[58] = (message_length >> 40) & 0xFF;
        block[59] = (message_length >> 32) & 0xFF;
        block[60] = (message_length >> 24) & 0xFF;
        block[61] = (message_length >> 16) & 0xFF;
        block[62] = (message_length >> 8) & 0xFF;
        block[63] = (message_length) & 0xFF;

        digest_chunk(); // consume final chunk

        for (int i = 0; i < 5; ++i) {
            output[i * 4 + 0] = static_cast<uint8_t>(h[i] >> 24);
            output[i * 4 + 1] = static_cast<uint8_t>(h[i] >> 16);
            output[i * 4 + 2] = static_cast<uint8_t>(h[i] >> 8);
            output[i * 4 + 3] = static_cast<uint8_t>(h[i]);
        }

        // erase all state
        initialize();
    }

    size_t SHA1::digest_size() const {
        return HASHLEN;
    }

    size_t SHA1::block_size() const {
        return BLOCKLEN;
    }
}
