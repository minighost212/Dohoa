#include "aeon/scene/scene_renderer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "aeon/core/aeon_layout.h"

// ============================================================================
//  AeonMallExterior
// ============================================================================

void AeonMallExterior::render() const {
    drawGround();
    drawStreet();
    models_.renderBuilding(renderer_);
    drawNeighborhood();
}

void AeonMallExterior::drawGround() const {
    const float minX = AeonLayout::RAMP_START_X_M -
        AeonLayout::RAMP_APRON_LENGTH_M * AeonLayout::GEOMETRY_HALF_RATIO -
        AeonLayout::EXTERIOR_GROUND_MARGIN_M;
    const float maxX = AeonLayout::MALL_STREET_LENGTH_X_M *
        AeonLayout::GEOMETRY_HALF_RATIO + AeonLayout::EXTERIOR_GROUND_MARGIN_M;
    const float minZ = AeonLayout::MALL_STREET_CENTER_Z_M -
        AeonLayout::MALL_STREET_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO -
        AeonLayout::EXTERIOR_GROUND_MARGIN_M;
    const float maxZ = AeonLayout::MALL_PODIUM_WIDTH_Z_M *
        AeonLayout::GEOMETRY_HALF_RATIO + AeonLayout::EXTERIOR_GROUND_MARGIN_M;
    const float apronStartX = AeonLayout::RAMP_START_X_M -
        AeonLayout::RAMP_APRON_LENGTH_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const float rampSideClearanceZ =
        AeonLayout::RAMP_TOTAL_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO +
        AeonLayout::RAMP_RETAINING_WALL_THICKNESS_M +
        AeonLayout::RAMP_RETAINING_CAP_OVERHANG_M * AeonLayout::GEOMETRY_HALF_RATIO +
        AeonLayout::EXTERIOR_RAMP_CLEARANCE_M;
    const float groundBottomY = AeonLayout::GROUND_LEVEL_Y_M -
        AeonLayout::EXTERIOR_GROUND_THICKNESS_M -
        AeonLayout::EXTERIOR_GROUND_SINK_M;
    const glm::vec3 groundColor(0.25f, 0.33f, 0.26f);

    const auto drawGroundPatch = [&](float x0, float x1, float z0, float z1) {
        if (x1 <= x0 || z1 <= z0) return;
        renderer_.drawBox(
            glm::vec3((x0 + x1) * AeonLayout::GEOMETRY_HALF_RATIO, groundBottomY,
                      (z0 + z1) * AeonLayout::GEOMETRY_HALF_RATIO),
            glm::vec3(x1 - x0, AeonLayout::EXTERIOR_GROUND_THICKNESS_M, z1 - z0),
            groundColor);
    };

    drawGroundPatch(minX, apronStartX, minZ, maxZ);
    drawGroundPatch(apronStartX, AeonLayout::RAMP_END_X_M,
                    minZ, AeonLayout::RAMP_CENTERLINE_Z_M - rampSideClearanceZ);
    drawGroundPatch(apronStartX, AeonLayout::RAMP_END_X_M,
                    AeonLayout::RAMP_CENTERLINE_Z_M + rampSideClearanceZ, maxZ);
    drawGroundPatch(AeonLayout::RAMP_END_X_M, maxX, minZ, maxZ);
}

void AeonMallExterior::drawStreet() const {
    const float frontZ = AeonLayout::MALL_OBJ_FRONT_Z_M;
    const glm::vec3 asphalt(0.15f, 0.17f, 0.18f);
    const glm::vec3 sidewalk(0.62f, 0.62f, 0.59f);

    renderer_.drawBox(
        glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, -AeonLayout::STREET_ASPHALT_THICKNESS_M,
                  AeonLayout::MALL_STREET_CENTER_Z_M),
        glm::vec3(AeonLayout::MALL_STREET_LENGTH_X_M, AeonLayout::STREET_ASPHALT_THICKNESS_M,
                  AeonLayout::MALL_STREET_WIDTH_Z_M),
        asphalt);
    renderer_.drawBox(
        glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, AeonLayout::GROUND_LEVEL_Y_M,
                  frontZ - AeonLayout::MALL_SIDEWALK_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO),
        glm::vec3(AeonLayout::MALL_PODIUM_LENGTH_X_M + AeonLayout::SIDEWALK_EXTRA_LENGTH_X_M,
                  AeonLayout::SIDEWALK_HEIGHT_M,
                  AeonLayout::MALL_SIDEWALK_WIDTH_Z_M),
        sidewalk);

    for (int dash = 0; dash < AeonLayout::MALL_STREET_DASH_COUNT; ++dash) {
        const float x = -AeonLayout::MALL_STREET_LENGTH_X_M * AeonLayout::GEOMETRY_HALF_RATIO +
                        AeonLayout::STREET_DASH_START_OFFSET_M +
                        static_cast<float>(dash) * AeonLayout::MALL_STREET_DASH_SPACING_M;
        renderer_.drawBox(
            glm::vec3(x, AeonLayout::GROUND_LEVEL_Y_M, AeonLayout::MALL_STREET_CENTER_Z_M),
            glm::vec3(AeonLayout::MALL_STREET_DASH_LENGTH_M, AeonLayout::STREET_MARKING_THICKNESS_M,
                      AeonLayout::MALL_STREET_MARKING_WIDTH_M),
            glm::vec3(0.86f, 0.85f, 0.77f));
    }

    for (int tree = 0; tree < AeonLayout::MALL_STREET_TREE_COUNT; ++tree) {
        const float x =
            (static_cast<float>(tree) -
             static_cast<float>(AeonLayout::MALL_STREET_TREE_COUNT - 1) * AeonLayout::GEOMETRY_HALF_RATIO) *
            AeonLayout::MALL_STREET_TREE_SPACING_M;
        renderer_.drawBox(
            glm::vec3(x, 0.0f, AeonLayout::MALL_STREET_TREE_LINE_Z_M),
            glm::vec3(4.7f, 0.10f, 2.3f), glm::vec3(0.20f, 0.32f, 0.19f));
        renderer_.drawBox(
            glm::vec3(x, 0.10f, AeonLayout::MALL_STREET_TREE_LINE_Z_M),
            glm::vec3(AeonLayout::MALL_STREET_TREE_TRUNK_WIDTH_M,
                      AeonLayout::MALL_STREET_TREE_TRUNK_HEIGHT_M,
                      AeonLayout::MALL_STREET_TREE_TRUNK_WIDTH_M),
            glm::vec3(0.31f, 0.20f, 0.12f));
        renderer_.drawBox(
            glm::vec3(x, AeonLayout::TREE_LOWER_CANOPY_CENTER_Y_M + 0.10f,
                      AeonLayout::MALL_STREET_TREE_LINE_Z_M),
            glm::vec3(AeonLayout::MALL_STREET_TREE_CANOPY_WIDTH_M,
                      AeonLayout::MALL_STREET_TREE_CANOPY_HEIGHT_M,
                      AeonLayout::MALL_STREET_TREE_CANOPY_DEPTH_M),
            glm::vec3(0.15f, 0.34f, 0.19f));
        renderer_.drawBox(
            glm::vec3(x, AeonLayout::TREE_UPPER_CANOPY_CENTER_Y_M + 0.10f,
                      AeonLayout::MALL_STREET_TREE_LINE_Z_M),
            glm::vec3(AeonLayout::MALL_STREET_TREE_CANOPY_WIDTH_M * AeonLayout::TREE_UPPER_CANOPY_WIDTH_RATIO,
                      AeonLayout::MALL_STREET_TREE_CANOPY_HEIGHT_M * AeonLayout::TREE_UPPER_CANOPY_HEIGHT_RATIO,
                      AeonLayout::MALL_STREET_TREE_CANOPY_DEPTH_M * AeonLayout::TREE_UPPER_CANOPY_WIDTH_RATIO),
            glm::vec3(0.20f, 0.41f, 0.22f));
    }
}

