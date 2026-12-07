#include "aeon/scene/basement_ramp.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

#include "aeon/core/aeon_layout.h"

namespace {

struct RampSegment {
    float startX;
    float endX;
    float centerX;
    float centerY;
    float pathLength;
    float angle;
};

template <typename Callback>
void forEachRampSegment(float upperLevelY, float lowerLevelY, Callback callback) {
    const float startX = AeonLayout::rampStartXFor(upperLevelY, lowerLevelY);
    const float length = AeonLayout::rampLengthXFor(upperLevelY, lowerLevelY);
    const int segmentCount = std::max(1, static_cast<int>(std::ceil(length / 0.5f)));
    for (int index = 0; index < segmentCount; ++index) {
        const float x0 = startX + length * static_cast<float>(index) /
                                   static_cast<float>(segmentCount);
        const float x1 = startX + length * static_cast<float>(index + 1) /
                                   static_cast<float>(segmentCount);
        const float y0 = AeonLayout::rampYAtX(x0, upperLevelY, lowerLevelY);
        const float y1 = AeonLayout::rampYAtX(x1, upperLevelY, lowerLevelY);
        const float dx = x1 - x0;
        const float dy = y1 - y0;
        callback(RampSegment{
            x0, x1, 0.5f * (x0 + x1), 0.5f * (y0 + y1),
            std::sqrt(dx * dx + dy * dy), std::atan2(dy, dx)});
    }
}

} // namespace

void BasementRamp::render(float upperLevelY, float lowerLevelY, bool groundEntrance) const {
    drawDeck(upperLevelY, lowerLevelY);
    drawRetainingWalls(upperLevelY, lowerLevelY);
    drawSafetyMarkings(upperLevelY, lowerLevelY);
    if (groundEntrance) drawEntrancePortal(upperLevelY);
}

void BasementRamp::drawDeck(float upperLevelY, float lowerLevelY) const {
    const glm::vec3 asphalt(0.19f, 0.21f, 0.23f);
    forEachRampSegment(upperLevelY, lowerLevelY, [&](const RampSegment& segment) {
        renderer_.drawOrientedBox(
            glm::vec3(segment.centerX,
                      segment.centerY - AeonLayout::RAMP_SLAB_THICKNESS_M * AeonLayout::GEOMETRY_HALF_RATIO,
                      AeonLayout::RAMP_CENTERLINE_Z_M),
            glm::vec3(segment.pathLength + 0.025f,
                      AeonLayout::RAMP_SLAB_THICKNESS_M,
                      AeonLayout::RAMP_TOTAL_WIDTH_Z_M),
            segment.angle, asphalt);
    });

    renderer_.drawBox(
        glm::vec3(AeonLayout::rampStartXFor(upperLevelY, lowerLevelY) -
                      AeonLayout::RAMP_APRON_LENGTH_M * AeonLayout::GEOMETRY_HALF_RATIO,
                  upperLevelY - AeonLayout::RAMP_SLAB_THICKNESS_M,
                  AeonLayout::RAMP_CENTERLINE_Z_M),
        glm::vec3(AeonLayout::RAMP_APRON_LENGTH_M, AeonLayout::RAMP_SLAB_THICKNESS_M,
                  AeonLayout::RAMP_TOTAL_WIDTH_Z_M + AeonLayout::RAMP_APRON_EXTRA_WIDTH_M),
        glm::vec3(0.25f, 0.27f, 0.29f));

    forEachRampSegment(upperLevelY, lowerLevelY, [&](const RampSegment& segment) {
        renderer_.drawOrientedBox(
            glm::vec3(segment.centerX,
                      segment.centerY + AeonLayout::RAMP_EDGE_WALL_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO,
                      AeonLayout::RAMP_CENTERLINE_Z_M),
            glm::vec3(segment.pathLength + 0.025f,
                      AeonLayout::RAMP_EDGE_WALL_HEIGHT_M,
                      AeonLayout::RAMP_EDGE_WALL_THICKNESS_M),
            segment.angle, glm::vec3(0.43f, 0.45f, 0.47f));
    });
}

