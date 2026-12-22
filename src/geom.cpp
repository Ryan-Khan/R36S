#include "geom.h"

#include <algorithm>
#include <cmath>

namespace ryan {

namespace {
constexpr float kPi = 3.14159265358979323846f;
}

void buildRoundedPerimeter(Rect r, float radius, bool roundTop, bool roundBot, int segs,
                           std::vector<RoundVert>& out) {
    out.clear();
    if (r.w <= 0.f || r.h <= 0.f) return;
    float rad = std::clamp(radius, 0.f, std::min(r.w, r.h) * 0.5f);
    segs = std::clamp(segs, 2, 16);

    auto addPt = [&](float x, float y) {
        if (!out.empty()) {
            float dx = x - out.back().x, dy = y - out.back().y;
            if (dx * dx + dy * dy < 1e-5f) return;
        }
        float u = std::clamp((x - r.x) / r.w, 0.f, 1.f);
        float v = std::clamp((y - r.y) / r.h, 0.f, 1.f);
        out.push_back({x, y, u, v});
    };
    auto arc = [&](float cx, float cy, float a0, float a1, float cr) {
        if (cr <= 0.25f) {
            addPt(cx, cy);
            return;
        }
        for (int i = 0; i <= segs; ++i) {
            float a = a0 + (a1 - a0) * (float(i) / float(segs));
            addPt(cx + std::cos(a) * cr, cy + std::sin(a) * cr);
        }
    };

    float rt = roundTop ? rad : 0.f;
    float rb = roundBot ? rad : 0.f;
    arc(r.x + r.w - rt, r.y + rt, -kPi * 0.5f, 0.f, rt);
    arc(r.x + r.w - rb, r.y + r.h - rb, 0.f, kPi * 0.5f, rb);
    arc(r.x + rb, r.y + r.h - rb, kPi * 0.5f, kPi, rb);
    arc(r.x + rt, r.y + rt, kPi, kPi * 1.5f, rt);
    if (out.size() >= 2) {
        float dx = out.front().x - out.back().x, dy = out.front().y - out.back().y;
        if (dx * dx + dy * dy < 1e-5f) out.pop_back();
    }
}

void computeOutwardNormals(const std::vector<RoundVert>& perim, std::vector<RoundVert>& outNormals) {
    outNormals.clear();
    int n = int(perim.size());
    if (n < 3) return;
    outNormals.resize(size_t(n), {0.f, 0.f, 0.f, 0.f});
    auto edgeNormal = [&](int a, int b, float& nx, float& ny) -> bool {
        float dx = perim[b].x - perim[a].x;
        float dy = perim[b].y - perim[a].y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1e-5f) return false;
        // Clockwise in screen space (+x right, +y down): outward normal is (dy, -dx)/len.
        nx = dy / len;
        ny = -dx / len;
        return true;
    };
    for (int i = 0; i < n; ++i) {
        float px = 0.f, py = 0.f, qx = 0.f, qy = 0.f;
        bool okP = edgeNormal((i + n - 1) % n, i, px, py);
        bool okQ = edgeNormal(i, (i + 1) % n, qx, qy);
        float sx = (okP ? px : 0.f) + (okQ ? qx : 0.f);
        float sy = (okP ? py : 0.f) + (okQ ? qy : 0.f);
        float len = std::sqrt(sx * sx + sy * sy);
        if (len > 1e-5f) {
            outNormals[i] = {sx / len, sy / len, 0.f, 0.f};
        } else if (okQ) {
            outNormals[i] = {qx, qy, 0.f, 0.f};
        } else if (okP) {
            outNormals[i] = {px, py, 0.f, 0.f};
        }
    }
}

}  // namespace ryan