void AeonMallExterior::drawNeighborhood() const {
    constexpr float roadThickness = AeonLayout::STREET_ASPHALT_THICKNESS_M;
    constexpr float sideRoadX = 31.5f;
    constexpr float sideRoadWidth = 8.0f;
    constexpr float sideRoadMinZ = -52.0f;
    constexpr float sideRoadMaxZ = 37.0f;
    constexpr glm::vec3 asphalt(0.13f, 0.15f, 0.16f);
    constexpr glm::vec3 curb(0.55f, 0.57f, 0.54f);
    constexpr glm::vec3 sidewalk(0.62f, 0.63f, 0.59f);
    constexpr glm::vec3 grass(0.20f, 0.34f, 0.22f);
    constexpr glm::vec3 laneMark(0.88f, 0.85f, 0.72f);

    renderer_.drawBox(
        glm::vec3(sideRoadX, -roadThickness, (sideRoadMinZ + sideRoadMaxZ) * 0.5f),
        glm::vec3(sideRoadWidth, roadThickness, sideRoadMaxZ - sideRoadMinZ),
        asphalt);
    renderer_.drawBox(
        glm::vec3(sideRoadX - sideRoadWidth * 0.5f - 0.75f, 0.0f, (sideRoadMinZ + sideRoadMaxZ) * 0.5f),
        glm::vec3(1.5f, AeonLayout::SIDEWALK_HEIGHT_M, sideRoadMaxZ - sideRoadMinZ),
        sidewalk);
    renderer_.drawBox(
        glm::vec3(sideRoadX + sideRoadWidth * 0.5f + 0.75f, 0.0f, (sideRoadMinZ + sideRoadMaxZ) * 0.5f),
        glm::vec3(1.5f, AeonLayout::SIDEWALK_HEIGHT_M, sideRoadMaxZ - sideRoadMinZ),
        sidewalk);

    renderer_.drawBox(
        glm::vec3(0.0f, 0.0f, -42.0f),
        glm::vec3(78.0f, AeonLayout::SIDEWALK_HEIGHT_M, 1.8f), sidewalk);
    renderer_.drawBox(glm::vec3(0.0f, 0.0f, -43.05f),
        glm::vec3(78.0f, 0.22f, 0.22f), curb);
    renderer_.drawBox(
        glm::vec3(sideRoadX, 0.0f, -23.2f),
        glm::vec3(7.2f, 0.035f, 0.22f), laneMark);

    for (int dash = 0; dash < 9; ++dash) {
        const float z = sideRoadMinZ + 5.0f + static_cast<float>(dash) * 9.0f;
        if (z > AeonLayout::MALL_STREET_CENTER_Z_M - AeonLayout::MALL_STREET_WIDTH_Z_M * 0.5f - 1.0f &&
            z < AeonLayout::MALL_STREET_CENTER_Z_M + AeonLayout::MALL_STREET_WIDTH_Z_M * 0.5f + 1.0f) {
            continue;
        }
        renderer_.drawBox(glm::vec3(sideRoadX, 0.0f, z),
            glm::vec3(0.12f, 0.025f, 3.2f), laneMark);
    }
    for (int stripe = 0; stripe < 9; ++stripe) {
        const float z = -27.0f + static_cast<float>(stripe) * 0.78f;
        renderer_.drawBox(glm::vec3(sideRoadX, 0.0f, z),
            glm::vec3(6.8f, 0.03f, 0.38f), laneMark);
    }

    for (const float x : {-22.0f, 22.0f}) {
        renderer_.drawBox(glm::vec3(x, 0.0f, 29.0f), glm::vec3(16.0f, 0.12f, 3.2f), grass);
    }
    for (const float z : {-11.0f, 11.0f}) {
        renderer_.drawBox(glm::vec3(-34.0f, 0.0f, z), glm::vec3(4.8f, 0.12f, 4.8f), grass);
    }
    for (const float z : {-19.0f, -5.0f, 9.0f, 23.0f}) {
        renderer_.drawBox(glm::vec3(38.6f, 0.0f, z), glm::vec3(3.2f, 0.12f, 9.0f), grass);
    }

    const std::array<glm::vec3, 3> foliageColors = {
        glm::vec3(0.13f, 0.34f, 0.18f),
        glm::vec3(0.18f, 0.39f, 0.20f),
        glm::vec3(0.22f, 0.40f, 0.18f)
    };
    for (int tree = 0; tree < 7; ++tree) {
        const float x = -24.0f + static_cast<float>(tree) * 8.0f;
        const glm::vec3 foliage = foliageColors[static_cast<std::size_t>(tree) % foliageColors.size()];
        drawTree(x, 29.0f, 0.82f, foliage, 0.12f);
        drawTree(x, -45.0f, 0.72f, foliage, 0.0f);
    }
    for (int tree = 0; tree < 4; ++tree) {
        const float z = -20.0f + static_cast<float>(tree) * 14.0f;
        const glm::vec3 foliage = foliageColors[static_cast<std::size_t>(tree) % foliageColors.size()];
        drawTree(38.6f, z, 0.78f, foliage, 0.12f);
    }
    drawTree(-34.0f, -11.0f, 0.78f, foliageColors[1], 0.12f);
    drawTree(-34.0f, 11.0f, 0.78f, foliageColors[2], 0.12f);

    drawContextBuilding(-22.0f, 34.5f, 10.0f, 7.0f, 8.0f, 2, glm::vec3(0.67f, 0.59f, 0.48f));
    drawContextBuilding(22.0f, 34.5f, 10.0f, 7.0f, 9.5f, 3, glm::vec3(0.69f, 0.66f, 0.57f));
    drawContextBuilding(-21.0f, -50.0f, 12.0f, 7.0f, 9.0f, 3, glm::vec3(0.65f, 0.57f, 0.49f));
    drawContextBuilding(-3.0f, -50.0f, 12.0f, 7.0f, 11.0f, 3, glm::vec3(0.68f, 0.64f, 0.55f));
    drawContextBuilding(16.0f, -50.0f, 12.0f, 7.0f, 8.0f, 2, glm::vec3(0.61f, 0.64f, 0.58f));
    drawContextBuilding(44.5f, -11.0f, 7.0f, 12.0f, 10.0f, 3, glm::vec3(0.69f, 0.62f, 0.52f));
    drawContextBuilding(44.5f, 13.0f, 7.0f, 12.0f, 8.0f, 2, glm::vec3(0.63f, 0.66f, 0.60f));

    for (const float x : {-25.0f, -10.0f, 5.0f, 20.0f}) {
        renderer_.drawBox(glm::vec3(x, 0.0f, -42.8f), glm::vec3(0.18f, 6.0f, 0.18f), glm::vec3(0.22f, 0.24f, 0.24f));
        renderer_.drawBox(glm::vec3(x + 0.55f, 5.75f, -42.8f), glm::vec3(1.25f, 0.14f, 0.18f), glm::vec3(0.22f, 0.24f, 0.24f));
        renderer_.drawBox(glm::vec3(x + 1.05f, 5.60f, -42.8f), glm::vec3(0.65f, 0.18f, 0.48f), glm::vec3(0.95f, 0.78f, 0.48f));
    }
    for (const float z : {-36.0f, -12.0f, 12.0f, 32.0f}) {
        renderer_.drawBox(glm::vec3(36.1f, 0.0f, z), glm::vec3(0.18f, 6.0f, 0.18f), glm::vec3(0.22f, 0.24f, 0.24f));
        renderer_.drawBox(glm::vec3(36.1f, 5.75f, z + 0.55f), glm::vec3(0.18f, 0.14f, 1.25f), glm::vec3(0.22f, 0.24f, 0.24f));
        renderer_.drawBox(glm::vec3(36.1f, 5.60f, z + 1.05f), glm::vec3(0.48f, 0.18f, 0.65f), glm::vec3(0.95f, 0.78f, 0.48f));
    }
}

void AeonMallExterior::drawTree(float x, float z, float scale,
                                const glm::vec3& foliage, float baseY) const {
    const glm::vec3 trunk(0.30f, 0.19f, 0.11f);
    renderer_.drawBox(glm::vec3(x, baseY, z),
        glm::vec3(0.34f * scale, 2.25f * scale, 0.34f * scale), trunk);
    renderer_.drawBox(glm::vec3(x, baseY + 1.45f * scale, z),
        glm::vec3(2.65f * scale, 1.75f * scale, 2.35f * scale), foliage);
    renderer_.drawBox(glm::vec3(x + 0.12f * scale, baseY + 2.45f * scale, z - 0.06f * scale),
        glm::vec3(2.15f * scale, 1.55f * scale, 1.95f * scale), foliage * 1.12f);
    renderer_.drawBox(glm::vec3(x - 0.08f * scale, baseY + 3.35f * scale, z + 0.06f * scale),
        glm::vec3(1.52f * scale, 1.35f * scale, 1.42f * scale), foliage * 0.92f);
}

