#include "aeon/models/model_library.h"

#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <cstdio>
#include <fstream>
#include <vector>

#include "aeon/core/aeon_layout.h"

namespace {

bool fileExists(const std::string& path) {
    std::ifstream in(path);
    return in.good();
}

} // namespace

std::string ModelLibrary::resolveAssetPath(const std::string& relativePath) {
    const std::array<std::string, 5> prefixes = {
        "assets/",
        "./assets/",
        "../assets/",
        "../../assets/",
        ""
    };
    for (const std::string& prefix : prefixes) {
        const std::string candidate = prefix + relativePath;
        if (fileExists(candidate)) {
            return candidate;
        }
    }
    return "assets/" + relativePath;
}

bool ModelLibrary::initialise() {
    const bool buildingOk = loadBuilding();
    loadImportedCars();
    return buildingOk;
}

void ModelLibrary::shutdown() {
    buildingModel_.destroy();
    for (auto& car : importedCars_) {
        if (car) {
            car->destroy();
            car.reset();
        }
    }
}

bool ModelLibrary::loadBuilding() {
    const std::string buildingPath = resolveAssetPath("models/building/aeon_danang_v3.obj");
    std::fprintf(stderr, "[models] loading building OBJ '%s'...\n", buildingPath.c_str());
    std::fflush(stderr);

    const std::vector<std::string> exclude = {"ground", "walk"};
    if (!buildingModel_.load(buildingPath, exclude)) {
        std::fprintf(stderr, "[models] building OBJ load FAILED\n");
        std::fflush(stderr);
        return false;
    }

    std::fprintf(stderr, "[models] uploading building OBJ to GPU...\n");
    std::fflush(stderr);
    buildingModel_.upload();
    std::fprintf(stderr, "[models] building OBJ upload done.\n");
    std::fflush(stderr);

    const glm::vec3 bmin = buildingModel_.boundingBoxMin();
    const glm::vec3 bmax = buildingModel_.boundingBoxMax();
    const glm::vec3 center((bmin.x + bmax.x) * 0.5f, bmin.y,
                           (bmin.z + bmax.z) * 0.5f);
    constexpr float kScale = AeonLayout::MALL_OBJ_SCALE_M;
    constexpr float kLift = AeonLayout::MALL_OBJ_Y_LIFT_M;
    buildingTransform_ = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, kLift, 0.0f)) *
                         glm::scale(glm::mat4(1.0f), glm::vec3(kScale)) *
                         glm::translate(glm::mat4(1.0f), -center);
    return true;
}

bool ModelLibrary::loadImportedCars() {
    bool allOk = true;
    for (int i = 0; i < IMPORTED_CAR_COUNT; ++i) {
        const vehicle_models::Model model = static_cast<vehicle_models::Model>(
            static_cast<int>(vehicle_models::Model::Imported1) + i);
        const std::string path =
            resolveAssetPath("models/cars/car-" + std::to_string(i + 1) + ".obj");

        auto car = std::make_unique<ObjModel>();
        if (!car->load(path, {}, true)) {
            std::fprintf(stderr, "[models] failed to load '%s'\n", path.c_str());
            allOk = false;
            continue;
        }
        car->classifyVehicleMaterials();
        car->normaliseVehicle(vehicle_models::specFor(model).length);
        car->upload();
        importedCars_[static_cast<std::size_t>(i)] = std::move(car);
    }
    return allOk;
}

bool ModelLibrary::hasImportedCar(vehicle_models::Model model) const {
    const int index = vehicle_models::importedIndex(model);
    return index >= 0 && importedCars_[static_cast<std::size_t>(index)] != nullptr;
}

int ModelLibrary::loadedImportedCount() const {
    int count = 0;
    for (const auto& car : importedCars_) {
        if (car && car->uploaded()) ++count;
    }
    return count;
}

void ModelLibrary::renderBuilding(Renderer& renderer) const {
    buildingModel_.render(renderer, buildingTransform_);
}

void ModelLibrary::renderVehicle(Renderer& renderer, vehicle_models::Model model,
                                 const glm::mat4& transform, const glm::vec3& bodyColor,
                                 float wheelRoll, float steer) const {
    if (vehicle_models::isImported(model)) {
        const int index = vehicle_models::importedIndex(model);
        if (index >= 0) {
            const std::unique_ptr<ObjModel>& car = importedCars_[static_cast<std::size_t>(index)];
            if (car && car->uploaded()) {
                car->render(renderer, transform, bodyColor, wheelRoll, steer);
                return;
            }
        }
        // Fallback if an external showroom OBJ failed to load.
        renderer.drawCar(transform, bodyColor, wheelRoll, steer);
        return;
    }
    renderer.drawVehicle(model, transform, bodyColor, wheelRoll, steer);
}

