#pragma once

// ============================================================================
//  scene_renderer.h - Presentation layer coordinating the exterior massing,
//  basement levels, ramps, guard station, elevator core, and all models.
// ============================================================================

#include <vector>

#include <glm/glm.hpp>

#include "aeon/models/model_library.h"
#include "aeon/render/renderer.h"
#include "aeon/scene/basement_ramp.h"
#include "aeon/scene/guard_station.h"
#include "aeon/sim/parking_world.h"

class AeonMallExterior {
public:
    AeonMallExterior(Renderer& renderer, const ModelLibrary& models)
        : renderer_(renderer), models_(models) {}

    void render() const;

private:
    void drawGround() const;
    void drawStreet() const;
    void drawNeighborhood() const;
    void drawTree(float x, float z, float scale, const glm::vec3& foliage,
                  float baseY = 0.0f) const;
    void drawContextBuilding(float x, float z, float width, float depth,
                             float height, int floors,
                             const glm::vec3& facade) const;

    Renderer& renderer_;
    const ModelLibrary& models_;
};

class SceneRenderer {
public:
    explicit SceneRenderer(Renderer& renderer)
        : renderer_(renderer),
          mallExterior_(renderer, models_),
          ramp_(renderer),
          guardStation_(renderer) {}

    bool initialise();
    void shutdown();

    void render(const ParkingWorld& world, const ElevatorSystem& elevator, bool topView = false);
    void toggleExterior() { exteriorVisible_ = !exteriorVisible_; }
    void setExteriorVisible(bool visible) { exteriorVisible_ = visible; }
    bool exteriorVisible() const { return exteriorVisible_; }
    void toggleCeiling() { ceilingVisible_ = !ceilingVisible_; }
    void setCeilingVisible(bool visible) { ceilingVisible_ = visible; }
    bool ceilingVisible() const { return ceilingVisible_; }

private:
    void drawShell(float floorY);
    void drawBasementCeiling(float floorY, const std::vector<ParkingSlot>& slots);
    void drawRealisticColumns(const ParkingWorld& world, float floorY);
    void drawLaneMarkings(float floorY);
    void drawArrow(float x, float z, float yaw, float floorY);
    void drawParkingSlot(const ParkingSlot& slot, float floorY);
    void drawLightFixtures(float floorY);
    void drawMotorbikeArea(float floorY);
    void drawElevatorCore(float floorY, const ElevatorSystem& elevator);
    void drawVehicleAt(const Vehicle& vehicle, float floorY, float upperFloorY) const;
    void drawManualPlayerCar(const ParkingWorld& world, float floorY, float upperFloorY) const;

    static glm::mat4 computeVehicleTransform(const glm::vec3& pos, float yaw,
                                             float upperFloorY, float floorY);

    Renderer& renderer_;
    ModelLibrary models_;
    AeonMallExterior mallExterior_;
    BasementRamp ramp_;
    GuardStation guardStation_;
    bool exteriorVisible_ = true;
    bool ceilingVisible_ = true;
};