void AeonMallExterior::drawContextBuilding(float x, float z, float width, float depth,
                                           float height, int floors,
                                           const glm::vec3& facade) const {
    const float floorHeight = height / static_cast<float>(floors);
    const float frontZ = z - depth * 0.5f - 0.08f;
    const int frontBays = std::max(2, static_cast<int>(width / 2.4f));
    const int sideBays = std::max(2, static_cast<int>(depth / 2.5f));
    const float frontBayWidth = width / static_cast<float>(frontBays);
    const float sideBayWidth = depth / static_cast<float>(sideBays);
    const glm::vec3 glass(0.17f, 0.31f, 0.39f);
    const glm::vec3 trim(0.82f, 0.78f, 0.68f);
    const glm::vec3 roof(0.34f, 0.36f, 0.34f);

    renderer_.drawBox(glm::vec3(x, 0.0f, z), glm::vec3(width, height, depth), facade);
    renderer_.drawBox(glm::vec3(x, height - 0.32f, z), glm::vec3(width + 0.35f, 0.32f, depth + 0.35f), roof);
    renderer_.drawBox(glm::vec3(x, 0.0f, frontZ - 1.0f), glm::vec3(width + 1.2f, 0.12f, 1.7f), glm::vec3(0.58f, 0.59f, 0.55f));

    for (int floor = 0; floor < floors; ++floor) {
        const float floorBase = static_cast<float>(floor) * floorHeight;
        const float windowBottom = floorBase + (floor == 0 ? 0.35f : 0.85f);
        const float windowHeight = std::min(floor == 0 ? 2.0f : 1.25f,
                                            floorHeight - (windowBottom - floorBase) - 0.30f);
        if (windowHeight <= 0.0f) continue;

        renderer_.drawBox(glm::vec3(x, floorBase, frontZ), glm::vec3(width + 0.08f, 0.12f, 0.15f), trim);
        for (int bay = 0; bay < frontBays; ++bay) {
            const float windowX = x - width * 0.5f + (static_cast<float>(bay) + 0.5f) * frontBayWidth;
            renderer_.drawBox(glm::vec3(windowX, windowBottom, frontZ - 0.04f),
                glm::vec3(frontBayWidth * 0.62f, windowHeight, 0.12f), glass);
        }
        for (int bay = 0; bay < sideBays; ++bay) {
            const float windowZ = z - depth * 0.5f + (static_cast<float>(bay) + 0.5f) * sideBayWidth;
            renderer_.drawBox(glm::vec3(x - width * 0.5f - 0.04f, windowBottom, windowZ),
                glm::vec3(0.12f, windowHeight, sideBayWidth * 0.58f), glass);
        }
    }
}

// ============================================================================
//  SceneRenderer
// ============================================================================

bool SceneRenderer::initialise() {
    return models_.initialise();
}

void SceneRenderer::shutdown() {
    models_.shutdown();
}

glm::mat4 SceneRenderer::computeVehicleTransform(const glm::vec3& pos, float yaw,
                                                 float upperFloorY, float floorY) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), pos) *
                      glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    const float rampStartX = AeonLayout::rampStartXFor(upperFloorY, floorY);
    if (pos.x < AeonLayout::RAMP_END_X_M && pos.x > rampStartX) {
        const float rampSlope = AeonLayout::rampSlopeAtX(pos.x, upperFloorY, floorY);
        const float rampPitch = std::atan(rampSlope);
        model = model * glm::rotate(glm::mat4(1.0f), rampPitch, glm::vec3(0.0f, 0.0f, 1.0f));
    }
    return model;
}

void SceneRenderer::drawVehicleAt(const Vehicle& vehicle, float floorY, float upperFloorY) const {
    const glm::mat4 model = computeVehicleTransform(vehicle.position(), vehicle.displayYaw(),
                                                    upperFloorY, floorY);
    const glm::vec3 color = vehicle_models::bodyColorForVehicle(vehicle.model(), vehicle.id());
    models_.renderVehicle(renderer_, vehicle.model(), model, color,
                          vehicle.wheelRoll(), vehicle.steerAngle());
}

void SceneRenderer::drawManualPlayerCar(const ParkingWorld& world, float floorY, float upperFloorY) const {
    const glm::mat4 model = computeVehicleTransform(world.playerPosition(), world.playerYaw(),
                                                    upperFloorY, floorY);
    models_.renderVehicle(renderer_, vehicle_models::Model::ToyotaVios, model,
                          glm::vec3(0.12f, 0.38f, 0.84f),
                          world.playerWheelRoll(), world.playerSteer());
}

void SceneRenderer::render(const ParkingWorld& world, const ElevatorSystem& elevator, bool topView) {
    if (exteriorVisible_) {
        renderer_.setCeilingLights({});
        mallExterior_.render();
        ramp_.render(AeonLayout::GROUND_LEVEL_Y_M, AeonLayout::FLOOR_HEIGHT_B1_M, true);
        for (const auto& vehicle : world.vehicles()) {
            if (vehicle.position().x > AeonLayout::RAMP_END_X_M) continue;
            drawVehicleAt(vehicle, AeonLayout::FLOOR_HEIGHT_B1_M, AeonLayout::GROUND_LEVEL_Y_M);
        }
        if (world.manualMode() && world.playerPosition().x <= AeonLayout::RAMP_END_X_M) {
            drawManualPlayerCar(world, AeonLayout::FLOOR_HEIGHT_B1_M, AeonLayout::GROUND_LEVEL_Y_M);
        }
        return;
    }

    const float floorY = world.floorY();
    const float ceilingY = floorY + AeonLayout::FLOOR_TO_CEILING_M;
    const float lightZPositions[] = {-16.0f, -8.0f, 0.0f, 8.0f, 16.0f};
    std::vector<glm::vec3> ceilingLights;
    for (const float z : lightZPositions) {
        for (int grid = 0; grid <= AeonLayout::COLUMN_GRID_X_COUNT + 1; ++grid) {
            const float x = AeonLayout::CORE_MIN_X_M + 1.25f +
                            static_cast<float>(grid) * (AeonLayout::COLUMN_SPACING_X_M * 0.85f);
            if (x > AeonLayout::ZONE_MAX_X_M - 2.0f) continue;
            ceilingLights.emplace_back(x, ceilingY - 0.473f, z);
        }
    }
    renderer_.setCeilingLights(ceilingLights);
    drawShell(floorY);
    drawRealisticColumns(world, floorY);
    drawLaneMarkings(floorY);
    for (const auto& slot : world.slots()) drawParkingSlot(slot, floorY);
    ramp_.render(world.upperFloorY(), floorY,
                 world.floorIndex() == AeonLayout::FLOOR_INDEX_B1);
    guardStation_.render(world.entryBarrierOpenTimer(), world.exitBarrierOpenTimer(), floorY);
    drawLightFixtures(floorY);
    drawMotorbikeArea(floorY);
    drawElevatorCore(floorY, elevator);
    if (!topView) drawBasementCeiling(floorY, world.slots());

    for (const auto& bike : world.motorbikes()) {
        models_.renderMotorbike(renderer_, bike.position);
    }
    for (const auto& vehicle : world.vehicles()) {
        drawVehicleAt(vehicle, floorY, world.upperFloorY());
    }
    if (world.manualMode()) {
        drawManualPlayerCar(world, floorY, world.upperFloorY());
    }
}

