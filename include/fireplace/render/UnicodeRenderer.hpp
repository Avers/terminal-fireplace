#pragma once

#include "fireplace/render/IRenderer.hpp"

namespace fireplace {

class UnicodeRenderer final : public IRenderer {
public:
    void render(const FireEngine& fire, FrameBuffer& buffer) const override;
};

} // namespace fireplace
