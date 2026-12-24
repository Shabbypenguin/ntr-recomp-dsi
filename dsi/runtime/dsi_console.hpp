#pragma once
// What the DSi changes in the DS runtime's base behaviour.

namespace ntr::dsi {

// The DSi's extra ARM9 BIOS calls (ntr::set_swi_override).
void install_bios_swis();

}  // namespace ntr::dsi
