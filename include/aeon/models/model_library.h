#pragma once

// ============================================================================
//  model_library.h - Unified 3D Model Manager.
//  Consolidates all external Wavefront OBJ assets (AEON Mall exterior +
//  showroom cars) and procedural vehicle models (Toyota Vios, VinFast VF 3,
//  motorbikes) behind one cohesive interface.
// ============================================================================

#include <array>
#include <memory>
#include <string>

#include <glm/glm.hpp>

#include "aeon/models/obj_model.h"
#include "aeon/models/vehicle_catalog.h"
#include "aeon/render/renderer.h"

class ModelLibrary {
public:
    static constexpr int IMPORTED_CAR_COUNT = vehicle_models::IMPORTED_COUNT;

    // Load & upload all building and showroom vehicle OBJ models.
    // Returns true if the primary building model loaded successfully.
    bool initialise();
    void shutdown();

    // Render the AEON Mall exterior OBJ building at its calibrated placement.
    void renderBuilding(Renderer& renderer) const;

    // Unified vehicle render path for ALL car models (procedural Toyota Vios,
    // procedural VinFast VF 3, and imported .obj showroom vehicles).
    void renderVehicle(Renderer& renderer, vehicle_models::Model model,
                       const glm::mat4& transform, const glm::vec3& bodyColor,
                       float wheelRoll = 0.0f, float steer = 0.0f) const;

    // Procedural parked/moving motorbike model.
    void renderMotorbike(Renderer& renderer, const glm::vec3& position) const;

    bool hasBuilding() const { return buildingModel_.uploaded(); }
    bool hasImportedCar(vehicle_models::Model model) const;
    int loadedImportedCount() const;

    // Resolve a path relative to `assets/` across common working directories
    // (project root, build/, build/Release/, etc.).
    static std::string resolveAssetPath(const std::string& relativePath);

private:
    bool loadBuilding();
    bool loadImportedCars();

    ObjModel buildingModel_;
    glm::mat4 buildingTransform_{1.0f};
    std::array<std::unique_ptr<ObjModel>, IMPORTED_CAR_COUNT> importedCars_{};
};
