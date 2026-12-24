// The DSi's overrides of the DS's BIOS calls (no ROM, no melonDS).
#include <cstdio>
#include <cstring>
#include <vector>

#include "dsi_console.hpp"
#include "ntr/console_ext.hpp"
#include "ntr/recomp.h"

static ntr::SwiOverride g_override = nullptr;
// Stands in for the DS runtime (swi.cpp), which needs a host tree.
void ntr::set_swi_override(SwiOverride fn) { g_override = fn; }
// Never reached: every address used here is mapped.
extern "C" uint32_t ntr_read8_slow(NtrCpu*, uint32_t) { return 0; }
extern "C" void ntr_write8_slow(NtrCpu*, uint32_t, uint32_t) {}

static int failures = 0;
#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                \
        }                                                                              \
    } while (0)

int main() {
    std::vector<uint8_t> page(0x1000);
    std::vector<uint8_t*> pages(1u << 20, nullptr);
    pages[0x02000] = page.data();
    NtrCpu c{};
    c.read_pages = pages.data();
    c.write_pages = pages.data();

    ntr::dsi::install_bios_swis();
    CHECK(g_override != nullptr);
    if (!g_override) return 1;

    uint32_t r[4] = {};
    for (uint32_t alias : {0x02u, 0x19u}) {  // renumbered, then left to the DS
        uint32_t number = alias;
        CHECK(!g_override(&c, number, r));
        CHECK(number == 0x12);
    }
    uint32_t number = 0x0B;  // a DS call: untouched
    CHECK(!g_override(&c, number, r));
    CHECK(number == 0x0B);

    std::memcpy(page.data() + 0x100, "abc", 3);
    r[0] = 0x02000200;
    r[1] = 0x02000100;
    r[2] = 3;
    number = 0x27;  // SHA-1, FIPS 180 example
    CHECK(g_override(&c, number, r));
    static const uint8_t want[20] = {0xa9, 0x99, 0x3e, 0x36, 0x47, 0x06, 0x81, 0x6a, 0xba, 0x3e,
                                     0x25, 0x71, 0x78, 0x50, 0xc2, 0x6c, 0x9c, 0xd0, 0xd8, 0x9d};
    CHECK(std::memcmp(page.data() + 0x200, want, 20) == 0);
    return failures ? 1 : 0;
}
