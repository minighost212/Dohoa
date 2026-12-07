#pragma once

// ============================================================================
//  hud.h - Orthographic 2D information overlay and bitmap text renderer.
// ============================================================================

#include <array>
#include <string>

#include <glm/glm.hpp>

#include "aeon/core/aeon_layout.h"
#include "aeon/render/camera.h"
#include "aeon/render/renderer.h"
#include "aeon/sim/parking_world.h"

class Hud {
public:
    explicit Hud(Renderer& renderer) : renderer_(renderer) {}

    void render(const ParkingWorld& world, bool exteriorVisible, int width, int height,
                const ElevatorSystem& elevator, const Camera& camera);

private:
    static std::array<const char*, AeonLayout::BITMAP_GLYPH_HEIGHT_CELLS> glyphRows(char character);
    void drawRectangle(float x, float y, float width, float height, const glm::vec3& color);
    void drawText(const std::string& value, float x, float y, float pixelSize,
                  const glm::vec3& color);

    Renderer& renderer_;
};
