#include "dsi_console.hpp"

#include "dsi_swi.hpp"
#include "ntr/console_ext.hpp"
#include "ntr/recomp.h"

namespace ntr::dsi {
namespace {

bool swi_override(NtrCpu* c, uint32_t& number, uint32_t* r) {
    // The DSi's two other numbers for LZ77UnCompReadByCallbackWrite16bit.
    if (number == 0x02 || number == 0x19) {
        number = 0x12;
        return false;
    }
    const Mem mem{c, [](void* x, uint32_t a) { return uint8_t(ntr_rd8(static_cast<NtrCpu*>(x), a)); },
                  [](void* x, uint32_t a, uint8_t v) { ntr_wr8(static_cast<NtrCpu*>(x), a, v); }};
    return crypto_swi(mem, number, r);  // RSA and SHA-1; false for anything else
}

}  // namespace

void install_bios_swis() { set_swi_override(&swi_override); }

}  // namespace ntr::dsi
