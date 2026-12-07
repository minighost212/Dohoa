#pragma once

// ============================================================================
//  renderer.h - OpenGL resource wrappers (RAII) and the low-level renderer.
//  ShaderProgram owns a linked GLSL program with cached uniform locations,
//  GpuMesh owns one VAO/VBO/EBO triplet, and Renderer bundles shaders, unit
//  primitives, dynamic box batching, and the procedural Vios / part-table cars.
// ============================================================================

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>

#include "aeon/core/mesh_data.h"
#include "aeon/models/vehicle_catalog.h"

class ShaderProgram {
public:
    ShaderProgram() = default;
    ~ShaderProgram() { destroy(); }
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    bool build(const char* vertexSource, const char* fragmentSource);
    bool buildCarShader(const char* common, const char* vertexSource, const char* fragmentSource);

    void use() const { glUseProgram(id_); }
    GLuint id() const { return id_; }
    GLint uniformLocation(const char* name) const { return glGetUniformLocation(id_, name); }

    void setMVP(const glm::mat4& matrix) const {
        glUniformMatrix4fv(uMVP_, 1, GL_FALSE, glm::value_ptr(matrix));
    }
    void setModel(const glm::mat4& matrix) const {
        glUniformMatrix4fv(uModel_, 1, GL_FALSE, glm::value_ptr(matrix));
    }
    void setColor(const glm::vec3& color) const {
        glUniform3fv(uColor_, 1, glm::value_ptr(color));
    }
    void setLight(const glm::vec3& direction) const {
        glUniform3fv(uLight_, 1, glm::value_ptr(direction));
    }
    void setCamPos(const glm::vec3& camPos) const {
        if (uCamPos_ != -1) {
            glUniform3fv(uCamPos_, 1, glm::value_ptr(camPos));
        }
    }
    void setEmissive(const glm::vec3& emissive) const {
        if (uEmissive_ != -1) {
            glUniform3fv(uEmissive_, 1, glm::value_ptr(emissive));
        }
    }

    void destroy();

private:
    static GLuint compile(GLenum type, const char* source);

    GLuint id_ = 0;
    GLint uMVP_ = -1;
    GLint uModel_ = -1;
    GLint uColor_ = -1;
    GLint uLight_ = -1;
    GLint uCamPos_ = -1;
    GLint uEmissive_ = -1;
};

class GpuMesh {
public:
    GpuMesh() = default;
    ~GpuMesh() { destroy(); }
    GpuMesh(const GpuMesh&) = delete;
    GpuMesh& operator=(const GpuMesh&) = delete;
    GpuMesh(GpuMesh&& other) noexcept;
    GpuMesh& operator=(GpuMesh&& other) noexcept;

    void upload(const car::Mesh& mesh);
    void draw() const;
    GLsizei indexCount() const { return indexCount_; }
    void destroy();

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};

class Renderer {
public:
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialise();
    void shutdown();

    void beginFrame(const glm::mat4& viewProjection, const glm::vec3& lightDirection,
                    const glm::vec3& cameraPosition);
    void endScene();

    void setViewProjection(const glm::mat4& viewProjection);
    const glm::mat4& viewProjection() const { return viewProjection_; }
    void setCeilingLights(const std::vector<glm::vec3>& positions) const;

    void draw(const GpuMesh& mesh, const glm::mat4& model, const glm::vec3& color) const;
    void drawBox(const glm::vec3& bottomCenter, const glm::vec3& size,
                 const glm::vec3& color) const;
    void drawOrientedBox(const glm::vec3& center, const glm::vec3& size, float rotationZ,
                         const glm::vec3& color) const;
    void drawFlatXZ(const glm::vec3& center, const glm::vec2& sizeXZ,
                    const glm::vec3& color) const;
    void drawFlatXZRotated(const glm::vec3& center, const glm::vec2& sizeXZ,
                           float yaw, const glm::vec3& color) const;

    void drawCar(const glm::mat4& model, const glm::vec3& color,
                 float wheelRoll = 0.0f, float steer = 0.0f) const;
    void drawVehicle(vehicle_models::Model type, const glm::mat4& model,
                     const glm::vec3& bodyColor, float wheelRoll = 0.0f,
                     float steer = 0.0f) const;
    void drawRollingWheel(const glm::mat4& carModel, const vehicle_models::Part& part,
                          float wheelRoll, float steer, const glm::vec3& color) const;

    void drawPipe(const glm::vec3& start, const glm::vec3& end, float radius,
                  const glm::vec3& color) const;
    void drawPipeX(const glm::vec3& center, float length, float radius, const glm::vec3& color) const;
    void drawPipeY(const glm::vec3& bottomCenter, float height, float radius, const glm::vec3& color) const;
    void drawPipeZ(const glm::vec3& center, float length, float radius, const glm::vec3& color) const;

    void setEmissive(const glm::vec3& emissive) const;

    const GpuMesh& boxMesh() const { return boxMesh_; }
    const GpuMesh& cylinderMesh() const { return cylinderMesh_; }
    const GpuMesh& quadMesh() const { return quadMesh_; }
    const GpuMesh& carMesh() const { return carMesh_; }

private:
    void appendBoxToBatch(const glm::vec3& bottomCenter, const glm::vec3& size,
                          const glm::vec3& color) const;
    void flushBatch() const;
    static const char* glyph(char c);
    void createTextAtlas();

    ShaderProgram program_;
    ShaderProgram carProgram_;
    GpuMesh boxMesh_;
    GpuMesh cylinderMesh_;
    GpuMesh quadMesh_;
    GpuMesh carMesh_;
    GpuMesh carWheelMesh_;
    GLuint textAtlas_ = 0;
    glm::mat4 viewProjection_{1.0f};
    glm::vec3 lightDir_{0.0f, 1.0f, 0.0f};
    glm::vec3 cameraPos_{0.0f};
    GLint uCeilingLightCount_ = -1;
    GLint uCeilingLightPositions_ = -1;
    GLint uCarMVP_ = -1;
    GLint uCarCam_ = -1;
    GLint uCarSun_ = -1;
    GLint uCarBase_ = -1;
    GLint uCarPass_ = -1;
    GLint uCarExp_ = -1;
    GLint uCarTex_ = -1;
    GLint uCarPart_ = -1;

    GLuint batchVao_ = 0;
    GLuint batchVbo_ = 0;
    GLuint batchEbo_ = 0;
    mutable std::vector<car::Vertex> batchVerts_;
    mutable std::vector<unsigned> batchIndices_;
    mutable glm::vec3 batchColor_{1.0f};
    mutable bool hasBatchColor_ = false;
    bool batchingEnabled_ = false;
    mutable glm::vec3 lastColor_{1.0f};
    mutable bool lastColorValid_ = false;
};
