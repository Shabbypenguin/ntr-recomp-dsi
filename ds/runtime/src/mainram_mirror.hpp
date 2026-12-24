#pragma once
// The CPU fast path (ntr/recomp.h) marks the dirty page of the address the guest used, (addr - 0x02000000) >> 12.
// Where main RAM is smaller than the 16 MiB window it is mirrored in (4 MiB on a DS, and on a DSi running in DS
// mode), a write through a mirror marks a page that does not exist, and an incremental save or restore would miss
// the real one. Fold the mirrors' bits onto the physical pages before using a dirty bitmap.
#include <array>
#include <cstddef>
#include <cstdint>

namespace ntr {

// `dirty`: one bit per 4 KiB page of the 16 MiB window. `ram_mask`: main RAM size - 1. No effect with 16 MiB.
inline void fold_mainram_mirrors(std::array<uint8_t, 512>& dirty, uint32_t ram_mask) {
    const size_t bytes = (size_t(ram_mask) + 1) >> 15;  // 8 pages per byte
    if (!bytes) return;
    for (size_t i = bytes; i < dirty.size(); i++) dirty[i % bytes] |= dirty[i];
}

}  // namespace ntr
