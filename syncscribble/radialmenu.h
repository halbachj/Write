#pragma once

#include "ugui/svggui.h"
#include <vector>

struct RadialMenuItem {
  int mode;
  int command;
  const char* title;
  const char* iconRes;  // resource path like ":/icons/ic_menu_erase.svg"
};

class RadialMenu : public Widget {
public:
  RadialMenu(const std::vector<RadialMenuItem>& items);

  void draw(SvgPainter* svgp) const override;
  Rect bounds(SvgPainter* svgp) const override;

  void showAt(Point pos, SvgGui* g);
  void hide();

  bool handleFingerDown(SvgGui* gui, Point pos);
  bool handleFingerMotion(SvgGui* gui, Point pos);
  bool handleFingerUp(SvgGui* gui, Point pos);

  bool isActive() const { return active; }
  int selectedMode() const;
  int selectedCommand() const;
  Point getCenter() const { return center; }

private:
  void layoutItems();
  int hitTest(Point pos) const;

  std::vector<RadialMenuItem> items;
  std::vector<Point> itemPositions;
  int highlightedIdx = -1;
  Point center;
  real radius = 110;
  real itemRadius = 36;
  bool active = false;
  SvgGui* gui = nullptr;
};
