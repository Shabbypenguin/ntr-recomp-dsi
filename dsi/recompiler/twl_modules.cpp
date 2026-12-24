// What a DSi title adds to the DS's module list: the ARM9i and ARM7i binaries. Replaces ds_modules.cpp.
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>

#include "ntr/rom.hpp"
#include "recomp/recomp.hpp"

namespace recomp {

// DSi binaries (ARM9i, ARM7i: header 0x1C0 / 0x1D0 {rom offset, -, ram address, size}, modcrypt already removed): a
// 4-byte header, the blocks' data back to back, then one 16-byte TWL autoload entry {run address, size, static
// initialisers, bss size} per block at the very end. The entry count is the one that makes the sizes add up.
static std::vector<std::pair<uint32_t, std::vector<uint8_t>>> twl_blocks(std::span<const uint8_t> raw, size_t hdr) {
    std::vector<std::pair<uint32_t, std::vector<uint8_t>>> out;
    if (raw.size() < hdr + 16) return out;
    auto rd = [&](size_t o) { return uint32_t(raw[o]) | uint32_t(raw[o + 1]) << 8 | uint32_t(raw[o + 2]) << 16 | uint32_t(raw[o + 3]) << 24; };
    const uint32_t off = rd(hdr), size = rd(hdr + 12);
    if (size < 0x14 || uint64_t(off) + size > raw.size()) return out;
    for (uint32_t n = 1; n <= 4 && 4 + 16 * n <= size; n++) {
        uint64_t total = 4 + 16 * n;
        const uint32_t list = off + size - 16 * n;
        bool ok = true;
        for (uint32_t i = 0; i < n && ok; i++) {
            const uint32_t run = rd(list + 16 * i), sz = rd(list + 16 * i + 4);
            total += sz;
            ok = run >= 0x01000000 && run < 0x04000000 && sz < size;
        }
        if (!ok || total != size) continue;
        uint32_t data = off + 4;
        for (uint32_t i = 0; i < n; i++) {
            const uint32_t run = rd(list + 16 * i), sz = rd(list + 16 * i + 4);
            out.emplace_back(run, std::vector<uint8_t>(raw.begin() + data, raw.begin() + data + sz));
            data += sz;
        }
        return out;
    }
    return out;
}

namespace console {

void add_arm9_modules(const ntr::Rom& rom, Program& p) {
    // DSi-enhanced/exclusive titles (unit code bit 1): the ARM9i binary, at header 0x1C0 {rom offset, -, ram address,
    // size}. It must already be decrypted (modcrypt) in the dump.
    if (const auto raw = rom.bytes(); raw.size() >= 0x1E0 && (raw[0x12] & 0x02)) {
        auto rd = [&](size_t o) { return uint32_t(raw[o]) | uint32_t(raw[o + 1]) << 8 | uint32_t(raw[o + 2]) << 16 | uint32_t(raw[o + 3]) << 24; };
        auto blocks = twl_blocks(raw, 0x1C0);
        if (blocks.size() == 1) {
            Module m;
            m.id = kModArm9i;
            m.name = "arm9i";
            m.base = blocks[0].first;
            m.data = std::move(blocks[0].second);
            p.modules.push_back(std::move(m));
        } else if (const uint32_t off = rd(0x1C0), size = rd(0x1CC); blocks.empty() && size >= 0x14 && uint64_t(off) + size <= raw.size()) {
            Module m;  // without that layout: as loaded
            m.id = kModArm9i;
            m.name = "arm9i";
            m.base = rd(0x1C8);
            m.data.assign(raw.begin() + off, raw.begin() + off + size);
            p.modules.push_back(std::move(m));
        }
    }
}

void add_arm7_modules(const ntr::Rom& rom, Program& p) {
    if (const auto raw = rom.bytes(); raw.size() >= 0x1E0 && (raw[0x12] & 0x02)) {
        auto blocks = twl_blocks(raw, 0x1D0);
        if (blocks.size() > 4) throw std::runtime_error("ARM7i: too many blocks");
        for (size_t i = 0; i < blocks.size(); i++) {
            Module m;
            m.id = kModArm7iBase + int(i);
            m.name = "arm7i" + std::to_string(i);
            m.base = blocks[i].first;
            m.v4 = true;
            m.data = std::move(blocks[i].second);
            p.modules.push_back(std::move(m));
        }
    }
}

}  // namespace console
}  // namespace recomp
