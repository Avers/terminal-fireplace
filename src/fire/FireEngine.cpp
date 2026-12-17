#include "fireplace/fire/FireEngine.hpp"

#include <algorithm>
#include <cmath>

namespace fireplace {

void FireEngine::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    current_.assign(static_cast<std::size_t>(width_ * height_), 0.0f);
    next_.assign(current_.size(), 0.0f);
}

std::uint32_t FireEngine::nextRandom() noexcept {
    randomState_ ^= randomState_ << 13;
    randomState_ ^= randomState_ >> 17;
    randomState_ ^= randomState_ << 5;
    return randomState_;
}

void FireEngine::update(double deltaTime) {
    if (current_.empty()) {
        return;
    }

    const float cooling = static_cast<float>(std::clamp(deltaTime * 1.8, 0.0, 0.25));

    for (int x = 0; x < width_; ++x) {
        const auto index = static_cast<std::size_t>((height_ - 1) * width_ + x);
        const float noise = static_cast<float>(nextRandom() % 1000) / 1000.0f;
        current_[index] = 0.72f + noise * 0.28f;
    }

    for (int y = 0; y < height_ - 1; ++y) {
        for (int x = 0; x < width_; ++x) {
            const int sourceX = std::clamp(
                x + static_cast<int>(nextRandom() % 3) - 1, 0, width_ - 1);
            const auto source = static_cast<std::size_t>((y + 1) * width_ + sourceX);
            const auto target = static_cast<std::size_t>(y * width_ + x);

            const float variation =
                static_cast<float>(nextRandom() % 1000) / 1000.0f;
            next_[target] = std::max(0.0f, current_[source] - cooling * (0.25f + variation));
        }
    }

    std::copy(next_.begin(), next_.end(), current_.begin());
}

void FireEngine::reset() {
    std::fill(current_.begin(), current_.end(), 0.0f);
    std::fill(next_.begin(), next_.end(), 0.0f);
}

} // namespace fireplace
