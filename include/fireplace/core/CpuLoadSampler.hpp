#pragma once

#include <algorithm>
#include <cstdint>
#include <optional>

#if defined(__APPLE__)
#include <mach/mach_host.h>
#include <mach/mach_init.h>
#elif defined(__linux__)
#include <fstream>
#include <string>
#endif

namespace fireplace {

class CpuLoadSampler {
public:
    // Returns overall CPU load in [0, 1] since the previous sample, or nullopt
    // when a reading is unavailable. The first successful sample establishes a
    // baseline and returns nullopt.
    std::optional<double> sample() {
#if defined(__APPLE__)
        host_cpu_load_info_data_t info{};
        mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
        if (host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO,
                reinterpret_cast<host_info_t>(&info), &count) != KERN_SUCCESS) {
            return std::nullopt;
        }
        const std::uint64_t idle = static_cast<std::uint64_t>(info.cpu_ticks[CPU_STATE_IDLE]);
        const std::uint64_t total =
            static_cast<std::uint64_t>(info.cpu_ticks[CPU_STATE_USER]) +
            static_cast<std::uint64_t>(info.cpu_ticks[CPU_STATE_SYSTEM]) + idle +
            static_cast<std::uint64_t>(info.cpu_ticks[CPU_STATE_NICE]);
        return compute(total, idle);
#elif defined(__linux__)
        std::ifstream stat("/proc/stat");
        if (!stat.is_open()) {
            return std::nullopt;
        }
        std::string label;
        std::uint64_t user = 0;
        std::uint64_t nice = 0;
        std::uint64_t system = 0;
        std::uint64_t idle = 0;
        std::uint64_t iowait = 0;
        std::uint64_t irq = 0;
        std::uint64_t softirq = 0;
        std::uint64_t steal = 0;
        stat >> label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;
        if (!stat || label != "cpu") {
            return std::nullopt;
        }
        const std::uint64_t idleAll = idle + iowait;
        const std::uint64_t total =
            user + nice + system + idle + iowait + irq + softirq + steal;
        return compute(total, idleAll);
#else
        return std::nullopt;
#endif
    }

private:
    std::optional<double> compute(std::uint64_t total, std::uint64_t idle) {
        if (!hasPrevious_) {
            previousTotal_ = total;
            previousIdle_ = idle;
            hasPrevious_ = true;
            return std::nullopt;
        }

        if (total < previousTotal_ || idle < previousIdle_) {
            // Counter reset or wrap: restart the baseline.
            previousTotal_ = total;
            previousIdle_ = idle;
            return std::nullopt;
        }

        const std::uint64_t totalDelta = total - previousTotal_;
        const std::uint64_t idleDelta = idle - previousIdle_;
        previousTotal_ = total;
        previousIdle_ = idle;

        if (totalDelta == 0 || idleDelta > totalDelta) {
            return std::nullopt;
        }

        const double busy = static_cast<double>(totalDelta - idleDelta) /
            static_cast<double>(totalDelta);
        return std::clamp(busy, 0.0, 1.0);
    }

    std::uint64_t previousTotal_ = 0;
    std::uint64_t previousIdle_ = 0;
    bool hasPrevious_ = false;
};

} // namespace fireplace
