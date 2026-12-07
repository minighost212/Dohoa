#pragma once

// ============================================================================
//  basement_ramp.h - Curved / sloped entry-exit ramp geometry & markings.
// ============================================================================

#include "aeon/render/renderer.h"

class BasementRamp {
public:
    explicit BasementRamp(Renderer& renderer) : renderer_(renderer) {}

    void render(float upperLevelY, float lowerLevelY, bool groundEntrance) const;

private:
    void drawDeck(float upperLevelY, float lowerLevelY) const;
    void drawRetainingWalls(float upperLevelY, float lowerLevelY) const;
    void drawSafetyMarkings(float upperLevelY, float lowerLevelY) const;
    void drawEntrancePortal(float upperLevelY) const;

    Renderer& renderer_;
};