void SceneRenderer::drawShell(float floorY) {
    const glm::vec3 floorColor(0.22f, 0.23f, 0.25f);
    const glm::vec3 wallUpperColor(0.92f, 0.93f, 0.95f);
    const glm::vec3 wallLowerColor(0.55f, 0.58f, 0.62f);
    const glm::vec3 wallStripeColor(0.98f, 0.78f, 0.05f);
    const float splitH = 1.30f;
    const float upperH = AeonLayout::FLOOR_TO_CEILING_M - splitH;

    renderer_.drawBox(
        glm::vec3(AeonLayout::WORLD_ORIGIN_X_M,
                  floorY - AeonLayout::FLOOR_SLAB_THICKNESS_M,
                  AeonLayout::WORLD_ORIGIN_Z_M),
        glm::vec3(AeonLayout::ZONE_LENGTH_X_M, AeonLayout::FLOOR_SLAB_THICKNESS_M,
                  AeonLayout::ZONE_WIDTH_Z_M), floorColor);

    renderer_.drawBox(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, floorY, AeonLayout::ZONE_MIN_Z_M),
                      glm::vec3(AeonLayout::ZONE_LENGTH_X_M, splitH, AeonLayout::WALL_THICKNESS_M), wallLowerColor);
    renderer_.drawBox(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, floorY + splitH, AeonLayout::ZONE_MIN_Z_M),
                      glm::vec3(AeonLayout::ZONE_LENGTH_X_M, upperH, AeonLayout::WALL_THICKNESS_M), wallUpperColor);
    {
        const glm::vec3 c(AeonLayout::WORLD_ORIGIN_X_M, floorY + splitH - 0.006f,
                          AeonLayout::ZONE_MIN_Z_M + AeonLayout::WALL_THICKNESS_M + 0.0005f);
        const glm::mat4 m = glm::translate(glm::mat4(1.0f), c) *
                            glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) *
                            glm::scale(glm::mat4(1.0f), glm::vec3(AeonLayout::ZONE_LENGTH_X_M, 1.0f, 0.012f));
        renderer_.draw(renderer_.quadMesh(), m, wallStripeColor);
    }

    const float bikeOpeningSegmentX =
        (AeonLayout::ZONE_LENGTH_X_M - AeonLayout::BIKE_ZONE_ACCESS_OPENING_WIDTH_X_M) *
        AeonLayout::GEOMETRY_HALF_RATIO;
    const float bikeOpeningLeftCenterX = AeonLayout::ZONE_MIN_X_M +
                                          bikeOpeningSegmentX * AeonLayout::GEOMETRY_HALF_RATIO;
    const float bikeOpeningRightCenterX = AeonLayout::ZONE_MAX_X_M -
                                           bikeOpeningSegmentX * AeonLayout::GEOMETRY_HALF_RATIO;
    for (const float segmentCenterX : {bikeOpeningLeftCenterX, bikeOpeningRightCenterX}) {
        renderer_.drawBox(glm::vec3(segmentCenterX, floorY, AeonLayout::ZONE_MAX_Z_M - AeonLayout::WALL_THICKNESS_M),
                          glm::vec3(bikeOpeningSegmentX, splitH, AeonLayout::WALL_THICKNESS_M), wallLowerColor);
        renderer_.drawBox(glm::vec3(segmentCenterX, floorY + splitH, AeonLayout::ZONE_MAX_Z_M - AeonLayout::WALL_THICKNESS_M),
                          glm::vec3(bikeOpeningSegmentX, upperH, AeonLayout::WALL_THICKNESS_M), wallUpperColor);
        {
            const glm::vec3 c(segmentCenterX, floorY + splitH - 0.006f,
                              AeonLayout::ZONE_MAX_Z_M - AeonLayout::WALL_THICKNESS_M - 0.0005f);
            const glm::mat4 m = glm::translate(glm::mat4(1.0f), c) *
                                glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) *
                                glm::scale(glm::mat4(1.0f), glm::vec3(bikeOpeningSegmentX, 1.0f, 0.012f));
            renderer_.draw(renderer_.quadMesh(), m, wallStripeColor);
        }
    }

    const float liftOpeningSegmentZ =
        (AeonLayout::ZONE_WIDTH_Z_M - AeonLayout::ELEVATOR_OPENING_WIDTH_Z_M) *
        AeonLayout::GEOMETRY_HALF_RATIO;
    const float liftOpeningLowerCenterZ = AeonLayout::ZONE_MIN_Z_M +
                                           liftOpeningSegmentZ * AeonLayout::GEOMETRY_HALF_RATIO;
    const float liftOpeningUpperCenterZ = AeonLayout::ZONE_MAX_Z_M -
                                           liftOpeningSegmentZ * AeonLayout::GEOMETRY_HALF_RATIO;
    for (const float segmentCenterZ : {liftOpeningLowerCenterZ, liftOpeningUpperCenterZ}) {
        renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MAX_X_M - AeonLayout::WALL_THICKNESS_M, floorY, segmentCenterZ),
                          glm::vec3(AeonLayout::WALL_THICKNESS_M, splitH, liftOpeningSegmentZ), wallLowerColor);
        renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MAX_X_M - AeonLayout::WALL_THICKNESS_M, floorY + splitH, segmentCenterZ),
                          glm::vec3(AeonLayout::WALL_THICKNESS_M, upperH, liftOpeningSegmentZ), wallUpperColor);
        {
            const glm::vec3 c(AeonLayout::ZONE_MAX_X_M - AeonLayout::WALL_THICKNESS_M - 0.0005f,
                              floorY + splitH - 0.006f, segmentCenterZ);
            const glm::mat4 m = glm::translate(glm::mat4(1.0f), c) *
                                glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)) *
                                glm::scale(glm::mat4(1.0f), glm::vec3(0.012f, 1.0f, liftOpeningSegmentZ));
            renderer_.draw(renderer_.quadMesh(), m, wallStripeColor);
        }
    }

    const float rampMinZ = AeonLayout::RAMP_CENTERLINE_Z_M - AeonLayout::RAMP_TOTAL_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const float rampMaxZ = AeonLayout::RAMP_CENTERLINE_Z_M + AeonLayout::RAMP_TOTAL_WIDTH_Z_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const float westLowerWallLength = rampMinZ - AeonLayout::ZONE_MIN_Z_M;
    const float westUpperWallLength = AeonLayout::ZONE_MAX_Z_M - rampMaxZ;
    const float westLowerWallCenterZ = AeonLayout::ZONE_MIN_Z_M + westLowerWallLength * AeonLayout::GEOMETRY_HALF_RATIO;
    const float westUpperWallCenterZ = rampMaxZ + westUpperWallLength * AeonLayout::GEOMETRY_HALF_RATIO;
    for (const auto& wall : {std::make_pair(westLowerWallCenterZ, westLowerWallLength),
                             std::make_pair(westUpperWallCenterZ, westUpperWallLength)}) {
        const float wCenterZ = wall.first;
        const float wLength = wall.second;
        renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MIN_X_M, floorY, wCenterZ),
                          glm::vec3(AeonLayout::WALL_THICKNESS_M, splitH, wLength), wallLowerColor);
        renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MIN_X_M, floorY + splitH, wCenterZ),
                          glm::vec3(AeonLayout::WALL_THICKNESS_M, upperH, wLength), wallUpperColor);
        {
            const glm::vec3 c(AeonLayout::ZONE_MIN_X_M + AeonLayout::WALL_THICKNESS_M + 0.0005f,
                              floorY + splitH - 0.006f, wCenterZ);
            const glm::mat4 m = glm::translate(glm::mat4(1.0f), c) *
                                glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(0.0f, 0.0f, 1.0f)) *
                                glm::scale(glm::mat4(1.0f), glm::vec3(0.012f, 1.0f, wLength));
            renderer_.draw(renderer_.quadMesh(), m, wallStripeColor);
        }
    }
}

void SceneRenderer::drawRealisticColumns(const ParkingWorld& world, float floorY) {
    const float colSize = AeonLayout::COLUMN_SIZE_M;
    const glm::vec3 upperColor(0.92f, 0.93f, 0.94f);
    const glm::vec3 baseRubberColor(0.12f, 0.12f, 0.14f);
    const glm::vec3 hazardYellow(0.98f, 0.78f, 0.05f);
    const glm::vec3 hazardBlack(0.12f, 0.12f, 0.14f);
    const glm::vec3 silverConduit(0.80f, 0.83f, 0.86f);
    const glm::vec3 clampColor(0.28f, 0.30f, 0.32f);

    for (const auto& col : world.columns()) {
        renderer_.drawBox(glm::vec3(col.x, floorY + 1.15f, col.z),
                          glm::vec3(colSize, 1.85f, colSize), upperColor);
        renderer_.drawBox(glm::vec3(col.x, floorY, col.z),
                          glm::vec3(colSize + 0.03f, 0.08f, colSize + 0.03f), baseRubberColor);
        renderer_.drawBox(glm::vec3(col.x, floorY + 0.08f, col.z),
                          glm::vec3(colSize + 0.015f, 1.07f, colSize + 0.015f), hazardYellow);
        renderer_.drawBox(glm::vec3(col.x, floorY + 1.12f, col.z),
                          glm::vec3(colSize + 0.025f, 0.03f, colSize + 0.025f), baseRubberColor);

        const float bandLen = 0.38f;
        const float bandThick = 0.085f;
        const float faceDist = colSize * 0.5f + 0.0005f;

        auto drawArm = [&](const glm::vec3& center, float angleDeg, int face) {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), center);
            if (face <= 1) {
                m = glm::rotate(m, glm::radians(angleDeg), glm::vec3(0.0f, 0.0f, 1.0f));
                m = glm::rotate(m, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                m = glm::scale(m, glm::vec3(bandLen, 1.0f, bandThick));
            } else {
                const float faceRot = (face == 2) ? 90.0f : -90.0f;
                m = glm::rotate(m, glm::radians(angleDeg), glm::vec3(1.0f, 0.0f, 0.0f));
                m = glm::rotate(m, glm::radians(faceRot), glm::vec3(0.0f, 0.0f, 1.0f));
                m = glm::scale(m, glm::vec3(bandThick, 1.0f, bandLen));
            }
            renderer_.draw(renderer_.quadMesh(), m, hazardBlack);
        };

        const float chevronHeights[4] = {0.20f, 0.44f, 0.68f, 0.92f};
        for (const float chY : chevronHeights) {
            const float y = floorY + chY;
            drawArm(glm::vec3(col.x - 0.15f, y + 0.09f, col.z - faceDist), -35.0f, 0);
            drawArm(glm::vec3(col.x + 0.15f, y + 0.09f, col.z - faceDist),  35.0f, 0);
            drawArm(glm::vec3(col.x - 0.15f, y + 0.09f, col.z + faceDist), -35.0f, 1);
            drawArm(glm::vec3(col.x + 0.15f, y + 0.09f, col.z + faceDist),  35.0f, 1);
            drawArm(glm::vec3(col.x - faceDist, y + 0.09f, col.z - 0.15f),  35.0f, 2);
            drawArm(glm::vec3(col.x - faceDist, y + 0.09f, col.z + 0.15f), -35.0f, 2);
            drawArm(glm::vec3(col.x + faceDist, y + 0.09f, col.z - 0.15f),  35.0f, 3);
            drawArm(glm::vec3(col.x + faceDist, y + 0.09f, col.z + 0.15f), -35.0f, 3);
        }

        const float conduitX = col.x + (colSize * 0.5f + 0.07f);
        const float conduitZ = col.z + 0.06f;
        renderer_.drawPipeY(glm::vec3(conduitX, floorY, conduitZ),
                            AeonLayout::FLOOR_TO_CEILING_M, 0.045f, silverConduit);
        for (float cy = 0.35f; cy < AeonLayout::FLOOR_TO_CEILING_M; cy += 0.65f) {
            renderer_.drawPipeY(glm::vec3(conduitX, floorY + cy, conduitZ),
                                0.035f, 0.056f, clampColor);
        }
    }
}

