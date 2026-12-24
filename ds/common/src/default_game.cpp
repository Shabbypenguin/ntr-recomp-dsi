// The answers for a build with no game: nothing known. A game's own file replaces this one.
#include "ntr/rom.hpp"

namespace ntr {

std::span<const KnownRom> known_roms() { return {}; }
std::span<const size_t> twl_key_offsets() { return {}; }

}  // namespace ntr
