#pragma once
// The DS is the base console. A console that extends it (dsi/) registers what differs here, so that no file under
// ds/ has to know about it.
#include <cstdint>

struct NtrCpu;

namespace ntr {

// ARM9 BIOS calls the DS does not have. Return true if the call was handled. Return false to let the DS handle
// `number`, which may first be rewritten to a DS call. `r` is r0..r3.
using SwiOverride = bool (*)(::NtrCpu* cpu, uint32_t& number, uint32_t* r);
void set_swi_override(SwiOverride override_fn);

// A file melonDS opens that is not on the host's disk (the DSi's NAND).
struct VirtualFile {
    const char* path;
    bool (*active)();
    uint64_t (*size)();
    void (*read)(uint64_t offset, uint8_t* out, uint64_t len);
    void (*write)(uint64_t offset, const uint8_t* in, uint64_t len);
};
// `file` must outlive every open handle.
void set_virtual_file(const VirtualFile* file);

}  // namespace ntr
