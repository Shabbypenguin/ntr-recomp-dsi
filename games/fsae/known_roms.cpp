#include "ntr/rom.hpp"

namespace ntr {

static const KnownRom kKnownRoms[] = {
    {"e0a0086df319f4a921111083fbea18a66527a801", "0eee2777", "KQ9E", "USA",
     "The Legend of Zelda - Four Swords Anniversary Edition (USA) (KQ9E)", true},
    {"f151325756b6804d5c27e20ab8e70fe69239cbbf", "d5b25cc5", "KQ9V", "EU",
     "The Legend of Zelda - Four Swords Anniversary Edition (Europe) (KQ9V)", true},
};

std::span<const KnownRom> known_roms() { return kKnownRoms; }

std::span<const size_t> twl_key_offsets() {
    static constexpr size_t offsets[] = {0xC8F5C};  // the SDK's TWL library in the KQ9E ARM9 binary
    return offsets;
}

}  // namespace ntr
