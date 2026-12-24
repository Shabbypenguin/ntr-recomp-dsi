#include "modcrypt.hpp"

#include <array>
#include <cstring>

#include "ntr/aes.hpp"

namespace ntr::dsi {

bool modcrypt_decrypt(std::vector<uint8_t>& rom) {
    if (rom.size() < 0x1000 || !(rom[0x1C] & 0x02)) return false;
    if ((rom[0x1C] & 0x10) || (rom[0x1F] & 0x80)) return false;
    auto rd = [&](size_t o) {
        return uint32_t(rom[o]) | uint32_t(rom[o + 1]) << 8 | uint32_t(rom[o + 2]) << 16 | uint32_t(rom[o + 3]) << 24;
    };
    uint8_t kx[16] = {'N', 'i', 'n', 't', 'e', 'n', 'd', 'o', rom[0xC], rom[0xD], rom[0xE], rom[0xF], rom[0xF], rom[0xE], rom[0xD], rom[0xC]};
    uint8_t ky[16], key[16];
    std::memcpy(ky, &rom[0x350], 16);
    {
        // scramble (see common/src/modcrypt.cpp)
        static const uint8_t c[16] = {0x79, 0x3E, 0x4F, 0x1A, 0x5F, 0x0F, 0x68, 0x2A,
                                      0x58, 0x02, 0x59, 0x29, 0x4E, 0xFB, 0xFE, 0xFF};
        uint8_t t[16];
        uint32_t carry = 0;
        for (int i = 0; i < 16; ++i) {
            const uint32_t r = uint32_t(kx[i] ^ ky[i]) + c[i] + carry;
            t[i] = uint8_t(r); carry = r >> 8;
        }
        uint8_t le[16];
        for (int i = 0; i < 16; ++i) {
            const int src = (i - 5) & 15, src2 = (i - 6) & 15;
            le[i] = uint8_t((t[src] << 2) | (t[src2] >> 6));
        }
        for (int i = 0; i < 16; ++i) key[i] = le[15 - i];
    }
    std::array<uint8_t, 16> keyarr{};
    for (int i = 0; i < 16; ++i) keyarr[i] = key[i];
    ntr::Aes128 aes(keyarr);

    const struct {
        size_t area, iv;
    } areas[] = {{0x220, 0x300}, {0x228, 0x314}};
    for (const auto& a : areas) {
        const uint32_t off = rd(a.area);
        const uint32_t size = (rd(a.area + 4) + 15) & ~15u;
        if (!off || !size || uint64_t(off) + size > rom.size()) continue;
        uint8_t iv[16];
        for (int i = 0; i < 16; ++i) iv[i] = rom[a.iv + 15 - i];
        for (size_t b = 0; b + 16 <= size; b += 16) {
            uint8_t ctr[16];
            std::memcpy(ctr, iv, 16);
            uint64_t add = b / 16;
            for (int i = 15; i >= 0 && add; --i) {
                const uint64_t s = uint64_t(ctr[i]) + (add & 0xFF);
                ctr[i] = uint8_t(s);
                add = (add >> 8) + (s >> 8);
            }
            uint8_t ks[16];
            std::memcpy(ks, ctr, 16);
            aes.encrypt_block(ks, ks);
            for (int i = 0; i < 16; ++i) rom[off + b + i] ^= ks[15 - i];
        }
    }
    return true;
}

}  // namespace ntr::dsi
