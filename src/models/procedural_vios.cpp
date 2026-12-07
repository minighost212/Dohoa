#include "aeon/models/procedural_vios.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace car {

Mesh buildBody() {
    static const Curve Yt({
        {X_REAR, 0.90f}, {-2.12f, 0.945f}, {-1.90f, 0.975f}, {-1.65f, 0.98f},
        {-1.48f, 0.985f}, {-1.25f, 1.12f}, {-1.05f, 1.27f}, {-0.85f, 1.385f}, {-0.60f, 1.45f},
        {-0.30f, 1.468f}, {0.0f, 1.45f}, {0.22f, 1.40f}, {0.45f, 1.285f}, {0.70f, 1.13f},
        {0.90f, 1.01f}, {1.02f, 0.965f}, {1.20f, 0.935f}, {1.50f, 0.905f}, {1.85f, 0.86f},
        {2.05f, 0.82f}, {2.15f, 0.78f}, {X_FRONT, 0.74f}
    });
    static const Curve Yb({
        {X_REAR, 0.34f}, {-2.05f, 0.30f}, {-1.80f, 0.24f}, {-1.40f, 0.20f},
        {-1.0f, 0.19f}, {1.0f, 0.19f}, {1.40f, 0.20f}, {1.80f, 0.21f}, {2.05f, 0.24f}, {X_FRONT, 0.27f}
    });
    static const Curve Ys({
        {X_REAR, 0.90f}, {-1.9f, 0.965f}, {-1.2f, 0.965f}, {-0.8f, 0.955f},
        {0.0f, 0.945f}, {0.8f, 0.94f}, {1.2f, 0.92f}, {1.6f, 0.885f}, {X_FRONT, 0.80f}
    });
    static const Curve Wm({
        {X_REAR, 0.78f}, {-2.0f, 0.82f}, {-1.6f, 0.845f}, {-0.5f, 0.855f},
        {0.8f, 0.85f}, {1.6f, 0.845f}, {2.0f, 0.83f}, {X_FRONT, 0.79f}
    });
    static const Curve Wt({
        {X_REAR, 0.60f}, {-2.0f, 0.70f}, {-1.75f, 0.76f}, {-1.5f, 0.74f},
        {-1.3f, 0.68f}, {-1.0f, 0.63f}, {-0.8f, 0.615f}, {0.0f, 0.61f}, {0.3f, 0.635f}, {0.6f, 0.69f},
        {0.9f, 0.745f}, {1.1f, 0.76f}, {1.8f, 0.75f}, {X_FRONT, 0.62f}
    });

    auto cap = [](float x) {
        const float rf = 0.40f, rr = 0.36f, p = 2.4f;
        float d = 0.0f;
        if (x > X_FRONT - rf) d = (x - (X_FRONT - rf)) / rf;
        else if (x < X_REAR + rr) d = ((X_REAR + rr) - x) / rr;
        d = std::min(d, 1.0f);
        return std::pow(std::max(0.0f, 1.0f - std::pow(d, p)), 1.0f / p);
    };

    const int NS = 180;
    const int K = 7;
    Mesh m;
    int N = 0;
    for (int s = 0; s <= NS; s++) {
        const float u = static_cast<float>(s) / static_cast<float>(NS);
        const float x = X_REAR + (X_FRONT - X_REAR) * (0.5f - 0.5f * std::cos(PI * u));
        const float yt = Yt(x), yb = Yb(x), wm = Wm(x), wt = Wt(x);
        const float sy = std::min(Ys(x), yt - 0.045f);
        const float crown = 0.04f, wsh = wm - 0.012f, wl = wm - 0.07f;
        const float gh = yt - sy;
        const float rTC = glm::mix(0.045f, 0.085f, glm::smoothstep(0.08f, 0.35f, gh));
        const float ysm = yb + 0.55f * (sy - yb);
        const std::vector<vec2> V = {
            {0.0f, yt}, {0.5f * wt, yt - 0.25f * crown}, {wt, yt - crown}, {wsh, sy},
            {wm, ysm}, {wl, yb}, {-wl, yb}, {-wm, ysm}, {-wsh, sy}, {-wt, yt - crown},
            {-0.5f * wt, yt - 0.25f * crown}
        };
        const std::vector<float> R = {0.0f, 0.0f, rTC, 0.035f, 0.0f, 0.08f, 0.08f, 0.0f, 0.035f, rTC, 0.0f};
        std::vector<vec2> ring;
        std::vector<int> mid;
        buildRing(V, R, K, ring, mid);
        N = static_cast<int>(ring.size());
        std::vector<float> cum(static_cast<size_t>(N), 0.0f);
        for (int j = 1; j < N; j++) {
            cum[static_cast<size_t>(j)] =
                cum[static_cast<size_t>(j - 1)] + glm::length(ring[static_cast<size_t>(j)] - ring[static_cast<size_t>(j - 1)]);
        }
        const float perim = cum[static_cast<size_t>(N - 1)] + glm::length(ring[0] - ring[static_cast<size_t>(N - 1)]);
        const float sTC = cum[static_cast<size_t>(mid[2])];
        const float sSH = cum[static_cast<size_t>(mid[3])];
        const float c = cap(x);
        for (int j = 0; j < N; j++) {
            const float sj = std::min(cum[static_cast<size_t>(j)], perim - cum[static_cast<size_t>(j)]);
            Vertex q{};
            q.p = vec3(x, ring[static_cast<size_t>(j)].y, ring[static_cast<size_t>(j)].x * c);
            q.n = vec3(0.0f, 1.0f, 0.0f);
            q.uv = vec2(sj - sTC, sSH - sj);
            q.mat = static_cast<float>(BODY);
            m.v.push_back(q);
        }
    }
    for (int s = 0; s < NS; s++) {
        for (int j = 0; j < N; j++) {
            const unsigned a = static_cast<unsigned>(s * N + j);
            const unsigned b = static_cast<unsigned>(s * N + (j + 1) % N);
            const unsigned d = static_cast<unsigned>((s + 1) * N + j);
            const unsigned c = static_cast<unsigned>((s + 1) * N + (j + 1) % N);
            m.i.insert(m.i.end(), {a, b, d, b, c, d});
        }
    }
    smoothNormals(m);
    return m;
}

