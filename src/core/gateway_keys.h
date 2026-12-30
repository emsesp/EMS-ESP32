#ifndef EMSESP_GATEWAY_KEYS_H
#define EMSESP_GATEWAY_KEYS_H

#include <array>
#include <cstdint>
#include <initializer_list>

namespace emsesp {

// Public keys that sign gateway certificates, uncompressed P-256 points (X then Y). Never the firmware signing key.
// Print one with: python3 scripts/sign_gateway.py pubkey <key.pem>
// While the list is empty the gateway status is hidden and certificates can't be added.
static constexpr std::initializer_list<std::array<uint8_t, 64>> GATEWAY_PUBLIC_KEYS = {};

} // namespace emsesp

#endif
