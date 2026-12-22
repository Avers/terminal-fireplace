#include "fireplace/fire/FireEngine.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kMaximumUpdateStep = 0.25f;
constexpr std::uint32_t kFallbackSeed = 0x9E3779B9u;

std::uint32_t nextRandom(std::uint32_t& state) noexcept {
    if (state == 0) {
        state = kFallbackSeed;
    }
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

float randomUnit(std::uint32_t& state) noexcept {
    return static_cast<float>(nextRandom(state) >> 8) / 16777215.0f;
}

float boundedDelta(double deltaTime) noexcept {
    if (!std::isfinite(deltaTime) || deltaTime <= 0.0) {
        return 0.0f;
    }
    return static_cast<float>(std::min(deltaTime, static_cast<double>(kMaximumUpdateStep)));
}
} // namespace

namespace fireplace {

void HeatField::resize(int width, int height) {
    const int newWidth = std::max(1, width);
    const int newHeight = std::max(1, height);
    if (newWidth == width_ && newHeight == height_) {
        return;
    }

    std::vector<float> resized(
        static_cast<std::size_t>(newWidth) * static_cast<std::size_t>(newHeight), 0.0f);
    const int preservedWidth = std::min(width_, newWidth);
    const int preservedHeight = std::min(height_, newHeight);
    const int oldFirstRow = height_ - preservedHeight;
    const int newFirstRow = newHeight - preservedHeight;
    for (int y = 0; y < preservedHeight; ++y) {
        const auto oldRow = static_cast<std::size_t>(oldFirstRow + y) *
            static_cast<std::size_t>(width_);
        const auto newRow = static_cast<std::size_t>(newFirstRow + y) *
            static_cast<std::size_t>(newWidth);
        std::copy_n(current_.begin() + oldRow, preservedWidth, resized.begin() + newRow);
    }

    width_ = newWidth;
    height_ = newHeight;
    current_ = std::move(resized);
    next_.assign(current_.size(), 0.0f);
}

void HeatField::reset() {
    std::fill(current_.begin(), current_.end(), 0.0f);
    std::fill(next_.begin(), next_.end(), 0.0f);
}

float HeatField::at(int x, int y) const noexcept {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        return 0.0f;
    }
    const auto index =
        static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
        static_cast<std::size_t>(x);
    return current_[index];
}

void FireSimulation::update(
    HeatField& field, double deltaTime, std::uint32_t& randomState,
    float intensity) const {
    const float dt = boundedDelta(deltaTime);
    if (dt <= 0.0f || field.current_.empty()) {
        return;
    }

    const int width = field.width_;
    const int height = field.height_;
    const int bottom = height - 1;
    const float clampedIntensity = std::clamp(intensity, 0.0f, 1.0f);
    // Scale cooling with the field height so the flame reaches roughly
    // clampedIntensity * height rows. 28 is calibrated for the 1/60 s step,
    // including turbulence and bursts.
    constexpr float kReferenceRows = 28.0f;
    const float targetRows = std::max(1.0f, clampedIntensity * static_cast<float>(height));
    const float coolingScale = kReferenceRows / targetRows;
    const auto rowOffset = [width](int y) {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
    };

    for (int x = 0; x < width; ++x) {
        const auto index = rowOffset(bottom) + static_cast<std::size_t>(x);
        const float sourceHeat = 0.76f + randomUnit(randomState) * 0.24f;
        field.next_[index] = std::clamp(
            field.current_[index] * 0.28f + sourceHeat * 0.72f, 0.0f, 1.0f);
    }

    for (int y = height - 2; y >= 0; --y) {
        const auto below = rowOffset(y + 1);
        const auto target = rowOffset(y);
        for (int x = 0; x < width; ++x) {
            const int drift = std::min(static_cast<int>(randomUnit(randomState) * 3.0f), 2) - 1;
            const int sourceX = std::clamp(x + drift, 0, width - 1);
            const float centerHeat = field.current_[below + static_cast<std::size_t>(x)];
            const float driftingHeat =
                field.current_[below + static_cast<std::size_t>(sourceX)];
            const float turbulence = (randomUnit(randomState) - 0.5f) * 0.12f;
            const float cooling =
                dt * (1.2f + randomUnit(randomState) * 1.8f) * coolingScale;
            field.next_[target + static_cast<std::size_t>(x)] = std::clamp(
                centerHeat * 0.68f + driftingHeat * 0.32f + turbulence - cooling,
                0.0f, 1.0f);
        }
    }

    if (randomUnit(randomState) < dt * 0.9f) {
        const int x = std::min(
            static_cast<int>(randomUnit(randomState) * static_cast<float>(width)),
            width - 1);
        const int bandHeight = std::max(1, height / 3);
        const int offset = std::min(
            static_cast<int>(randomUnit(randomState) * static_cast<float>(bandHeight)),
            bandHeight - 1);
        const int y = bottom - offset;
        const auto index = rowOffset(y) + static_cast<std::size_t>(x);
        field.next_[index] = std::clamp(
            field.next_[index] + 0.18f + randomUnit(randomState) * 0.22f, 0.0f, 1.0f);
    }

    field.current_.swap(field.next_);
}

