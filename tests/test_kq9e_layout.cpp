// On-disk layout derived from a base directory (no game data, no ROM).
#include "paths.hpp"
#include "rom_region.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <array>

namespace fs = std::filesystem;

static int failures = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

int main() {
    std::array<uint8_t, 16> header{};
    std::memcpy(header.data() + 0x0c, "KQ9E", 4);
    const auto* usa = kq9e::find_rom_region(header.data(), kq9e::kRomRegions[0].rom_size);
    CHECK(usa && std::strcmp(usa->name, "USA") == 0);
    std::memcpy(header.data() + 0x0c, "KQ9V", 4);
    const auto* europe = kq9e::find_rom_region(header.data(), kq9e::kRomRegions[1].rom_size);
    CHECK(europe && std::strcmp(europe->name, "Europe") == 0);
    CHECK(!kq9e::find_rom_region(header.data(), kq9e::kRomRegions[0].rom_size));
    std::memcpy(header.data() + 0x0c, "NOPE", 4);
    CHECK(!kq9e::find_rom_region(header.data(), kq9e::kRomRegions[0].rom_size));
    const fs::path base = fs::path("some") / "base" / "dir";
    const auto p = kq9e::app_paths(base);

    // Compare path objects (components), not stringified separators.
#if defined(_WIN32)
    const char* expected_module = "kq9e_game.dll";
#elif defined(__APPLE__)
    const char* expected_module = "libkq9e_game.dylib";
#else
    const char* expected_module = "libkq9e_game.so";
#endif
    CHECK(p.module == (base / "game" / expected_module));
    CHECK(p.rom == (base / "game" / "rom.nds"));
    CHECK(p.save == (base / "saves" / "kq9e.sav"));
    CHECK(p.settings == (base / "settings.ini"));

    if (failures) {
        std::fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    std::puts("all tests passed");
    return 0;
}
