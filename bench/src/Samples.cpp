#include <dhft/bench/Samples.h>

#include <dhft/Check.h>
#include <dhft/bench/Clock.h>

#if !defined(__APPLE__)
#include <time.h>
#endif

#include <algorithm>
#include <cmath>

namespace dhft::bench {

namespace {

#if defined(__APPLE__)
double tick_ns() {
    static const double ns = [] {
        mach_timebase_info_data_t tb{};
        mach_timebase_info(&tb);
        return static_cast<double>(tb.numer) / static_cast<double>(tb.denom);
    }();
    return ns;
}
#else
std::int64_t raw_ns() noexcept {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return static_cast<std::int64_t>(ts.tv_sec) * 1'000'000'000 + ts.tv_nsec;
}

// The TSC rate is not published to userspace, so measure it once against the unslewed clock.
double tick_ns() {
    static const double ns = [] {
        constexpr std::int64_t kWindowNs = 50'000'000;
        const std::int64_t c0 = raw_ns();
        const std::uint64_t t0 = now_ticks();
        std::int64_t c1 = c0;
        while (c1 - c0 < kWindowNs) {
            c1 = raw_ns();
        }
        const std::uint64_t t1 = now_ticks();
        return static_cast<double>(c1 - c0) / static_cast<double>(t1 - t0);
    }();
    return ns;
}
#endif

}

double Samples::ticks_to_ns(double ticks) noexcept { return ticks * tick_ns(); }

void Samples::finalise() {
    if (!sorted_) {
        std::sort(ticks_.begin(), ticks_.end());
        sorted_ = true;
    }
}

double Samples::percentile_ns(double p) const {
    DHFT_CHECK_MSG(sorted_ || ticks_.empty(), "call finalise() before reading percentiles");
    if (ticks_.empty()) {
        return 0.0;
    }
    const double clamped = std::clamp(p, 0.0, 1.0);
    auto idx = static_cast<std::size_t>(clamped * static_cast<double>(ticks_.size() - 1));
    idx = std::min(idx, ticks_.size() - 1);
    return ticks_to_ns(static_cast<double>(ticks_[idx]));
}

double Samples::max_ns() const {
    DHFT_CHECK_MSG(sorted_ || ticks_.empty(), "call finalise() before reading percentiles");
    if (ticks_.empty()) {
        return 0.0;
    }
    return ticks_to_ns(static_cast<double>(ticks_.back()));
}

std::size_t Samples::count_over_ns(double ns) const {
    DHFT_CHECK_MSG(sorted_ || ticks_.empty(), "call finalise() before reading percentiles");
    const auto threshold = static_cast<std::uint32_t>(std::ceil(ns / tick_ns()));
    return static_cast<std::size_t>(
        std::distance(std::upper_bound(ticks_.begin(), ticks_.end(), threshold), ticks_.end()));
}

}
