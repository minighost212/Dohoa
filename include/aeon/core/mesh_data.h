#pragma once

// ============================================================================
//  mesh_data.h - GL-free mesh, material, spline curve, and procedural geometry
//  primitives shared by procedural vehicles and Wavefront OBJ models.
//  Coordinates: +X forward, +Y up, +Z right, metres.
// ============================================================================

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <tuple>
#include <utility>
#include <vector>

#include "aeon/core/aeon_layout.h"

namespace car {

using glm::mat4;
using glm::vec2;
using glm::vec3;

constexpr float PI = AeonLayout::PI;

enum Mat {
    BODY = 0,
    GLASS = 1,
    RUBBER = 2,
    ALLOY = 3,
    CHROME = 4,
    BLACK = 5,
    LAMP_HEAD = 6,
    LAMP_TAIL = 7,
    CABIN = 8,
    SIGN = 9,
    BEACON_B = 10,
    BEACON_A = 11,
    BEACON_R = 12,
    BRAKE = 13,
    FABRIC = 14,
    PAINT = 15,
    SPOKE = 16,
    GROUND = 99
};

struct Vertex {
    vec3 p;
    vec3 n;
    vec2 uv;
    float mat;
};

struct Mesh {
    std::vector<Vertex> v;
    std::vector<unsigned> i;

    void append(const Mesh& other) {
        const unsigned base = static_cast<unsigned>(v.size());
        v.insert(v.end(), other.v.begin(), other.v.end());
        for (unsigned idx : other.i) {
            i.push_back(base + idx);
        }
    }
};

// Transform vertices and normals (inverting triangle winding if mirrored).
inline void transform(Mesh& m, const mat4& T) {
    const glm::mat3 N = glm::transpose(glm::inverse(glm::mat3(T)));
    for (auto& q : m.v) {
        q.p = vec3(T * glm::vec4(q.p, 1.0f));
        q.n = glm::normalize(N * q.n);
    }
    if (glm::determinant(glm::mat3(T)) < 0.0f) {
        for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
            std::swap(m.i[k + 1], m.i[k + 2]);
        }
    }
}

inline void smoothNormals(Mesh& m) {
    for (auto& v : m.v) v.n = vec3(0.0f);
    for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        Vertex& a = m.v[m.i[k]];
        Vertex& b = m.v[m.i[k + 1]];
        Vertex& c = m.v[m.i[k + 2]];
        const vec3 n = glm::cross(b.p - a.p, c.p - a.p); // area weighted
        a.n += n;
        b.n += n;
        c.n += n;
    }
    for (auto& v : m.v) {
        const float l = glm::length(v.n);
        v.n = l > 1e-12f ? v.n / l : vec3(0.0f, 1.0f, 0.0f);
    }
}

// Average normals of vertices sharing a position (closes seams / poles).
inline void weld(Mesh& m) {
    using K = std::tuple<int, int, int>;
    std::map<K, vec3> acc;
    auto key = [](const vec3& p) {
        return K(static_cast<int>(std::lround(p.x * 2e4f)),
                 static_cast<int>(std::lround(p.y * 2e4f)),
                 static_cast<int>(std::lround(p.z * 2e4f)));
    };
    for (const auto& q : m.v) acc[key(q.p)] += q.n;
    for (auto& q : m.v) {
        const vec3 s = acc[key(q.p)];
        const float l = glm::length(s);
        if (l > 1e-9f) q.n = s / l;
    }
}

// 1-D monotone cubic curve (Fritsch-Carlson limiter, no overshoot).
struct Curve {
    std::vector<float> X, Y, M;

    Curve(std::initializer_list<std::pair<float, float>> knots) {
        for (const auto& q : knots) {
            X.push_back(q.first);
            Y.push_back(q.second);
        }
        const size_t n = X.size();
        M.assign(n, 0.0f);
        std::vector<float> d(n - 1), h(n - 1);
        for (size_t i = 0; i + 1 < n; i++) {
            h[i] = X[i + 1] - X[i];
            d[i] = (Y[i + 1] - Y[i]) / h[i];
        }
        M[0] = d[0];
        M[n - 1] = d[n - 2];
        for (size_t i = 1; i + 1 < n; i++) {
            M[i] = d[i - 1] * d[i] <= 0.0f
                ? 0.0f
                : (d[i - 1] * h[i] + d[i] * h[i - 1]) / (h[i - 1] + h[i]);
        }
        for (size_t i = 0; i + 1 < n; i++) {
            if (d[i] == 0.0f) {
                M[i] = M[i + 1] = 0.0f;
                continue;
            }
            const float a = M[i] / d[i];
            const float b = M[i + 1] / d[i];
            const float s = a * a + b * b;
            if (s > 9.0f) {
                const float t = 3.0f / std::sqrt(s);
                M[i] = t * a * d[i];
                M[i + 1] = t * b * d[i];
            }
        }
    }

