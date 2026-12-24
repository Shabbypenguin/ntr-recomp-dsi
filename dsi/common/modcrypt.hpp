#pragma once
// Modcrypt, the encryption on parts of retail DSi ROMs: cartridges and DSiWare alike.
#include <cstdint>
#include <vector>

namespace ntr::dsi {

// Decrypts a retail DSi ROM's modcrypt areas in place (keys from the header, as melonDS does it). False if the ROM is
// not modcrypted or uses the debug key.
bool modcrypt_decrypt(std::vector<uint8_t>& rom);

}  // namespace ntr::dsi
