#pragma once

#include "fireplace/fire/FireEngine.hpp"

namespace fireplace {

class FrameBuffer;

class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual void render(const FireEngine& fire, FrameBuffer& buffer) const = 0;
};

} // namespace fireplace
