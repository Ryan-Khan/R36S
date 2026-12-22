#pragma once

#include <vector>

#include "types.h"

namespace ryan {

// Pure geometry helper (tested under ASan/UBSan on host without SDL!)
struct RoundVert {
    float x, y;
    float u, v;
};

void buildRoundedPerimeter(Rect r, float radius, bool roundTop, bool roundBot, int segs,
                           std::vector<RoundVert>& out);

// Unit outward vertex normals for clockwise screen-space perimeters (zero NaNs on pill seams).
void computeOutwardNormals(const std::vector<RoundVert>& perim, std::vector<RoundVert>& outNormals);

}  // namespace ryan