void SceneRenderer::drawBasementCeiling(float floorY, const std::vector<ParkingSlot>& slots) {
    if (!ceilingVisible_) return;

    const float ceilingY = floorY + AeonLayout::FLOOR_TO_CEILING_M;

    const glm::vec3 ceilingColor(0.92f, 0.93f, 0.94f);
    renderer_.drawBox(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, ceilingY, AeonLayout::WORLD_ORIGIN_Z_M),
                      glm::vec3(AeonLayout::ZONE_LENGTH_X_M, 0.25f, AeonLayout::ZONE_WIDTH_Z_M), ceilingColor);
    renderer_.drawBox(glm::vec3(AeonLayout::ELEVATOR_CORE_CENTER_X_M, ceilingY, AeonLayout::ELEVATOR_CORE_CENTER_Z_M),
                      glm::vec3(AeonLayout::ELEVATOR_CORE_WIDTH_X_M, 0.25f, AeonLayout::ELEVATOR_CORE_DEPTH_Z_M), ceilingColor);
    renderer_.drawBox(glm::vec3(AeonLayout::BIKE_ZONE_CENTER_X_M, ceilingY, AeonLayout::BIKE_ZONE_CENTER_Z_M),
                      glm::vec3(AeonLayout::BIKE_ZONE_WIDTH_X_M, 0.25f, AeonLayout::BIKE_ZONE_DEPTH_Z_M), ceilingColor);

    const glm::vec3 beamColor(0.89f, 0.90f, 0.92f);
    const float beamH = 0.42f;
    const float beamW = 0.65f;
    const float beamBottomY = ceilingY - beamH;

    const float beamZPositions[] = {-21.65f, -11.0f, -5.0f, 5.0f, 11.0f, 21.65f};
    for (const float bz : beamZPositions) {
        renderer_.drawBox(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, beamBottomY, bz),
                          glm::vec3(AeonLayout::ZONE_LENGTH_X_M, beamH, beamW), beamColor);
    }

    for (int grid = 0; grid <= AeonLayout::COLUMN_GRID_X_COUNT; ++grid) {
        const float bx = AeonLayout::CORE_MIN_X_M + static_cast<float>(grid) * AeonLayout::COLUMN_SPACING_X_M;
        renderer_.drawBox(glm::vec3(bx, beamBottomY, AeonLayout::WORLD_ORIGIN_Z_M),
                          glm::vec3(beamW, beamH, AeonLayout::ZONE_WIDTH_Z_M), beamColor);
    }
    renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MIN_X_M + beamW * 0.5f, beamBottomY, AeonLayout::WORLD_ORIGIN_Z_M),
                      glm::vec3(beamW, beamH, AeonLayout::ZONE_WIDTH_Z_M), beamColor);
    renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MAX_X_M - beamW * 0.5f, beamBottomY, AeonLayout::WORLD_ORIGIN_Z_M),
                      glm::vec3(beamW, beamH, AeonLayout::ZONE_WIDTH_Z_M), beamColor);

    const glm::vec3 silverDuctColor(0.82f, 0.85f, 0.88f);
    const glm::vec3 flangeColor(0.45f, 0.48f, 0.52f);
    for (const float ductZ : {-18.5f, 18.5f}) {
        renderer_.drawBox(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, ceilingY - 0.46f, ductZ),
                          glm::vec3(AeonLayout::ZONE_LENGTH_X_M - 4.0f, 0.38f, 0.85f), silverDuctColor);
        for (float fx = AeonLayout::ZONE_MIN_X_M + 2.0f; fx < AeonLayout::ZONE_MAX_X_M - 2.0f; fx += 1.8f) {
            renderer_.drawBox(glm::vec3(fx, ceilingY - 0.47f, ductZ),
                              glm::vec3(0.04f, 0.40f, 0.88f), flangeColor);
        }
    }

    const glm::vec3 fireRed(0.85f, 0.12f, 0.10f);
    const glm::vec3 flangeRed(0.68f, 0.08f, 0.06f);
    const glm::vec3 unistrutColor(0.68f, 0.70f, 0.74f);
    const glm::vec3 sprinklerBrass(0.95f, 0.78f, 0.28f);

    for (const float aisleZ : AeonLayout::AISLE_CENTER_Z_M) {
        const float pipeZ = aisleZ - 0.80f;
        renderer_.drawPipeX(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, ceilingY - 0.52f, pipeZ),
                            AeonLayout::ZONE_LENGTH_X_M - 2.0f, 0.065f, fireRed);
        for (float fx = AeonLayout::ZONE_MIN_X_M + 3.0f; fx < AeonLayout::ZONE_MAX_X_M - 2.0f; fx += 6.0f) {
            renderer_.drawPipeX(glm::vec3(fx, ceilingY - 0.52f, pipeZ), 0.05f, 0.082f, flangeRed);
        }
        for (int grid = 0; grid <= AeonLayout::COLUMN_GRID_X_COUNT; ++grid) {
            const float hx = AeonLayout::CORE_MIN_X_M + static_cast<float>(grid) * AeonLayout::COLUMN_SPACING_X_M;
            renderer_.drawPipeX(glm::vec3(hx, ceilingY - 0.52f, pipeZ), 0.06f, 0.078f, unistrutColor);
            renderer_.drawPipeY(glm::vec3(hx, ceilingY - 0.52f, pipeZ - 0.09f), 0.52f, 0.012f, unistrutColor);
            renderer_.drawPipeY(glm::vec3(hx, ceilingY - 0.52f, pipeZ + 0.09f), 0.52f, 0.012f, unistrutColor);
            renderer_.drawBox(glm::vec3(hx, ceilingY - 0.52f - 0.075f, pipeZ),
                              glm::vec3(0.05f, 0.025f, 0.24f), unistrutColor);
        }
    }

    for (int branch = 0; branch < 12; ++branch) {
        const float branchX = AeonLayout::ZONE_MIN_X_M + 3.0f + static_cast<float>(branch) * 4.2f;
        renderer_.drawPipeZ(glm::vec3(branchX, ceilingY - 0.48f, AeonLayout::WORLD_ORIGIN_Z_M),
                            AeonLayout::ZONE_WIDTH_Z_M - 6.0f, 0.038f, fireRed);
        for (const float aisleZ : AeonLayout::AISLE_CENTER_Z_M) {
            const float pipeZ = aisleZ - 0.80f;
            renderer_.drawPipeY(glm::vec3(branchX, ceilingY - 0.52f, pipeZ), 0.08f, 0.072f, flangeRed);
        }
        for (float sz : {-15.0f, -8.0f, 0.0f, 8.0f, 15.0f}) {
            renderer_.drawPipeY(glm::vec3(branchX, ceilingY - 0.53f, sz), 0.05f, 0.014f, sprinklerBrass);
            renderer_.drawPipeY(glm::vec3(branchX, ceilingY - 0.54f, sz), 0.01f, 0.035f, sprinklerBrass);
        }
    }

    const glm::vec3 cableTrayColor(0.70f, 0.73f, 0.76f);
    for (const float aisleZ : AeonLayout::AISLE_CENTER_Z_M) {
        const float trayZ = aisleZ + 0.80f;
        renderer_.drawBox(glm::vec3(AeonLayout::WORLD_ORIGIN_X_M, ceilingY - 0.48f, trayZ),
                          glm::vec3(AeonLayout::ZONE_LENGTH_X_M - 2.0f, 0.08f, 0.35f), cableTrayColor);
    }

    const glm::vec3 wallPipeSilver(0.78f, 0.82f, 0.85f);
    const float serpStartX = AeonLayout::ZONE_MAX_X_M - 3.5f;
    const float serpZ = AeonLayout::ZONE_MIN_Z_M + 0.08f;
    for (int loop = 0; loop < 4; ++loop) {
        const float py = floorY + 1.4f + static_cast<float>(loop) * 0.22f;
        renderer_.drawPipeX(glm::vec3(serpStartX, py, serpZ), 2.2f, 0.032f, wallPipeSilver);
    }
    renderer_.drawPipeY(glm::vec3(serpStartX - 1.1f, floorY + 1.4f, serpZ), 0.22f, 0.032f, wallPipeSilver);
    renderer_.drawPipeY(glm::vec3(serpStartX + 1.1f, floorY + 1.62f, serpZ), 0.22f, 0.032f, wallPipeSilver);
    renderer_.drawPipeY(glm::vec3(serpStartX - 1.1f, floorY + 1.84f, serpZ), 0.22f, 0.032f, wallPipeSilver);

    for (const auto& slot : slots) {
        const float indZ = slot.center().z - static_cast<float>(slot.rowSide()) * (AeonLayout::STALL_L_M * 0.5f + 0.25f);
        renderer_.drawBox(glm::vec3(slot.center().x, ceilingY - 0.42f, indZ),
                          glm::vec3(0.14f, 0.10f, 0.14f), glm::vec3(0.92f, 0.92f, 0.92f));
        const glm::vec3 ledColor = (slot.state() == ParkingSlot::State::Free)
            ? glm::vec3(0.15f, 0.98f, 0.25f)
            : glm::vec3(0.98f, 0.15f, 0.15f);
        renderer_.drawBox(glm::vec3(slot.center().x, ceilingY - 0.46f, indZ),
                          glm::vec3(0.08f, 0.04f, 0.08f), ledColor);
    }
}