Mesh buildWheel() {
    Mesh w;
    w.append(lathe({{0.196f, -0.086f}, {0.215f, -0.093f}, {0.250f, -0.0975f}, {0.280f, -0.090f},
                    {0.296f, -0.070f}, {0.300f, -0.045f}, {0.300f, 0.045f}, {0.296f, 0.070f},
                    {0.280f, 0.090f}, {0.250f, 0.0975f}, {0.215f, 0.093f}, {0.196f, 0.086f}}, 96, RUBBER));
    w.append(lathe({{0.196f, -0.088f}, {0.185f, -0.075f}, {0.180f, 0.0f}, {0.185f, 0.070f},
                    {0.192f, 0.086f}}, 64, ALLOY));
    w.append(lathe({{0.186f, 0.084f}, {0.150f, 0.075f}, {0.100f, 0.064f}, {0.062f, 0.057f},
                    {0.030f, 0.055f}, {0.0f, 0.058f}}, 120, SPOKE));
    w.append(lathe({{0.060f, 0.030f}, {0.145f, 0.030f}, {0.145f, 0.040f}, {0.060f, 0.040f}}, 64, BRAKE));
    return w;
}

Mesh buildLiner() {
    return lathe({{0.0f, -0.187f}, {0.345f, -0.187f}, {0.345f, 0.10f}}, 40, BLACK, -0.45f, PI + 0.45f);
}

std::array<WheelSite, 4> wheelSites() {
    return {{
        {vec3(AXLE_X, WHEEL_R, TRACK_Z), true, false},
        {vec3(AXLE_X, WHEEL_R, -TRACK_Z), true, true},
        {vec3(-AXLE_X, WHEEL_R, TRACK_Z), false, false},
        {vec3(-AXLE_X, WHEEL_R, -TRACK_Z), false, true},
    }};
}

