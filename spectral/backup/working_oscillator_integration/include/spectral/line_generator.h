#pragma once

#include <vector>
#include <algorithm>

namespace spectral {

struct LinePoint {
    float x = 0.0f;
    float y = 0.0f;
};

class LineGenerator {
public:
    LineGenerator() = default;

    std::vector<LinePoint> points;

    void initSine();
    void initTriangle();
    void initSaw();
    void initSquare();
    void initRandom(int seed = 0);

    void loadFromPoints(const std::vector<LinePoint>& pts) { points = pts; }

    float getValue(float x) const;

    std::vector<std::pair<float, float>> serialize() const;
};

} // namespace spectral