void ModelLibrary::renderMotorbike(Renderer& renderer, const glm::vec3& position) const {
    const glm::vec3 rubber(0.0f, 0.0f, 0.0f);
    const glm::vec3 frame(0.72f, 0.12f, 0.08f);
    const glm::vec3 seat(0.06f, 0.065f, 0.07f);
    const float y = position.y;

    renderer.drawBox(
        glm::vec3(position.x, y + AeonLayout::BIKE_WHEEL_RADIUS_M,
                  position.z - AeonLayout::BIKE_STALL_L_M * AeonLayout::BIKE_WHEEL_OFFSET_RATIO),
        glm::vec3(AeonLayout::BIKE_WHEEL_WIDTH_M, AeonLayout::BIKE_WHEEL_RADIUS_M * 2.0f,
                  AeonLayout::BIKE_WHEEL_RADIUS_M * AeonLayout::BIKE_WHEEL_THICKNESS_RATIO),
        rubber);
    renderer.drawBox(
        glm::vec3(position.x, y + AeonLayout::BIKE_WHEEL_RADIUS_M,
                  position.z + AeonLayout::BIKE_STALL_L_M * AeonLayout::BIKE_WHEEL_OFFSET_RATIO),
        glm::vec3(AeonLayout::BIKE_WHEEL_WIDTH_M, AeonLayout::BIKE_WHEEL_RADIUS_M * 2.0f,
                  AeonLayout::BIKE_WHEEL_RADIUS_M * AeonLayout::BIKE_WHEEL_THICKNESS_RATIO),
        rubber);
    renderer.drawBox(
        glm::vec3(position.x, y + AeonLayout::BIKE_WHEEL_RADIUS_M * AeonLayout::BIKE_BODY_RAISE_RATIO,
                  position.z),
        glm::vec3(AeonLayout::BIKE_BODY_WIDTH_M,
                  AeonLayout::BIKE_BODY_HEIGHT_M,
                  AeonLayout::BIKE_BODY_LENGTH_M * AeonLayout::BIKE_BODY_LENGTH_RATIO),
        frame);
    renderer.drawBox(
        glm::vec3(position.x, y + AeonLayout::BIKE_WHEEL_RADIUS_M * AeonLayout::BIKE_SEAT_RAISE_RATIO,
                  position.z - AeonLayout::BIKE_SEAT_LENGTH_M * AeonLayout::BIKE_SEAT_Z_OFFSET_RATIO),
        glm::vec3(AeonLayout::BIKE_BODY_WIDTH_M * AeonLayout::BIKE_SEAT_WIDTH_RATIO,
                  AeonLayout::BIKE_BODY_HEIGHT_M * AeonLayout::BIKE_SEAT_HEIGHT_RATIO,
                  AeonLayout::BIKE_SEAT_LENGTH_M),
        seat);
    renderer.drawBox(
        glm::vec3(position.x, y + AeonLayout::BIKE_WHEEL_RADIUS_M * AeonLayout::BIKE_HANDLEBAR_RAISE_RATIO,
                  position.z + AeonLayout::BIKE_BODY_LENGTH_M * AeonLayout::BIKE_HANDLEBAR_Z_RATIO),
        glm::vec3(AeonLayout::BIKE_HANDLEBAR_WIDTH_M, AeonLayout::BIKE_WHEEL_WIDTH_M,
                  AeonLayout::BIKE_WHEEL_WIDTH_M),
        glm::vec3(0.15f, 0.16f, 0.17f));
    renderer.drawBox(
        glm::vec3(position.x, y + AeonLayout::BIKE_WHEEL_RADIUS_M * 2.0f,
                  position.z + AeonLayout::BIKE_BODY_LENGTH_M * AeonLayout::BIKE_FRONT_LAMP_Z_RATIO),
        glm::vec3(AeonLayout::BIKE_BODY_WIDTH_M * AeonLayout::BIKE_FRONT_LAMP_WIDTH_RATIO,
                  AeonLayout::BIKE_BODY_HEIGHT_M * AeonLayout::BIKE_FRONT_LAMP_HEIGHT_RATIO,
                  AeonLayout::BIKE_BODY_LENGTH_M * AeonLayout::BIKE_FRONT_LAMP_LENGTH_RATIO),
        glm::vec3(0.88f, 0.84f, 0.68f));
}
