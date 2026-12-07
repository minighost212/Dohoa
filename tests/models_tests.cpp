#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "aeon/core/aeon_layout.h"
#include "aeon/models/vehicle_catalog.h"

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testVehicleCatalogSpecsAndBounds() {
    require(vehicle_models::MODEL_COUNT == 7, "Expected 7 total vehicle models");
    require(vehicle_models::IMPORTED_COUNT == 5, "Expected 5 imported OBJ vehicle models");

    for (int i = 0; i < vehicle_models::MODEL_COUNT; ++i) {
        const auto model = static_cast<vehicle_models::Model>(i);
        const auto spec = vehicle_models::specFor(model);
        require(spec.name != nullptr && spec.name[0] != '\0', "Model name must be non-empty");
        require(spec.length > 2.5f && spec.length <= AeonLayout::STALL_L_M,
                std::string(spec.name) + " length must fit inside parking stall");
        require(spec.width > 1.0f && spec.width <= AeonLayout::STALL_W_M,
                std::string(spec.name) + " width must fit inside parking stall");
        require(spec.height > 0.8f && spec.height < AeonLayout::FLOOR_TO_CEILING_M,
                std::string(spec.name) + " height must clear basement ceiling");
        require(spec.wheelbase > 1.5f && spec.wheelbase < spec.length,
                std::string(spec.name) + " wheelbase must be smaller than length");

        if (i >= 2) {
            require(vehicle_models::isImported(model), "Expected Imported model flag");
            require(vehicle_models::importedIndex(model) == i - 2, "Unexpected imported index");
        } else {
            require(!vehicle_models::isImported(model), "Procedural model should not be imported");
            require(vehicle_models::importedIndex(model) == -1, "Procedural imported index must be -1");
        }
    }

    const auto& vf3Parts = vehicle_models::partsFor(vehicle_models::Model::VinFastVF3);
    require(!vf3Parts.empty(), "VinFast VF 3 must have procedural parts");
    const vehicle_models::Bounds vf3Bounds = vehicle_models::measure(vf3Parts);
    const float vf3Len = vf3Bounds.maxX - vf3Bounds.minX;
    const float vf3Wid = vf3Bounds.maxZ - vf3Bounds.minZ;
    const float vf3Hgt = vf3Bounds.maxY - vf3Bounds.minY;
    require(std::fabs(vf3Len - 3.19f) < 0.05f, "VF 3 procedural length mismatch");
    require(std::fabs(vf3Wid - 1.68f) < 0.08f, "VF 3 procedural width mismatch");
    require(std::fabs(vf3Hgt - 1.62f) < 0.08f, "VF 3 procedural height mismatch");
    require(vf3Bounds.minY >= -0.01f && vf3Bounds.minY <= 0.01f, "VF 3 tyres must rest on y=0");
}

void testDeterministicSelectionAndColors() {
    for (int id = 0; id < 20; ++id) {
        const auto m1 = vehicle_models::modelForVehicleId(id);
        const auto m2 = vehicle_models::modelForVehicleId(id + vehicle_models::MODEL_COUNT);
        require(m1 == m2, "Vehicle model cycling must be periodic and deterministic");
        const glm::vec3 c1 = vehicle_models::bodyColorForVehicle(m1, id);
        const glm::vec3 c2 = vehicle_models::bodyColorForVehicle(m1, id);
        require(c1.x == c2.x && c1.y == c2.y && c1.z == c2.z,
                "Vehicle color selection must be deterministic");
    }
}

} // namespace

int main() {
    try {
        testVehicleCatalogSpecsAndBounds();
        testDeterministicSelectionAndColors();
        std::cout << "All AEON model catalog tests passed.\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "AEON models test failed: " << ex.what() << "\n";
        return 1;
    }
}
