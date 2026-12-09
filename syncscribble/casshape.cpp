#include "casshape.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

const std::size_t kMinPoints = 12;
const std::size_t kMinLoopSeparation = 8;
const double kMinSize = 40.0;
const double kMinArm = 30.0;
const std::size_t kMaxSamples = 512;

double distance(const CasPoint& a, const CasPoint& b) {
  double dx = a.x - b.x;
  double dy = a.y - b.y;
  return std::sqrt(dx * dx + dy * dy);
}

double pathLength(const std::vector<CasPoint>& points, std::size_t from, std::size_t to) {
  double length = 0;
  for (std::size_t i = from + 1; i <= to && i < points.size(); ++i)
    length += distance(points[i - 1], points[i]);
  return length;
}

std::vector<CasPoint> resample(const std::vector<CasPoint>& input) {
  if (input.size() <= kMaxSamples)
    return input;
  std::vector<CasPoint> output;
  output.reserve(kMaxSamples);
  double step = double(input.size() - 1) / double(kMaxSamples - 1);
  for (std::size_t i = 0; i < kMaxSamples; ++i) {
    std::size_t index = static_cast<std::size_t>(std::llround(i * step));
    output.push_back(input[index]);
  }
  return output;
}

} // namespace

CasShapeResult recognizeCasShape(const std::vector<CasPoint>& rawStroke) {
  CasShapeResult result;
  std::vector<CasPoint> stroke = resample(rawStroke);
  const std::size_t count = stroke.size();
  if (count < kMinPoints)
    return result;

  double left = stroke[0].x, right = stroke[0].x;
  double top = stroke[0].y, bottom = stroke[0].y;
  for (const CasPoint& point : stroke) {
    left = std::min(left, point.x);
    right = std::max(right, point.x);
    top = std::min(top, point.y);
    bottom = std::max(bottom, point.y);
  }
  const double width = right - left;
  const double height = bottom - top;
  if (width < kMinSize || height < kMinSize)
    return result;

  const double maxDim = std::max(width, height);
  const double loopTolerance = std::max(6.0, 0.07 * maxDim);

  // Find the loop closure: two points close in space whose along-stroke path is
  // much longer (a loop rather than a slowly drawn line).
  bool found = false;
  std::size_t loopStart = 0, loopEnd = 0;
  double bestClosure = std::numeric_limits<double>::max();
  for (std::size_t i = 0; i < count; ++i) {
    for (std::size_t j = i + kMinLoopSeparation; j < count; ++j) {
      double closure = distance(stroke[i], stroke[j]);
      if (closure > loopTolerance)
        continue;
      double loopPath = pathLength(stroke, i, j);
      if (loopPath < 4.0 * closure || loopPath < 2.0 * loopTolerance)
        continue;
      if (i < 3 || count - 1 - j < 3)
        continue;
      if (closure < bestClosure) {
        bestClosure = closure;
        loopStart = i;
        loopEnd = j;
        found = true;
      }
    }
  }
  if (!found)
    return result;

  const double armLengthA = pathLength(stroke, 0, loopStart);
  const double armLengthB = pathLength(stroke, loopEnd, count - 1);
  if (armLengthA < kMinArm || armLengthB < kMinArm)
    return result;

  CasPoint corner;
  corner.x = (stroke[loopStart].x + stroke[loopEnd].x) * 0.5;
  corner.y = (stroke[loopStart].y + stroke[loopEnd].y) * 0.5;

  double loopRadius = 0;
  for (std::size_t k = loopStart; k <= loopEnd; ++k)
    loopRadius = std::max(loopRadius, distance(stroke[k], corner));
  if (loopRadius > 0.45 * std::min(armLengthA, armLengthB))
    return result;

  const CasPoint farA = stroke[0];
  const CasPoint farB = stroke[count - 1];
  double ax = farA.x - corner.x, ay = farA.y - corner.y;
  double bx = farB.x - corner.x, by = farB.y - corner.y;
  const double lengthA = std::sqrt(ax * ax + ay * ay);
  const double lengthB = std::sqrt(bx * bx + by * by);
  if (lengthA < kMinArm || lengthB < kMinArm)
    return result;
  ax /= lengthA; ay /= lengthA;
  bx /= lengthB; by /= lengthB;

  // The arms must be roughly perpendicular.
  if (std::fabs(ax * bx + ay * by) > 0.4)
    return result;

  // Exactly one horizontal arm and one vertical arm.
  const bool aIsHorizontal = std::fabs(ax) >= std::fabs(ay);
  const bool bIsHorizontal = std::fabs(bx) >= std::fabs(by);
  if (aIsHorizontal == bIsHorizontal)
    return result;

  double horizontalX, horizontalY, verticalX, verticalY;
  if (aIsHorizontal) {
    horizontalX = ax; horizontalY = ay;
    verticalX = bx; verticalY = by;
  } else {
    horizontalX = bx; horizontalY = by;
    verticalX = ax; verticalY = ay;
  }
  // The horizontal arm extends right; the vertical arm extends down (screen y+).
  if (horizontalX < 0.6 || std::fabs(horizontalY) > 0.6)
    return result;
  if (verticalY < 0.6 || std::fabs(verticalX) > 0.6)
    return result;

  // The loop/corner sits near the top-left of the region.
  if (corner.x - left > 0.35 * width || corner.y - top > 0.35 * height)
    return result;

  // Line positions near the junction, derived from the arm points so cells can
  // align to the drawn strokes rather than the loop centre.
  auto averageCoord = [&](std::size_t from, std::size_t to, bool useX) {
    double sum = 0;
    std::size_t used = 0;
    for (std::size_t k = from; k <= to && k < count; ++k) {
      sum += useX ? stroke[k].x : stroke[k].y;
      ++used;
    }
    return used ? sum / double(used) : 0.0;
  };
  const std::size_t tailFrom = loopStart > 20 ? loopStart - 20 : 0;
  const std::size_t headTo = std::min(count - 1, loopEnd + 20);
  const double lineVerticalX = aIsHorizontal ? averageCoord(loopEnd, headTo, true)
                                            : averageCoord(tailFrom, loopStart, true);
  const double lineHorizontalY = aIsHorizontal ? averageCoord(tailFrom, loopStart, false)
                                              : averageCoord(loopEnd, headTo, false);

  result.matched = true;
  result.left = left;
  result.top = top;
  result.right = right;
  result.bottom = bottom;
  result.cornerX = corner.x;
  result.cornerY = corner.y;
  result.lineX = lineVerticalX;
  result.lineY = lineHorizontalY;
  return result;
}