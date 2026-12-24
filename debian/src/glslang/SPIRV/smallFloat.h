// SPDX-License-Identifier: BSD-2-Clause
// Copyright (c) 2026 The Blueberry Pie OS Authors

#ifndef PIE_SMALL_FLOAT_H
#define PIE_SMALL_FLOAT_H

#include <cstdint>
#include <cstring>

namespace spv {

enum class SmallFloatSpecials { InfinityAndNaN, NaN, None };

template <int ExponentBits, int MantissaBits, SmallFloatSpecials Specials = SmallFloatSpecials::InfinityAndNaN>
struct SmallFloat {
    static uint32_t fromFloat(float value)
    {
        uint32_t bits;
        static_assert(sizeof(bits) == sizeof(value), "float must have 32 bits");
        std::memcpy(&bits, &value, sizeof(bits));

        const uint32_t sign = (bits >> 31) << (ExponentBits + MantissaBits);
        const uint32_t magnitude = bits & 0x7FFFFFFFu;
        const uint32_t mantissa = magnitude & 0x7FFFFFu;
        const uint32_t allOnes = (1u << (ExponentBits + MantissaBits)) - 1;
        const uint32_t topExponent = allOnes & ~((1u << MantissaBits) - 1);

        if (magnitude > 0x7F800000u) {
            if (Specials == SmallFloatSpecials::NaN)
                return sign | allOnes;
            const uint32_t payload = mantissa >> (23 - MantissaBits);
            return sign | topExponent | (payload ? payload : 1u);
        }

        const int bias = (1 << (ExponentBits - 1)) - 1;
        const int exponent = static_cast<int>(magnitude >> 23) - 127 + bias;

        if (exponent <= 0) {
            const int shift = 23 - MantissaBits + 1 - exponent;
            return sign | (shift > 23 ? 0u : (mantissa | 0x800000u) >> shift);
        }

        const uint32_t overflow = Specials == SmallFloatSpecials::InfinityAndNaN ? topExponent : allOnes;
        if (exponent >= (1 << ExponentBits))
            return sign | overflow;
        const uint32_t result = (static_cast<uint32_t>(exponent) << MantissaBits) | (mantissa >> (23 - MantissaBits));
        return sign | (result < overflow ? result : overflow);
    }
};

} // namespace spv

#endif
