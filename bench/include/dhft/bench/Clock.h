#pragma once

#include <cstdint>

#if defined(__APPLE__)
#include <mach/mach_time.h>
#elif defined(__x86_64__)
#include <x86intrin.h>
#else
#error "dhft_bench has no tick source for this platform"
#endif

namespace dhft::bench {

// x86: lfence on both sides so out-of-order work cannot leak across the read.
[[nodiscard]] inline std::uint64_t now_ticks() noexcept {
#if defined(__APPLE__)
    return mach_absolute_time();
#else
    _mm_lfence();
    const std::uint64_t t = __rdtsc();
    _mm_lfence();
    return t;
#endif
}

}