void SceneRenderer::drawLaneMarkings(float floorY) {
    for (const float aisleZ : AeonLayout::AISLE_CENTER_Z_M) {
        for (int marker = 0; marker < AeonLayout::COLUMN_GRID_X_COUNT; ++marker) {
            const float x = AeonLayout::CORE_MIN_X_M +
                            (static_cast<float>(marker) + AeonLayout::GEOMETRY_HALF_RATIO) *
                                AeonLayout::COLUMN_SPACING_X_M;
            drawArrow(x, AeonLayout::inboundTrackZ(aisleZ), 0.0f, floorY);
            drawArrow(x, AeonLayout::outboundTrackZ(aisleZ), AeonLayout::PI, floorY);
        }
    }
    const float perimeterNorthZ = AeonLayout::ZONE_MAX_Z_M -
                                  AeonLayout::PERIMETER_LANE_W_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const float perimeterSouthZ = AeonLayout::ZONE_MIN_Z_M +
                                  AeonLayout::PERIMETER_LANE_W_M * AeonLayout::GEOMETRY_HALF_RATIO;
    drawArrow(AeonLayout::WORLD_ORIGIN_X_M, perimeterNorthZ, AeonLayout::PI, floorY);
    drawArrow(AeonLayout::WORLD_ORIGIN_X_M, perimeterSouthZ, 0.0f, floorY);
    drawArrow(AeonLayout::ZONE_MAX_X_M -
                  AeonLayout::PERIMETER_LANE_W_M * AeonLayout::GEOMETRY_HALF_RATIO,
              AeonLayout::WORLD_ORIGIN_Z_M, AeonLayout::PI * AeonLayout::GEOMETRY_HALF_RATIO,
              floorY);
}

void SceneRenderer::drawArrow(float x, float z, float yaw, float floorY) {
    const glm::mat4 base =
        glm::translate(glm::mat4(1.0f), glm::vec3(x, floorY + 0.0002f, z)) *
        glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::vec3 arrowColor(0.92f, 0.88f, 0.66f);
    const glm::mat4 shaft =
        base * glm::translate(glm::mat4(1.0f),
                              glm::vec3(-AeonLayout::ARROW_LENGTH_M * AeonLayout::ARROW_SHAFT_OFFSET_RATIO,
                                        0.0f, 0.0f)) *
        glm::scale(glm::mat4(1.0f),
                   glm::vec3(AeonLayout::ARROW_LENGTH_M * AeonLayout::ARROW_SHAFT_LENGTH_RATIO,
                             1.0f, AeonLayout::ARROW_STROKE_M));
    renderer_.draw(renderer_.quadMesh(), shaft, arrowColor);
    for (int side : {-1, 1}) {
        const float angle = side > 0 ? AeonLayout::ARROW_HEAD_ANGLE_RAD
                                     : -AeonLayout::ARROW_HEAD_ANGLE_RAD;
        const glm::mat4 head =
            base * glm::translate(glm::mat4(1.0f),
                                  glm::vec3(AeonLayout::ARROW_LENGTH_M * AeonLayout::ARROW_HEAD_OFFSET_RATIO,
                                            0.0f,
                                            static_cast<float>(side) * AeonLayout::ARROW_LENGTH_M *
                                                AeonLayout::ARROW_HEAD_SIDE_RATIO)) *
            glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0.0f, 1.0f, 0.0f)) *
            glm::scale(glm::mat4(1.0f),
                       glm::vec3(AeonLayout::ARROW_LENGTH_M * AeonLayout::ARROW_HEAD_LENGTH_RATIO,
                                 1.0f, AeonLayout::ARROW_STROKE_M));
        renderer_.draw(renderer_.quadMesh(), head, arrowColor);
    }
}

void SceneRenderer::drawParkingSlot(const ParkingSlot& slot, float floorY) {
    glm::vec3 fillColor(0.19f, 0.20f, 0.22f);
    if (slot.state() == ParkingSlot::State::Reserved) fillColor = glm::vec3(0.62f, 0.44f, 0.18f);
    if (slot.state() == ParkingSlot::State::Occupied) fillColor = glm::vec3(0.58f, 0.22f, 0.20f);
    renderer_.drawFlatXZ(
        glm::vec3(slot.center().x, floorY + 0.0001f, slot.center().z),
        glm::vec2(AeonLayout::STALL_W_M - AeonLayout::BAY_MARKING_WIDTH_M * 2.0f,
                  AeonLayout::STALL_L_M - AeonLayout::BAY_MARKING_WIDTH_M * 2.0f), fillColor);

    const glm::vec3 marking(0.96f, 0.78f, 0.08f);
    const float leftX = slot.center().x - AeonLayout::STALL_W_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const float rightX = slot.center().x + AeonLayout::STALL_W_M * AeonLayout::GEOMETRY_HALF_RATIO;
    renderer_.drawFlatXZ(glm::vec3(leftX, floorY + 0.0002f, slot.center().z),
        glm::vec2(AeonLayout::BAY_MARKING_WIDTH_M, AeonLayout::STALL_L_M), marking);
    renderer_.drawFlatXZ(glm::vec3(rightX, floorY + 0.0002f, slot.center().z),
        glm::vec2(AeonLayout::BAY_MARKING_WIDTH_M, AeonLayout::STALL_L_M), marking);
    const float rearZ = slot.center().z + static_cast<float>(slot.rowSide()) *
                        AeonLayout::STALL_L_M * AeonLayout::GEOMETRY_HALF_RATIO;
    renderer_.drawFlatXZ(glm::vec3(slot.center().x, floorY + 0.0002f, rearZ),
        glm::vec2(AeonLayout::STALL_W_M, AeonLayout::BAY_MARKING_WIDTH_M), marking);

    const float stopLen = 1.80f;
    const float stopH = 0.12f;
    const float stopW = 0.16f;
    const float stopperZ = slot.center().z + static_cast<float>(slot.rowSide()) *
                           (AeonLayout::STALL_L_M * 0.5f - 0.30f);
    const float stopperY = floorY + stopH * 0.5f;

    const glm::vec3 rubberBlack(0.07f, 0.07f, 0.08f);
    const glm::vec3 rubberTop(0.11f, 0.11f, 0.12f);
    const glm::vec3 stripeYellow(0.95f, 0.75f, 0.06f);
    const glm::vec3 boltColor(0.18f, 0.19f, 0.21f);

    renderer_.drawBox(glm::vec3(slot.center().x, stopperY, stopperZ),
                      glm::vec3(stopLen, stopH, stopW), rubberBlack);
    renderer_.drawBox(glm::vec3(slot.center().x, floorY + stopH - 0.005f, stopperZ),
                      glm::vec3(stopLen, 0.01f, stopW), rubberTop);

    const float stripeLen = 0.42f;
    const float stripeGap = (stopLen - 3.0f * stripeLen) / 4.0f;
    for (int s = 0; s < 3; ++s) {
        const float sx = slot.center().x - stopLen * 0.5f +
                         stripeGap + static_cast<float>(s) * (stripeLen + stripeGap) +
                         stripeLen * 0.5f;
        renderer_.drawBox(glm::vec3(sx, floorY + stopH + 0.001f, stopperZ),
                          glm::vec3(stripeLen, 0.004f, stopW - 0.01f), stripeYellow);
    }

    for (float px : {-0.65f, 0.65f}) {
        renderer_.drawBox(glm::vec3(slot.center().x + px, floorY + 0.006f, stopperZ),
                          glm::vec3(0.22f, 0.012f, stopW + 0.03f), boltColor);
        renderer_.drawPipeY(glm::vec3(slot.center().x + px, floorY + 0.012f, stopperZ),
                            0.020f, 0.018f, boltColor);
    }
}

