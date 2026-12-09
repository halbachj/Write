#pragma once

#include <vector>

struct CasPoint {
  double x = 0;
  double y = 0;
};

struct CasShapeResult {
  bool matched = false;
  double left = 0;
  double top = 0;
  double right = 0;
  double bottom = 0;
  double cornerX = 0;
  double cornerY = 0;
  double lineX = 0;  // vertical arm x near the junction
  double lineY = 0;  // horizontal arm y near the junction
};

// Recognizes the one-stroke CAS shape: a loop at the corner of an upside-down L
// (horizontal to the right, vertical down). Screen coordinates (y grows down).
CasShapeResult recognizeCasShape(const std::vector<CasPoint>& stroke);