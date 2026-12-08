#include "casshape.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

static int failures = 0;
static const double kPi = 3.14159265358979323846;

static void appendLine(std::vector<CasPoint>& out, CasPoint from, CasPoint to, int steps) {
  for (int i = 0; i <= steps; ++i) {
    double t = double(i) / double(steps);
    CasPoint point;
    point.x = from.x + (to.x - from.x) * t;
    point.y = from.y + (to.y - from.y) * t;
    out.push_back(point);
  }
}

static void appendCircle(std::vector<CasPoint>& out, CasPoint center, double radius, int steps) {
  for (int i = 0; i <= steps; ++i) {
    double angle = 2.0 * kPi * double(i) / double(steps);
    CasPoint point;
    point.x = center.x + radius * std::cos(angle);
    point.y = center.y + radius * std::sin(angle);
    out.push_back(point);
  }
}

static std::vector<CasPoint> positiveHorizontalFirst() {
  std::vector<CasPoint> points;
  appendLine(points, CasPoint{120, 20}, CasPoint{27, 20}, 30);
  appendCircle(points, CasPoint{20, 20}, 7, 24);
  appendLine(points, CasPoint{27, 20}, CasPoint{20, 27}, 4);
  appendLine(points, CasPoint{20, 27}, CasPoint{20, 120}, 30);
  return points;
}

static std::vector<CasPoint> rotated(const std::vector<CasPoint>& input, double degrees) {
  const double cx = 70.0, cy = 70.0;
  double radians = degrees * kPi / 180.0;
  double c = std::cos(radians), s = std::sin(radians);
  std::vector<CasPoint> output;
  output.reserve(input.size());
  for (const CasPoint& point : input) {
    CasPoint next;
    next.x = cx + (point.x - cx) * c - (point.y - cy) * s;
    next.y = cy + (point.x - cx) * s + (point.y - cy) * c;
    output.push_back(next);
  }
  return output;
}

static std::vector<CasPoint> jittered(std::vector<CasPoint> input, double amplitude) {
  for (std::size_t i = 0; i < input.size(); ++i) {
    input[i].x += amplitude * std::sin(double(i) * 12.9898);
    input[i].y += amplitude * std::cos(double(i) * 78.233);
  }
  return input;
}

static void expectMatch(const char* name, const std::vector<CasPoint>& points) {
  CasShapeResult result = recognizeCasShape(points);
  if (result.matched) {
    std::cout << "PASS match " << name << " bbox=[" << result.left << "," << result.top
              << "," << result.right << "," << result.bottom << "] corner=("
              << result.cornerX << "," << result.cornerY << ")\n";
    return;
  }
  ++failures;
  std::cout << "FAIL match " << name << " (rejected)\n";
}

static void expectReject(const char* name, const std::vector<CasPoint>& points) {
  CasShapeResult result = recognizeCasShape(points);
  if (!result.matched) {
    std::cout << "PASS reject " << name << "\n";
    return;
  }
  ++failures;
  std::cout << "FAIL reject " << name << " (accepted)\n";
}

int main() {
  std::vector<CasPoint> positive = positiveHorizontalFirst();
  expectMatch("positive/horizontal-first", positive);

  std::vector<CasPoint> reversed(positive.rbegin(), positive.rend());
  expectMatch("positive/vertical-first", reversed);

  expectMatch("positive/rotated-8", rotated(positive, 8.0));
  expectMatch("positive/jittered", jittered(positive, 1.0));

  std::vector<CasPoint> lshape;
  appendLine(lshape, CasPoint{120, 20}, CasPoint{20, 20}, 30);
  appendLine(lshape, CasPoint{20, 20}, CasPoint{20, 120}, 30);
  expectReject("negative/L", lshape);

  std::vector<CasPoint> gamma = lshape;
  std::reverse(gamma.begin(), gamma.end());
  expectReject("negative/gamma", gamma);

  std::vector<CasPoint> seven;
  appendLine(seven, CasPoint{20, 20}, CasPoint{120, 20}, 30);
  appendLine(seven, CasPoint{120, 20}, CasPoint{60, 120}, 30);
  expectReject("negative/seven", seven);

  std::vector<CasPoint> square;
  appendLine(square, CasPoint{20, 20}, CasPoint{120, 20}, 25);
  appendLine(square, CasPoint{120, 20}, CasPoint{120, 120}, 25);
  appendLine(square, CasPoint{120, 120}, CasPoint{20, 120}, 25);
  appendLine(square, CasPoint{20, 120}, CasPoint{20, 20}, 25);
  expectReject("negative/square", square);

  std::vector<CasPoint> circle;
  appendCircle(circle, CasPoint{70, 70}, 30, 48);
  expectReject("negative/circle", circle);

  std::vector<CasPoint> scribble;
  for (int x = 0; x <= 140; ++x)
    scribble.push_back(CasPoint{double(x), 70.0 + 20.0 * std::sin(double(x) / 5.0)});
  expectReject("negative/scribble", scribble);

  std::vector<CasPoint> shortLine;
  appendLine(shortLine, CasPoint{20, 20}, CasPoint{25, 20}, 6);
  expectReject("negative/short", shortLine);

  if (failures == 0) {
    std::cout << "ALL CAS-SHAPE SELF-TESTS PASSED\n";
    return 0;
  }
  std::cout << failures << " CAS-SHAPE SELF-TEST(S) FAILED\n";
  return 1;
}