void SceneRenderer::drawLightFixtures(float floorY) {
    const float ceilingY = floorY + AeonLayout::FLOOR_TO_CEILING_M;
    const glm::vec3 housingColor(0.36f, 0.38f, 0.41f);
    const glm::vec3 reflectorColor(0.62f, 0.63f, 0.60f);
    const glm::vec3 ledLight(0.97f, 0.985f, 1.0f);
    const glm::vec3 ledEmission(1.25f, 1.30f, 1.40f);
    const glm::vec3 hangerColor(0.20f, 0.22f, 0.24f);

    const float lightZPositions[] = {-16.0f, -8.0f, 0.0f, 8.0f, 16.0f};
    for (const float z : lightZPositions) {
        for (int grid = 0; grid <= AeonLayout::COLUMN_GRID_X_COUNT + 1; ++grid) {
            const float x = AeonLayout::CORE_MIN_X_M + 1.25f +
                            static_cast<float>(grid) * (AeonLayout::COLUMN_SPACING_X_M * 0.85f);
            if (x > AeonLayout::ZONE_MAX_X_M - 2.0f) continue;

            renderer_.drawBox(glm::vec3(x - 0.85f, ceilingY - 0.44f, z),
                              glm::vec3(0.014f, 0.44f, 0.014f), hangerColor);
            renderer_.drawBox(glm::vec3(x + 0.85f, ceilingY - 0.44f, z),
                              glm::vec3(0.014f, 0.44f, 0.014f), hangerColor);
            renderer_.drawBox(glm::vec3(x, ceilingY - 0.46f, z),
                              glm::vec3(2.2f, 0.07f, 0.22f), housingColor);
            renderer_.drawBox(glm::vec3(x, ceilingY - 0.468f, z),
                              glm::vec3(2.02f, 0.008f, 0.18f), reflectorColor);
            renderer_.setEmissive(ledEmission);
            renderer_.drawBox(glm::vec3(x, ceilingY - 0.478f, z),
                              glm::vec3(1.88f, 0.010f, 0.145f), ledLight);
            renderer_.setEmissive(glm::vec3(0.0f));
        }
    }
}

void SceneRenderer::drawMotorbikeArea(float floorY) {
    const glm::vec3 bayColor(0.13f, 0.19f, 0.16f);
    const glm::vec3 lineColor(0.86f, 0.87f, 0.80f);
    renderer_.drawFlatXZ(glm::vec3(AeonLayout::BIKE_ZONE_CENTER_X_M, floorY + 0.0001f, AeonLayout::BIKE_ZONE_CENTER_Z_M),
        glm::vec2(AeonLayout::BIKE_ZONE_WIDTH_X_M, AeonLayout::BIKE_ZONE_DEPTH_Z_M), bayColor);
    renderer_.drawBox(glm::vec3(AeonLayout::BIKE_ZONE_CENTER_X_M,
        floorY + AeonLayout::BIKE_ZONE_ACCESS_PATH_THICKNESS_M * AeonLayout::GEOMETRY_HALF_RATIO,
        AeonLayout::ZONE_MAX_Z_M + AeonLayout::BIKE_ZONE_GAP_FROM_ZONE_M * AeonLayout::GEOMETRY_HALF_RATIO),
        glm::vec3(AeonLayout::BIKE_ZONE_WIDTH_X_M, AeonLayout::BIKE_ZONE_ACCESS_PATH_THICKNESS_M,
                  AeonLayout::BIKE_ZONE_GAP_FROM_ZONE_M), bayColor);
    for (int row = 0; row < AeonLayout::BIKE_ROW_COUNT; ++row) {
        for (int index = 0; index <= AeonLayout::BIKE_STALLS_PER_ROW; ++index) {
            const float x = AeonLayout::motorbikeSlotX(0) - AeonLayout::BIKE_STALL_W_M * AeonLayout::GEOMETRY_HALF_RATIO +
                            static_cast<float>(index) * AeonLayout::BIKE_STALL_W_M;
            renderer_.drawFlatXZ(glm::vec3(x, floorY + 0.0002f, AeonLayout::motorbikeSlotZ(row)),
                glm::vec2(AeonLayout::BIKE_STALL_LINE_WIDTH_M, AeonLayout::BIKE_STALL_L_M), lineColor);
        }
    }
    renderer_.drawFlatXZ(glm::vec3(AeonLayout::BIKE_ZONE_CENTER_X_M, floorY + 0.0002f, AeonLayout::BIKE_ZONE_CENTER_Z_M),
        glm::vec2(AeonLayout::BIKE_ZONE_WIDTH_X_M, AeonLayout::BIKE_STALL_LINE_WIDTH_M), lineColor);
}

