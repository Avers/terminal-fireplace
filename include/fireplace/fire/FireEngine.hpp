#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace fireplace {
class HeatField {
public:
    void resize(int width, int height);
    void reset();
    float at(int x, int y) const noexcept;
    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    const std::vector<float>& values() const noexcept { return current_; }
private:
    friend class FireSimulation;
    int width_ = 0;
    int height_ = 0;
    std::vector<float> current_;
    std::vector<float> next_;
};
class FireSimulation {
public:
    // intensity in [0, 1] scales flame height as a fraction of the field height;
    // 1.0 fills the available height.
    void update(
        HeatField& field, double deltaTime, std::uint32_t& randomState,
        float intensity = 1.0f) const;
};
class EmberSystem {
public:
    void resize(int width);
    void reset();
    void update(const HeatField& field, double deltaTime, std::uint32_t& randomState);
    const std::vector<float>& intensities() const noexcept { return intensity_; }
private:
    std::vector<float> intensity_;
};
struct SparkParticle {
    float x = 0.0f;
    float y = 0.0f;
    float velocityX = 0.0f;
    float velocityY = 0.0f;
    float intensity = 0.0f;
    float initialIntensity = 0.0f;
    float age = 0.0f;
    float lifetime = 1.0f;
};
class SparkSystem {
public:
    void resize(int width, int height);
    void reset();
    void setEnabled(bool enabled) noexcept;
    void update(const HeatField& field, double deltaTime, std::uint32_t& randomState);
    bool enabled() const noexcept { return enabled_; }
    const std::vector<SparkParticle>& particles() const noexcept { return particles_; }
private:
    int width_ = 0;
    int height_ = 0;
    bool enabled_ = true;
    float spawnAccumulator_ = 0.0f;
    std::vector<SparkParticle> particles_;
};
class FireEngine {
public:
    void initialize(int width, int height, std::uint32_t seed = 0x9E3779B9u);
    void resize(int width, int height);
    void update(double deltaTime);
    void reset();
    void setSparksEnabled(bool enabled) noexcept;
    void setFlameIntensity(float intensity) noexcept;
    float flameIntensity() const noexcept { return flameIntensity_; }
    int width() const noexcept { return heatField_.width(); }
    int height() const noexcept { return heatField_.height(); }
    const std::vector<float>& field() const noexcept { return heatField_.values(); }
    const HeatField& heatField() const noexcept { return heatField_; }
    const EmberSystem& embers() const noexcept { return emberSystem_; }
    const SparkSystem& sparks() const noexcept { return sparkSystem_; }
private:
    HeatField heatField_;
    FireSimulation fireSimulation_;
    EmberSystem emberSystem_;
    SparkSystem sparkSystem_;
    std::uint32_t seed_ = 0x9E3779B9u;
    std::uint32_t randomState_ = 0x9E3779B9u;
    float flameIntensity_ = 1.0f;
};
} // namespace fireplace
