#include "spectral/line_generator.h"
#include "spectral/common.h"
#include <cmath>
#include <random>

namespace spectral {

void LineGenerator::initSine() {
    points.clear();
    points.reserve(65);
    for (int i = 0; i <= 64; ++i) {
        float x = static_cast<float>(i) / 64.0f;
        float y = std::sin(x * 2.0f * 3.14159265f);
        points.push_back({x, y});
    }
}

void LineGenerator::initTriangle() {
    points = {{0, 0}, {0.5f, 1}, {1, 0}};
}

void LineGenerator::initSaw() {
    points = {{0, -1}, {1, 1}};
}

void LineGenerator::initSquare() {
    points = {{0, 1}, {0.5f, 1}, {0.5f, -1}, {1, -1}};
}

void LineGenerator::initRandom(int seed) {
    points.clear();
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    points.push_back({0, 0});
    for (int i = 1; i < 32; ++i) {
        float x = static_cast<float>(i) / 31.0f;
        points.push_back({x, dist(rng)});
    }
    points.push_back({1, 0});
    std::sort(points.begin(), points.end(),
              [](const LinePoint& a, const LinePoint& b) { return a.x < b.x; });
}

float LineGenerator::getValue(float x) const {
    if (points.empty()) return 0.0f;
    if (x <= points.front().x) return points.front().y;
    if (x >= points.back().x) return points.back().y;

    int lo = 0, hi = static_cast<int>(points.size()) - 1;
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        if (points[mid].x <= x) lo = mid;
        else hi = mid - 1;
    }

    const LinePoint& a = points[lo];
    const LinePoint& b = points[lo + 1];
    float t = (x - a.x) / (b.x - a.x);
    return a.y + t * (b.y - a.y);
}

std::vector<std::pair<float, float>> LineGenerator::serialize() const {
    std::vector<std::pair<float, float>> out;
    out.reserve(points.size());
    for (const auto& p : points) out.emplace_back(p.x, p.y);
    return out;
}

} // namespace spectral