void SceneRenderer::drawElevatorCore(float floorY, const ElevatorSystem& elevator) {
    const float leftX = AeonLayout::ELEVATOR_CORE_CENTER_X_M -
                        AeonLayout::ELEVATOR_CORE_WIDTH_X_M * AeonLayout::GEOMETRY_HALF_RATIO;
    renderer_.drawBox(glm::vec3(AeonLayout::ELEVATOR_CORE_CENTER_X_M,
        floorY + AeonLayout::ELEVATOR_LOBBY_FLOOR_THICKNESS_M * AeonLayout::GEOMETRY_HALF_RATIO,
        AeonLayout::ELEVATOR_CORE_CENTER_Z_M),
        glm::vec3(AeonLayout::ELEVATOR_CORE_WIDTH_X_M,
                  AeonLayout::ELEVATOR_LOBBY_FLOOR_THICKNESS_M,
                  AeonLayout::ELEVATOR_CORE_DEPTH_Z_M), glm::vec3(0.38f, 0.40f, 0.42f));

    const float walkwayLength = AeonLayout::ELEVATOR_CORE_CENTER_X_M -
        AeonLayout::ELEVATOR_CORE_WIDTH_X_M * AeonLayout::GEOMETRY_HALF_RATIO -
        AeonLayout::ZONE_MAX_X_M;
    if (walkwayLength > 0.0f) {
        renderer_.drawBox(glm::vec3(AeonLayout::ZONE_MAX_X_M + walkwayLength * AeonLayout::GEOMETRY_HALF_RATIO,
            floorY + AeonLayout::ELEVATOR_WALKWAY_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO,
            AeonLayout::ELEVATOR_CORE_CENTER_Z_M),
            glm::vec3(walkwayLength, AeonLayout::ELEVATOR_WALKWAY_HEIGHT_M,
                      AeonLayout::ELEVATOR_WALKWAY_WIDTH_M), glm::vec3(0.42f, 0.44f, 0.46f));
    }

    const float shaftCenterX = leftX + AeonLayout::ELEVATOR_SHAFT_DEPTH_X_M * AeonLayout::GEOMETRY_HALF_RATIO +
                               AeonLayout::ELEVATOR_DOOR_THICKNESS_M;
    const float doorX = leftX + AeonLayout::ELEVATOR_DOOR_THICKNESS_M * AeonLayout::GEOMETRY_HALF_RATIO;
    const float cabinY = elevator.cabinY();
    const bool cabinVisibleHere =
        std::abs(cabinY - floorY) < (AeonLayout::FLOOR_TO_CEILING_M + 0.5f);
    const glm::vec3 doorFrameColor(0.11f, 0.14f, 0.16f);
    const glm::vec3 doorGlassColor(0.22f, 0.36f, 0.39f);
    const glm::vec3 doorRailColor(0.60f, 0.64f, 0.65f);
    const glm::vec3 doorSafetyBand(0.05f, 0.34f, 0.24f);
    const float doorFaceX = doorX - AeonLayout::ELEVATOR_DOOR_THICKNESS_M *
                                      AeonLayout::GEOMETRY_HALF_RATIO - 0.008f;

    for (int shaft = 0; shaft < AeonLayout::ELEVATOR_SHAFT_COUNT; ++shaft) {
        const float shaftZ = AeonLayout::ELEVATOR_CORE_CENTER_Z_M +
            (static_cast<float>(shaft) -
             static_cast<float>(AeonLayout::ELEVATOR_SHAFT_COUNT - 1) * AeonLayout::GEOMETRY_HALF_RATIO) *
            AeonLayout::ELEVATOR_SHAFT_CENTER_SPACING_Z_M;

        renderer_.drawBox(glm::vec3(shaftCenterX,
            floorY + AeonLayout::FLOOR_TO_CEILING_M * AeonLayout::GEOMETRY_HALF_RATIO, shaftZ),
            glm::vec3(AeonLayout::ELEVATOR_SHAFT_DEPTH_X_M,
                      AeonLayout::FLOOR_TO_CEILING_M - AeonLayout::ELEVATOR_LOBBY_FLOOR_THICKNESS_M,
                      AeonLayout::ELEVATOR_SHAFT_WIDTH_Z_M), glm::vec3(0.22f, 0.24f, 0.27f));

        if (cabinVisibleHere) {
            const float cabinBaseY = cabinY + AeonLayout::ELEVATOR_LOBBY_FLOOR_THICKNESS_M;
            const float cabinCenterY = cabinBaseY +
                AeonLayout::ELEVATOR_CABIN_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO;
            renderer_.drawBox(glm::vec3(shaftCenterX, cabinCenterY, shaftZ),
                glm::vec3(AeonLayout::ELEVATOR_CABIN_DEPTH_X_M,
                          AeonLayout::ELEVATOR_CABIN_HEIGHT_M,
                          AeonLayout::ELEVATOR_CABIN_WIDTH_Z_M),
                glm::vec3(0.78f, 0.80f, 0.84f));
            renderer_.drawBox(glm::vec3(shaftCenterX,
                cabinBaseY + AeonLayout::ELEVATOR_CABIN_FLOOR_THICKNESS_M *
                    AeonLayout::GEOMETRY_HALF_RATIO, shaftZ),
                glm::vec3(AeonLayout::ELEVATOR_CABIN_DEPTH_X_M * 0.95f,
                          AeonLayout::ELEVATOR_CABIN_FLOOR_THICKNESS_M,
                          AeonLayout::ELEVATOR_CABIN_WIDTH_Z_M * 0.95f),
                glm::vec3(0.55f, 0.57f, 0.60f));
        }

        const float landingY = floorY + AeonLayout::ELEVATOR_LOBBY_FLOOR_THICKNESS_M;
        const float open = elevator.doorOpenAmount();
        const float halfDoor = AeonLayout::ELEVATOR_DOOR_WIDTH_M * 0.5f;
        const float maxSlide =
            (AeonLayout::ELEVATOR_SHAFT_WIDTH_Z_M - AeonLayout::ELEVATOR_DOOR_WIDTH_M) *
            AeonLayout::GEOMETRY_HALF_RATIO;
        const float slide = open * std::min(halfDoor + 0.05f, maxSlide);
        const float doorCenterY =
            landingY + AeonLayout::ELEVATOR_DOOR_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO;
        const float openingHalf = AeonLayout::ELEVATOR_DOOR_WIDTH_M * 0.5f;
        for (const float side : {-1.0f, 1.0f}) {
            renderer_.drawBox(
                glm::vec3(doorFaceX, doorCenterY, shaftZ + side * (openingHalf + 0.045f)),
                glm::vec3(0.07f, AeonLayout::ELEVATOR_DOOR_HEIGHT_M + 0.08f, 0.07f),
                doorFrameColor);
        }
        renderer_.drawBox(
            glm::vec3(doorFaceX, landingY + 0.025f, shaftZ),
            glm::vec3(0.08f, 0.05f, AeonLayout::ELEVATOR_DOOR_WIDTH_M + 0.16f),
            doorRailColor);
        const float callPanelZ =
            shaftZ + (shaft == 0 ? -1.0f : 1.0f) * (openingHalf + 0.12f);
        renderer_.drawBox(
            glm::vec3(doorFaceX - 0.008f, landingY + 1.10f, callPanelZ),
            glm::vec3(0.035f, 0.34f, 0.12f), doorFrameColor);
        renderer_.drawBox(
            glm::vec3(doorFaceX - 0.03f, landingY + 1.10f, callPanelZ),
            glm::vec3(0.012f, 0.065f, 0.06f), glm::vec3(0.22f, 0.88f, 0.64f));

        const auto drawDoorLeaf = [&](float leafZ) {
            renderer_.drawBox(
                glm::vec3(doorX, doorCenterY, leafZ),
                glm::vec3(AeonLayout::ELEVATOR_DOOR_THICKNESS_M,
                          AeonLayout::ELEVATOR_DOOR_HEIGHT_M, halfDoor),
                doorFrameColor);
            renderer_.drawBox(
                glm::vec3(doorFaceX, doorCenterY, leafZ),
                glm::vec3(0.012f, AeonLayout::ELEVATOR_DOOR_HEIGHT_M - 0.14f,
                          halfDoor - 0.08f),
                doorGlassColor);

            for (const float edge : {-1.0f, 1.0f}) {
                renderer_.drawBox(
                    glm::vec3(doorFaceX - 0.012f, doorCenterY,
                              leafZ + edge * (halfDoor * 0.5f - 0.025f)),
                    glm::vec3(0.018f, AeonLayout::ELEVATOR_DOOR_HEIGHT_M - 0.12f, 0.045f),
                    doorRailColor);
            }
            for (const float railY : {landingY + 0.09f,
                                      landingY + AeonLayout::ELEVATOR_DOOR_HEIGHT_M - 0.09f}) {
                renderer_.drawBox(
                    glm::vec3(doorFaceX - 0.012f, railY, leafZ),
                    glm::vec3(0.018f, 0.055f, halfDoor - 0.04f), doorRailColor);
            }
            renderer_.drawBox(
                glm::vec3(doorFaceX - 0.014f, landingY + 1.08f, leafZ),
                glm::vec3(0.02f, 0.055f, halfDoor - 0.10f), doorSafetyBand);
        };
        drawDoorLeaf(shaftZ - halfDoor * 0.5f - slide);
        drawDoorLeaf(shaftZ + halfDoor * 0.5f + slide);

        renderer_.drawBox(glm::vec3(doorX,
            landingY + AeonLayout::ELEVATOR_DOOR_HEIGHT_M +
                AeonLayout::ELEVATOR_SIGN_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO,
            shaftZ),
            glm::vec3(AeonLayout::ELEVATOR_DOOR_THICKNESS_M,
                      AeonLayout::ELEVATOR_SIGN_HEIGHT_M, AeonLayout::ELEVATOR_SIGN_WIDTH_M),
            doorFrameColor);
        renderer_.drawBox(
            glm::vec3(doorFaceX - 0.008f,
                      landingY + AeonLayout::ELEVATOR_DOOR_HEIGHT_M +
                          AeonLayout::ELEVATOR_SIGN_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO,
                      shaftZ),
            glm::vec3(0.016f, AeonLayout::ELEVATOR_SIGN_HEIGHT_M * 0.58f,
                      AeonLayout::ELEVATOR_SIGN_WIDTH_M * 0.62f),
            glm::vec3(0.08f, 0.28f, 0.34f));
        renderer_.drawBox(
            glm::vec3(doorFaceX - 0.018f,
                      landingY + AeonLayout::ELEVATOR_DOOR_HEIGHT_M +
                          AeonLayout::ELEVATOR_SIGN_HEIGHT_M * AeonLayout::GEOMETRY_HALF_RATIO,
                      shaftZ),
            glm::vec3(0.012f, 0.025f, 0.14f), glm::vec3(0.24f, 0.88f, 0.62f));
    }
}