void EmberSystem::resize(int width) {
    intensity_.resize(static_cast<std::size_t>(std::max(1, width)), 0.0f);
}

void EmberSystem::reset() {
    std::fill(intensity_.begin(), intensity_.end(), 0.0f);
}

void EmberSystem::update(
    const HeatField& field, double deltaTime, std::uint32_t& randomState) {
    const float dt = boundedDelta(deltaTime);
    if (dt <= 0.0f || intensity_.empty() || field.height() <= 0) {
        return;
    }

    for (int x = 0; x < field.width(); ++x) {
        const auto index = static_cast<std::size_t>(x);
        const float heat = field.at(x, field.height() - 1);
        const float residual = std::max(
            0.0f, intensity_[index] - dt * (0.35f + randomUnit(randomState) * 0.25f));
        const float newGlow = std::clamp((heat - 0.58f) * 1.2f, 0.0f, 0.5f);
        intensity_[index] = std::max(residual, newGlow);
    }
}

void SparkSystem::resize(int width, int height) {
    const int oldHeight = height_;
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    const float verticalShift = static_cast<float>(height_ - oldHeight);
    for (SparkParticle& spark : particles_) {
        spark.y += verticalShift;
    }
    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(), [this](const SparkParticle& spark) {
            return spark.x < 0.0f || spark.x >= static_cast<float>(width_) ||
                spark.y < 0.0f || spark.y >= static_cast<float>(height_);
        }),
        particles_.end());
}

void SparkSystem::reset() {
    particles_.clear();
    spawnAccumulator_ = 0.0f;
}

void SparkSystem::setEnabled(bool enabled) noexcept {
    enabled_ = enabled;
    if (!enabled_) {
        reset();
    }
}

void SparkSystem::update(
    const HeatField& field, double deltaTime, std::uint32_t& randomState) {
    const float dt = boundedDelta(deltaTime);
    if (dt <= 0.0f || !enabled_ || field.width() <= 0 || field.height() <= 0) {
        return;
    }

    for (SparkParticle& spark : particles_) {
        spark.age += dt;
        spark.x += spark.velocityX * dt;
        spark.y += spark.velocityY * dt;
        spark.velocityX += (randomUnit(randomState) - 0.5f) * dt * 1.4f;
        spark.velocityY += 3.5f * dt;
        const float remaining = std::clamp(1.0f - spark.age / spark.lifetime, 0.0f, 1.0f);
        spark.intensity = spark.initialIntensity * remaining;
    }

    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(), [this](const SparkParticle& spark) {
            return spark.age >= spark.lifetime || spark.intensity <= 0.0f ||
                spark.x < 0.0f || spark.x >= static_cast<float>(width_) ||
                spark.y < 0.0f || spark.y >= static_cast<float>(height_);
        }),
        particles_.end());

    const float spawnRate = std::max(2.0f, static_cast<float>(width_) * 0.06f);
    spawnAccumulator_ += dt * spawnRate;
    const std::size_t particleLimit = static_cast<std::size_t>(
        std::clamp(width_ * 2, 32, 512));

    while (spawnAccumulator_ >= 1.0f) {
        spawnAccumulator_ -= 1.0f;
        if (particles_.size() >= particleLimit) {
            continue;
        }

        SparkParticle spark;
        spark.x = randomUnit(randomState) * static_cast<float>(width_ - 1);
        spark.y = static_cast<float>(height_ - 1) - randomUnit(randomState) * 0.5f;
        spark.velocityX = (randomUnit(randomState) - 0.5f) * 3.6f;
        spark.velocityY = -(4.0f + randomUnit(randomState) * 5.0f);
        spark.initialIntensity = 0.55f + randomUnit(randomState) * 0.45f;
        spark.intensity = spark.initialIntensity;
        spark.lifetime = 0.7f + randomUnit(randomState) * 1.0f;
        particles_.push_back(spark);
    }
}

void FireEngine::initialize(int width, int height, std::uint32_t seed) {
    seed_ = seed == 0 ? kFallbackSeed : seed;
    randomState_ = seed_;
    resize(width, height);
    reset();
}

void FireEngine::resize(int width, int height) {
    heatField_.resize(width, height);
    emberSystem_.resize(heatField_.width());
    sparkSystem_.resize(heatField_.width(), heatField_.height());
}

void FireEngine::update(double deltaTime) {
    fireSimulation_.update(heatField_, deltaTime, randomState_, flameIntensity_);
    emberSystem_.update(heatField_, deltaTime, randomState_);
    sparkSystem_.update(heatField_, deltaTime, randomState_);
}

void FireEngine::reset() {
    heatField_.reset();
    emberSystem_.reset();
    sparkSystem_.reset();
    randomState_ = seed_;
}

void FireEngine::setSparksEnabled(bool enabled) noexcept {
    sparkSystem_.setEnabled(enabled);
}

void FireEngine::setFlameIntensity(float intensity) noexcept {
    flameIntensity_ = std::clamp(intensity, 0.0f, 1.0f);
}

} // namespace fireplace