    float operator()(float x) const {
        if (x <= X.front()) return Y.front();
        if (x >= X.back()) return Y.back();
        const size_t i = static_cast<size_t>(std::upper_bound(X.begin(), X.end(), x) - X.begin() - 1);
        const float h = X[i + 1] - X[i];
        const float t = (x - X[i]) / h;
        const float t2 = t * t;
        const float t3 = t2 * t;
        return (2.0f * t3 - 3.0f * t2 + 1.0f) * Y[i] +
               (t3 - 2.0f * t2 + t) * h * M[i] +
               (-2.0f * t3 + 3.0f * t2) * Y[i + 1] +
               (t3 - t2) * h * M[i + 1];
    }
};

// Rounded polygon: every corner replaced by a quadratic-Bezier fillet (K points).
inline void buildRing(const std::vector<vec2>& V, const std::vector<float>& R, int K,
                      std::vector<vec2>& out, std::vector<int>& mid) {
    const size_t n = V.size();
    mid.assign(n, 0);
    for (size_t i = 0; i < n; i++) {
        const vec2 P = V[i];
        const vec2 A = V[(i + n - 1) % n];
        const vec2 B = V[(i + 1) % n];
        if (R[i] <= 0.0f) {
            mid[i] = static_cast<int>(out.size());
            out.push_back(P);
            continue;
        }
        const float la = glm::length(A - P);
        const float lb = glm::length(B - P);
        const float r = std::min(R[i], 0.45f * std::min(la, lb));
        const vec2 p0 = P + (A - P) / la * r;
        const vec2 p1 = P + (B - P) / lb * r;
        const int start = static_cast<int>(out.size());
        for (int k = 0; k < K; k++) {
            const float t = static_cast<float>(k) / static_cast<float>(K - 1);
            out.push_back((1.0f - t) * (1.0f - t) * p0 +
                          2.0f * t * (1.0f - t) * P +
                          t * t * p1);
        }
        mid[i] = start + K / 2;
    }
}

// Surface of revolution around local Z. profile = (radius, axial position).
inline Mesh lathe(const std::vector<vec2>& prof, int seg, int mat,
                  float a0 = 0.0f, float a1 = 2.0f * PI) {
    Mesh m;
    const int n = static_cast<int>(prof.size());
    for (int s = 0; s <= seg; s++) {
        const float a = a0 + (a1 - a0) * static_cast<float>(s) / static_cast<float>(seg);
        const float c = std::cos(a);
        const float sn = std::sin(a);
        for (int k = 0; k < n; k++) {
            m.v.push_back({vec3(prof[k].x * c, prof[k].x * sn, prof[k].y),
                           vec3(0.0f, 1.0f, 0.0f),
                           vec2(prof[k].x, a),
                           static_cast<float>(mat)});
        }
    }
    for (int s = 0; s < seg; s++) {
        for (int k = 0; k < n - 1; k++) {
            const unsigned a = static_cast<unsigned>(s * n + k);
            const unsigned b = a + 1;
            const unsigned c = static_cast<unsigned>((s + 1) * n + k);
            const unsigned d = c + 1;
            m.i.insert(m.i.end(), {a, c, b, b, c, d});
        }
    }
    smoothNormals(m);
    weld(m);
    return m;
}

inline float spow(float v, float e) {
    return (v < 0.0f ? -1.0f : 1.0f) * std::pow(std::fabs(v), e);
}

// Rounded box / ellipsoid family (e = 1 ellipsoid, e -> 0 box).
inline Mesh superEllipsoid(vec3 r, float e1, float e2, int mat, int nu = 40, int nv = 24) {
    Mesh m;
    for (int i = 0; i <= nu; i++) {
        const float u = -PI + 2.0f * PI * static_cast<float>(i) / static_cast<float>(nu);
        for (int j = 0; j <= nv; j++) {
            const float v = -PI * 0.5f + PI * static_cast<float>(j) / static_cast<float>(nv);
            const float cv = std::cos(v);
            const float sv = std::sin(v);
            const float cu = std::cos(u);
            const float su = std::sin(u);
            const vec3 p(r.x * spow(cv, e1) * spow(cu, e2),
                         r.y * spow(sv, e1),
                         r.z * spow(cv, e1) * spow(su, e2));
            m.v.push_back({p, vec3(0.0f, 1.0f, 0.0f), vec2(0.0f), static_cast<float>(mat)});
        }
    }
    for (int i = 0; i < nu; i++) {
        for (int j = 0; j < nv; j++) {
            const unsigned a = static_cast<unsigned>(i * (nv + 1) + j);
            const unsigned b = a + 1;
            const unsigned c = static_cast<unsigned>((i + 1) * (nv + 1) + j);
            const unsigned d = c + 1;
            m.i.insert(m.i.end(), {a, c, b, b, c, d});
        }
    }
    smoothNormals(m);
    weld(m);
    return m;
}

} // namespace car