void BasementRamp::drawRetainingWalls(float upperLevelY, float lowerLevelY) const {
    const float wallHeight = AeonLayout::RAMP_RETAINING_WALL_HEIGHT_M;
    const float wallOffsetZ = AeonLayout::RAMP_TOTAL_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO +
                              AeonLayout::RAMP_RETAINING_WALL_THICKNESS_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const glm::vec3 wallColor(0.60f, 0.61f, 0.60f);
    const glm::vec3 capColor(0.72f, 0.72f, 0.69f);

    forEachRampSegment(upperLevelY, lowerLevelY, [&](const RampSegment& segment) {
        for (const float side : {-1.0f, 1.0f}) {
            const float wallZ = AeonLayout::RAMP_CENTERLINE_Z_M + side * wallOffsetZ;
            renderer_.drawOrientedBox(
                glm::vec3(segment.centerX,
                          segment.centerY + wallHeight * AeonLayout::GEOMETRY_HALF_RATIO,
                          wallZ),
                glm::vec3(segment.pathLength + 0.025f, wallHeight,
                          AeonLayout::RAMP_RETAINING_WALL_THICKNESS_M),
                segment.angle, wallColor);
            renderer_.drawOrientedBox(
                glm::vec3(segment.centerX,
                          segment.centerY + wallHeight +
                              AeonLayout::RAMP_RETAINING_CAP_THICKNESS_M * AeonLayout::GEOMETRY_HALF_RATIO,
                          wallZ),
                glm::vec3(segment.pathLength + 0.025f,
                          AeonLayout::RAMP_RETAINING_CAP_THICKNESS_M,
                          AeonLayout::RAMP_RETAINING_WALL_THICKNESS_M +
                              AeonLayout::RAMP_RETAINING_CAP_OVERHANG_M),
                segment.angle, capColor);
        }
    });
}

void BasementRamp::drawSafetyMarkings(float upperLevelY, float lowerLevelY) const {
    const float rampStartX = AeonLayout::rampStartXFor(upperLevelY, lowerLevelY);
    const float rampLength = AeonLayout::rampLengthXFor(upperLevelY, lowerLevelY);
    const glm::vec3 white(0.83f, 0.84f, 0.81f);
    const glm::vec3 yellow(0.95f, 0.69f, 0.08f);
    const glm::vec3 black(0.10f, 0.11f, 0.12f);

    for (int dash = 0; dash < AeonLayout::RAMP_LANE_DASH_COUNT; ++dash) {
        const float x = rampStartX + AeonLayout::RAMP_LANE_DASH_START_OFFSET_M +
                        static_cast<float>(dash) * AeonLayout::RAMP_LANE_DASH_SPACING_M;
        const float angle = std::atan(AeonLayout::rampSlopeAtX(x, upperLevelY, lowerLevelY));
        for (const float laneZ : {AeonLayout::ENTRY_LANE_CENTER_Z_M, AeonLayout::EXIT_LANE_CENTER_Z_M}) {
            const glm::mat4 m =
                glm::translate(glm::mat4(1.0f),
                    glm::vec3(x, AeonLayout::rampYAtX(x, upperLevelY, lowerLevelY) + 0.0002f, laneZ)) *
                glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 0.0f, 1.0f)) *
                glm::scale(glm::mat4(1.0f),
                    glm::vec3(AeonLayout::RAMP_LANE_DASH_LENGTH_M, 1.0f, AeonLayout::RAMP_LANE_MARKING_WIDTH_M));
            renderer_.draw(renderer_.quadMesh(), m, white);
        }
    }

    for (const float laneZ : {AeonLayout::ENTRY_LANE_CENTER_Z_M, AeonLayout::EXIT_LANE_CENTER_Z_M}) {
        const float edgeZ = laneZ +
            (laneZ < 0.0f ? AeonLayout::RAMP_EDGE_MARKING_OFFSET_M
                          : -AeonLayout::RAMP_EDGE_MARKING_OFFSET_M);
        forEachRampSegment(upperLevelY, lowerLevelY, [&](const RampSegment& segment) {
            const glm::mat4 m =
                glm::translate(glm::mat4(1.0f),
                    glm::vec3(segment.centerX, segment.centerY + 0.0002f, edgeZ)) *
                glm::rotate(glm::mat4(1.0f), segment.angle, glm::vec3(0.0f, 0.0f, 1.0f)) *
                glm::scale(glm::mat4(1.0f),
                    glm::vec3(segment.endX - segment.startX + 0.025f, 1.0f,
                              AeonLayout::RAMP_LANE_MARKING_WIDTH_M));
            renderer_.draw(renderer_.quadMesh(), m, yellow);
        });
    }

    const int stripeCount = static_cast<int>(rampLength / AeonLayout::RAMP_SAFETY_STRIPE_SPACING_M);
    const float stripeBaseY = AeonLayout::RAMP_EDGE_WALL_HEIGHT_M;
    for (const float side : {-1.0f, 1.0f}) {
        const float wallFaceZ = AeonLayout::RAMP_CENTERLINE_Z_M +
            side * (AeonLayout::RAMP_TOTAL_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO -
                    AeonLayout::RAMP_STRIPE_FACE_OFFSET_M);
        forEachRampSegment(upperLevelY, lowerLevelY, [&](const RampSegment& segment) {
            const glm::mat4 band =
                glm::translate(glm::mat4(1.0f),
                    glm::vec3(segment.centerX,
                              segment.centerY + stripeBaseY +
                                  AeonLayout::RAMP_SAFETY_STRIPE_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO,
                              wallFaceZ + side * 0.0005f)) *
                glm::rotate(glm::mat4(1.0f), segment.angle, glm::vec3(0.0f, 0.0f, 1.0f)) *
                glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) *
                glm::scale(glm::mat4(1.0f),
                    glm::vec3(segment.pathLength + 0.025f, 1.0f, AeonLayout::RAMP_SAFETY_STRIPE_HEIGHT_M));
            renderer_.draw(renderer_.quadMesh(), band, black);
        });
    }

    for (int stripe = 0; stripe <= stripeCount; ++stripe) {
        const float x = rampStartX + AeonLayout::RAMP_STRIPE_START_OFFSET_M +
                        static_cast<float>(stripe) * AeonLayout::RAMP_SAFETY_STRIPE_SPACING_M;
        if (x > AeonLayout::RAMP_END_X_M - AeonLayout::RAMP_STRIPE_END_MARGIN_M) continue;
        const float y = AeonLayout::rampYAtX(x, upperLevelY, lowerLevelY) +
                        stripeBaseY +
                        AeonLayout::RAMP_SAFETY_STRIPE_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO;
        const float rampAngle = std::atan(AeonLayout::rampSlopeAtX(x, upperLevelY, lowerLevelY));
        for (const float side : {-1.0f, 1.0f}) {
            const float wallFaceZ = AeonLayout::RAMP_CENTERLINE_Z_M +
                side * (AeonLayout::RAMP_TOTAL_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO -
                        AeonLayout::RAMP_STRIPE_FACE_OFFSET_M);
            const glm::mat4 stripeModel =
                glm::translate(glm::mat4(1.0f), glm::vec3(x, y, wallFaceZ + side * 0.0006f)) *
                glm::rotate(glm::mat4(1.0f), rampAngle + side * AeonLayout::RAMP_SAFETY_STRIPE_ANGLE_RAD,
                            glm::vec3(0.0f, 0.0f, 1.0f)) *
                glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(AeonLayout::RAMP_SAFETY_STRIPE_WIDTH_M,
                    1.0f, AeonLayout::RAMP_SAFETY_STRIPE_HEIGHT_M));
            renderer_.draw(renderer_.quadMesh(), stripeModel, yellow);
        }
    }
}