Mesh buildCarBody() {
    Mesh all;
    all.append(buildBody());

    for (int ax = 0; ax < 2; ax++) {
        for (int sd = 0; sd < 2; sd++) {
            const float x = ax == 0 ? AXLE_X : -AXLE_X;
            const float zs = sd == 0 ? 1.0f : -1.0f;
            Mesh ln = buildLiner();
            const mat4 T = glm::translate(mat4(1.0f), vec3(x, WHEEL_R, TRACK_Z * zs)) *
                           glm::scale(mat4(1.0f), vec3(1.0f, 1.0f, zs)) *
                           glm::rotate(mat4(1.0f), 0.35f * static_cast<float>(ax * 2 + sd), vec3(0.0f, 0.0f, 1.0f));
            transform(ln, T);
            all.append(ln);
        }
    }

    auto put = [&](Mesh m, vec3 pos, float pitchDeg = 0.0f) {
        transform(m, glm::translate(mat4(1.0f), pos) *
                         glm::rotate(mat4(1.0f), glm::radians(pitchDeg), vec3(0.0f, 0.0f, 1.0f)));
        all.append(m);
    };

    for (int s = -1; s <= 1; s += 2) {
        put(superEllipsoid(vec3(0.045f, 0.065f, 0.105f), 0.7f, 0.8f, PAINT),
            vec3(0.74f, 1.0f, 0.955f * static_cast<float>(s)), 0.0f);
    }

    put(superEllipsoid(vec3(0.30f, 0.085f, 0.70f), 0.45f, 0.45f, CABIN), vec3(0.66f, 0.84f, 0.0f));
    for (int s = -1; s <= 1; s += 2) {
        const float z = 0.36f * static_cast<float>(s);
        put(superEllipsoid(vec3(0.23f, 0.07f, 0.21f), 0.35f, 0.35f, FABRIC), vec3(-0.12f, 0.50f, z));
        put(superEllipsoid(vec3(0.07f, 0.29f, 0.21f), 0.35f, 0.35f, FABRIC), vec3(-0.40f, 0.80f, z), 12.0f);
        put(superEllipsoid(vec3(0.05f, 0.09f, 0.11f), 0.5f, 0.5f, FABRIC), vec3(-0.47f, 1.16f, z), 8.0f);
    }
    put(superEllipsoid(vec3(0.22f, 0.07f, 0.62f), 0.35f, 0.35f, FABRIC), vec3(-0.98f, 0.50f, 0.0f));
    put(superEllipsoid(vec3(0.07f, 0.27f, 0.62f), 0.35f, 0.35f, FABRIC), vec3(-1.20f, 0.80f, 0.0f), 14.0f);

    {
        std::vector<vec2> prof;
        for (int k = 0; k <= 12; k++) {
            const float a = 2.0f * PI * static_cast<float>(k) / 12.0f;
            prof.push_back({0.17f + 0.018f * std::cos(a), 0.018f * std::sin(a)});
        }
        Mesh sw = lathe(prof, 36, BLACK);
        transform(sw, glm::translate(mat4(1.0f), vec3(0.46f, 0.90f, 0.36f)) *
                          glm::rotate(mat4(1.0f), glm::radians(-65.0f), vec3(0.0f, 0.0f, 1.0f)) *
                          glm::rotate(mat4(1.0f), glm::radians(90.0f), vec3(0.0f, 1.0f, 0.0f)));
        all.append(sw);
    }

    {
        const vec3 r(0.075f, 0.07f, 0.29f);
        Mesh sign = superEllipsoid(r, 0.20f, 0.22f, SIGN, 64, 32);
        for (auto& q : sign.v) {
            q.uv.x = (q.p.x >= 0.0f ? 0.5f - q.p.z / (2.0f * r.z) : 0.5f + q.p.z / (2.0f * r.z));
            q.uv.y = 0.5f + q.p.y / (2.0f * r.y);
        }
        put(sign, vec3(-0.18f, 1.575f, 0.0f));
        for (int s = -1; s <= 1; s += 2) {
            put(superEllipsoid(vec3(0.045f, 0.03f, 0.022f), 0.4f, 0.4f, BLACK),
                vec3(-0.18f, 1.49f, 0.22f * static_cast<float>(s)));
        }
        const int cols[3] = {BEACON_B, BEACON_A, BEACON_R};
        for (int k = 0; k < 3; k++) {
            put(superEllipsoid(vec3(0.034f, 0.036f, 0.034f), 0.8f, 0.8f, cols[k]),
                vec3(-0.18f, 1.655f, static_cast<float>(k - 1) * 0.15f));
        }
    }
    return all;
}

Mesh buildCar() {
    Mesh all = buildCarBody();
    for (int ax = 0; ax < 2; ax++) {
        for (int sd = 0; sd < 2; sd++) {
            const float x = ax == 0 ? AXLE_X : -AXLE_X;
            const float zs = sd == 0 ? 1.0f : -1.0f;
            Mesh w = buildWheel();
            const mat4 T = glm::translate(mat4(1.0f), vec3(x, WHEEL_R, TRACK_Z * zs)) *
                           glm::scale(mat4(1.0f), vec3(1.0f, 1.0f, zs)) *
                           glm::rotate(mat4(1.0f), 0.35f * static_cast<float>(ax * 2 + sd), vec3(0.0f, 0.0f, 1.0f));
            transform(w, T);
            all.append(w);
        }
    }
    return all;
}

const char* matName(int m) {
    static const char* names[] = {
        "body_glass_paint", "glass", "rubber", "alloy", "chrome", "black_plastic",
        "lamp_head", "lamp_tail", "cabin", "sign", "beacon_blue", "beacon_amber",
        "beacon_red", "brake", "fabric", "paint", "wheel_spokes"
    };
    return (m >= 0 && m <= 16) ? names[m] : "other";
}

bool writeOBJ(const Mesh& m, const char* path) {
    FILE* f = std::fopen(path, "w");
    if (!f) return false;
    std::fprintf(f, "# Toyota Vios XP90 driving-test car (procedural, lofted from cross-sections)\n");
    for (const auto& v : m.v) {
        std::fprintf(f, "v %.5f %.5f %.5f\n", v.p.x, v.p.y, v.p.z);
    }
    for (const auto& v : m.v) {
        std::fprintf(f, "vn %.4f %.4f %.4f\n", v.n.x, v.n.y, v.n.z);
    }
    for (int mat = 0; mat <= 16; mat++) {
        bool any = false;
        for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
            if (static_cast<int>(m.v[m.i[k]].mat + 0.5f) != mat) continue;
            if (!any) {
                std::fprintf(f, "usemtl %s\n", matName(mat));
                any = true;
            }
            std::fprintf(f, "f %u//%u %u//%u %u//%u\n",
                         m.i[k] + 1, m.i[k] + 1,
                         m.i[k + 1] + 1, m.i[k + 1] + 1,
                         m.i[k + 2] + 1, m.i[k + 2] + 1);
        }
    }
    std::fclose(f);
    return true;
}

} // namespace car
