#pragma once

// ============================================================================
//  obj_model.h - Wavefront OBJ / MTL model loader & GPU uploader.
//
//  ObjModel owns the parsed geometry of an .obj file together with the diffuse
//  colours read from its referenced .mtl library. Each material group is stored
//  as an independent car::Mesh / GpuMesh pair so it can be submitted with its
//  own base colour through the existing single-uniform renderer.
// ============================================================================

#include <glm/glm.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "aeon/core/mesh_data.h"
#include "aeon/render/renderer.h"

class ObjModel {
public:
    ObjModel() = default;
    ~ObjModel() { destroy(); }

    ObjModel(const ObjModel&) = delete;
    ObjModel& operator=(const ObjModel&) = delete;

    // Parse the .obj file (and the .mtl it references). Faces belonging to any
    // material named in excludeMaterials are skipped. When useFileNormals is
    // true the per-vertex `vn` normals stored in the file are used for shading.
    bool load(const std::string& objPath,
              const std::vector<std::string>& excludeMaterials = {},
              bool useFileNormals = false);

    // Upload every parsed group to the GPU. Requires an active OpenGL context.
    void upload();

    // Draw all groups with their material diffuse colour.
    void render(Renderer& renderer, const glm::mat4& model) const;

    // Draw all groups, painting body-panel groups with `bodyColor`, spinning
    // detected wheel groups by `wheelRoll`, and steering front wheels by `steer`.
    void render(Renderer& renderer, const glm::mat4& model,
                const glm::vec3& bodyColor, float wheelRoll = 0.0f,
                float steer = 0.0f) const;

    // Reconstruct material colours from material names for showroom cars
    // shipped without a .mtl library. Must be called after load().
    void classifyVehicleMaterials();

    // Re-orient into (+X forward, +Y up, +Z right), scale to `targetLength`,
    // centre in X/Z, rest at y = 0, and split road wheels.
    bool normaliseVehicle(float targetLength);

    // Detect the four road wheels as connected components and move them to
    // dedicated wheel groups carrying their own axle pivot.
    bool splitWheels();

    void destroy();

    bool loaded() const { return loaded_; }
    bool uploaded() const { return uploaded_; }
    glm::vec3 boundingBoxMin() const { return bboxMin_; }
    glm::vec3 boundingBoxMax() const { return bboxMax_; }
    glm::vec3 boundingBoxSize() const { return bboxMax_ - bboxMin_; }
    std::size_t groupCount() const { return groups_.size(); }

private:
    struct Material {
        glm::vec3 diffuse{0.8f, 0.8f, 0.8f};
        bool defined = false;
    };

    struct Group {
        car::Mesh mesh;
        GpuMesh gpu;
        std::string materialName;
        glm::vec3 color{0.8f, 0.8f, 0.8f};
        bool hasColor = false;
        bool useBodyColor = false;
        bool isWheel = false;
        bool wheelFront = false;
        glm::vec3 wheelPivot{0.0f};

        Group() = default;
        Group(Group&&) = default;
        Group& operator=(Group&&) = default;
        Group(const Group&) = delete;
        Group& operator=(const Group&) = delete;
    };

    bool loadMaterials(const std::string& mtlPath);
    void beginGroup(const std::string& materialName);
    void addTriangle(unsigned i0, unsigned i1, unsigned i2,
                     int n0 = -1, int n1 = -1, int n2 = -1);
    void computeNormals();
    void recomputeBounds();
    bool isExcluded(const std::string& materialName) const;

    static std::string lower(const std::string& text);
    static glm::mat4 wheelTransform(const Group& group, float wheelRoll, float steer);
    static glm::vec3 vehicleRoleColor(const std::string& materialName, bool& useBodyColor);

    std::vector<glm::vec3> positions_;
    std::vector<glm::vec3> fileNormals_;
    std::vector<glm::vec3> vertexNormals_;
    bool useFileNormals_ = false;
    std::unordered_map<std::string, Material> materials_;
    std::vector<std::string> excludeMaterials_;
    std::vector<std::unique_ptr<Group>> groups_;
    int currentGroupIndex_ = -1;
    bool currentExcluded_ = false;

    glm::vec3 bboxMin_{0.0f};
    glm::vec3 bboxMax_{0.0f};
    bool bboxValid_ = false;

    bool loaded_ = false;
    bool uploaded_ = false;
};