void BasementRamp::drawEntrancePortal(float upperLevelY) const {
    const float portalX = AeonLayout::RAMP_START_X_M + AeonLayout::ENTRANCE_PORTAL_START_OFFSET_M;
    const float clearWidth = AeonLayout::ENTRANCE_PORTAL_CLEAR_WIDTH_M;
    const float pierWidth = AeonLayout::ENTRANCE_PORTAL_PIER_WIDTH_M;
    const float clearHeight = AeonLayout::ENTRANCE_PORTAL_CLEAR_HEIGHT_M;
    const float pierZ = clearWidth * AeonLayout::RAMP_PORTAL_SIDE_PIER_CENTER_RATIO +
                        pierWidth * AeonLayout::GEOMETRY_HALF_RATIO;
    const glm::vec3 concrete(0.69f, 0.70f, 0.69f);

    for (const float side : {-1.0f, 1.0f}) {
        renderer_.drawBox(
            glm::vec3(portalX, upperLevelY, AeonLayout::RAMP_CENTERLINE_Z_M + side * pierZ),
            glm::vec3(AeonLayout::ENTRANCE_PORTAL_DEPTH_M, clearHeight, pierWidth), concrete);
    }
    renderer_.drawBox(
        glm::vec3(portalX, upperLevelY + clearHeight, AeonLayout::RAMP_CENTERLINE_Z_M),
        glm::vec3(AeonLayout::ENTRANCE_PORTAL_DEPTH_M,
                  AeonLayout::ENTRANCE_PORTAL_HEADER_HEIGHT_M,
                  clearWidth + 2.0f * pierWidth),
        glm::vec3(0.53f, 0.55f, 0.57f));
    renderer_.drawBox(
        glm::vec3(portalX - AeonLayout::ENTRANCE_PORTAL_DEPTH_M * AeonLayout::GEOMETRY_HALF_RATIO -
                      AeonLayout::ENTRANCE_FASCIA_FACE_GAP_M,
                  upperLevelY + clearHeight + AeonLayout::RAMP_FASCIA_VERTICAL_OFFSET_M,
                  AeonLayout::RAMP_CENTERLINE_Z_M),
        glm::vec3(AeonLayout::ENTRANCE_FASCIA_THICKNESS_M,
                  AeonLayout::ENTRANCE_FASCIA_HEIGHT_M,
                  AeonLayout::ENTRANCE_FASCIA_WIDTH_M),
        glm::vec3(0.73f, 0.08f, 0.43f));
}
