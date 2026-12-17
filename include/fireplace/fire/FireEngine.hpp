#pragma once

#include <cstdint>
#include <vector>

namespace fireplace {

class FireEngine {
public:
    void resize(int width, int height);
    void update(double deltaTime);
    void reset();

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    const std::vector<float>& field() const noexcept { return current_; }

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<float> current_;
    std::vector<float> next_;
    std::uint32_t randomState_ = 0x9E3779B9u;

    std::uint32_t nextRandom() noexcept;
};

} // namespace fireplace
