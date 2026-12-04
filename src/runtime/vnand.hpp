// Virtual DSi NAND (eMMC) for DSiWare titles: no NAND dump or console keys needed.
// See vnand.cpp. melonDS opens it as a file (melon_platform.cpp, path kVirtualNandPath).
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

namespace ntr::vnand {

inline constexpr const char* kVirtualNandPath = "ntr-virtual-nand";

// Sets up the NAND for the DSiWare title `rom` (the SRL as the console would hold it) with `save` as its
// public.sav (a blank formatted one is made if it is empty or the wrong size). False if `rom` is not DSiWare.
bool init(const std::vector<uint8_t>& rom, std::vector<uint8_t> save);

// Decrypts a retail DSi ROM's modcrypt areas in place (keys from the header, as melonDS does it). False if the ROM is
// not modcrypted or uses the debug key.
bool modcrypt_decrypt(std::vector<uint8_t>& rom);
bool active();

// The image as a file: the eMMC contents, encrypted as on a console, then the 0x40-byte no$gba footer.
uint64_t size();
void read(uint64_t offset, uint8_t* out, uint64_t len);
void write(uint64_t offset, const uint8_t* in, uint64_t len);

// public.sav: whether the game changed it since the last take_save(), and its current contents.
bool save_dirty();
std::vector<uint8_t> take_save();

}  // namespace ntr::vnand
