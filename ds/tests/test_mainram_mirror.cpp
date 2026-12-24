// A write through a main RAM mirror must dirty the physical page (no ROM, no melonDS).
#include <array>
#include <cstdio>
#include <vector>

#include "mainram_mirror.hpp"
#include "ntr/recomp.h"

// The fast path is all that is exercised; every write below hits a mapped page.
extern "C" void ntr_write8_slow(NtrCpu*, uint32_t, uint32_t) {}
extern "C" void ntr_write16_slow(NtrCpu*, uint32_t, uint32_t) {}
extern "C" void ntr_write32_slow(NtrCpu*, uint32_t, uint32_t) {}

static int failures = 0;
#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                \
        }                                                                              \
    } while (0)

static bool page_set(const std::array<uint8_t, 512>& d, unsigned page) { return (d[page >> 3] >> (page & 7)) & 1; }

int main() {
    std::vector<uint8_t> ram(4u << 20);  // a DS: 4 MiB, mirrored four times
    std::vector<uint8_t*> pages(1u << 20, nullptr);
    for (uint32_t a = 0x02000000; a < 0x03000000; a += 0x1000) pages[a >> 12] = ram.data() + (a & 0x3FFFFF);
    std::array<uint8_t, 512> dirty{};
    NtrCpu c{};
    c.read_pages = pages.data();
    c.write_pages = pages.data();
    c.mainram_dirty = dirty.data();

    ntr_wr32(&c, 0x02403010, 0x11223344);  // mirror 1, physical page 3
    ntr_wr16(&c, 0x02805000, 0x5566);      // mirror 2, physical page 5
    ntr_wr8(&c, 0x02FFF000, 0x77);         // mirror 3, physical page 1023
    CHECK(ram[0x3010] == 0x44);
    CHECK(!page_set(dirty, 3));  // the hazard: the raw bitmap misses the page that changed

    ntr::fold_mainram_mirrors(dirty, 0x3FFFFF);
    CHECK(page_set(dirty, 3));
    CHECK(page_set(dirty, 5));
    CHECK(page_set(dirty, 1023));
    CHECK(!page_set(dirty, 4));

    std::array<uint8_t, 512> dsi{};
    dsi[300] = 1;
    const auto before = dsi;
    ntr::fold_mainram_mirrors(dsi, 0xFFFFFF);  // 16 MiB: nothing is mirrored
    CHECK(dsi == before);
    return failures ? 1 : 0;
}
