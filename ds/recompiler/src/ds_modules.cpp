// The modules a console adds beyond the DS's own. The DS adds none; dsi/recompiler/twl_modules.cpp replaces this
// file. Exactly one of the two is linked (NTR_CONSOLE_MODULES in CMakeLists.txt).
#include <stdexcept>

#include "ntr/rom.hpp"
#include "recomp/recomp.hpp"

namespace recomp::console {

void add_arm9_modules(const ntr::Rom& rom, Program&) {
    // Unit code 3 is DSi-only. Code 2 (DSi-enhanced) runs on a DS without its ARM9i part, so it is accepted.
    if (const auto raw = rom.bytes(); raw.size() > 0x12 && raw[0x12] == 0x03)
        throw std::runtime_error("DSi-only ROM: build the recompiler with the dsi layer");
}

void add_arm7_modules(const ntr::Rom&, Program&) {}

}  // namespace recomp::console
