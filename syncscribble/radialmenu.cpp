#include "radialmenu.h"
#include "scribblemode.h"
#include "usvg/svgpainter.h"
#include "ulib/painter.h"
#include "ulib/path2d.h"
#include <cmath>

RadialMenu::RadialMenu(const std::vector<RadialMenuItem>& items)
  : Widget(new SvgCustomNode), items(items)
{
  setVisible(false);
  layoutItems();
}

void RadialMenu::layoutItems()
{
  itemPositions.clear();
  int n = items.size();
  for(int i = 0; i < n; i++) {
    real angle = -M_PI/2 + (2*M_PI*i)/n;
    itemPositions.push_back(Point(radius * cos(angle), radius * sin(angle)));
  }
}

Rect RadialMenu::bounds(SvgPainter* svgp) const
{
  real r = radius + itemRadius + 10;
  return Rect::centerwh(Point(0, 0), 2*r, 2*r);
}

int RadialMenu::hitTest(Point pos) const
{
  for(int i = 0; i < (int)items.size(); i++) {
    if(pos.dist(itemPositions[i]) <= itemRadius)
      return i;
  }
  return -1;
}

void RadialMenu::showAt(Point pos, SvgGui* g)
{
  gui = g;
  center = pos;
  highlightedIdx = -1;
  active = true;
  setVisible(true);
  node->invalidate(true);
}

void RadialMenu::hide()
{
  active = false;
  highlightedIdx = -1;
  setVisible(false);
  if(gui)
    node->invalidate(true);
}

bool RadialMenu::handleFingerDown(SvgGui* g, Point pos)
{
  if(!active) return false;
  gui = g;
  Point local = pos - center;
  highlightedIdx = hitTest(local);
  node->invalidate(true);
  return true;
}

bool RadialMenu::handleFingerMotion(SvgGui* g, Point pos)
{
  if(!active) return false;
  gui = g;
  Point local = pos - center;
  int newIdx = hitTest(local);
  if(newIdx != highlightedIdx) {
    highlightedIdx = newIdx;
    node->invalidate(true);
  }
  return true;
}

bool RadialMenu::handleFingerUp(SvgGui* g, Point pos)
{
  if(!active) return false;
  int result = highlightedIdx;
  hide();
  return result >= 0;
}

int RadialMenu::selectedMode() const
{
  if(highlightedIdx >= 0 && highlightedIdx < (int)items.size())
    return items[highlightedIdx].mode;
  return -1;
}

int RadialMenu::selectedCommand() const
{
  if(highlightedIdx >= 0 && highlightedIdx < (int)items.size())
    return items[highlightedIdx].command;
  return 0;
}

void RadialMenu::draw(SvgPainter* svgp) const
{
  if(!active) return;

  Painter* p = svgp->p;
  p->save();
  p->translate(center.x, center.y);

  // Draw semi-transparent background circle
  p->setStrokeBrush(Color::NONE);
  p->setFillBrush(Color(20, 22, 28, 120));
  p->drawPath(Path2D().addEllipse(0, 0, radius + itemRadius + 10, radius + itemRadius + 10));

  // Draw items
  for(int i = 0; i < (int)items.size(); i++) {
    Point pos = itemPositions[i];
    bool highlighted = (i == highlightedIdx);

    // Item background circle
    if(highlighted)
      p->setFillBrush(Color(74, 144, 217, 230));
    else
      p->setFillBrush(Color(60, 64, 72, 200));
    p->setStroke(Brush(Color(80, 84, 94, 180)), 2);
    p->drawPath(Path2D().addEllipse(pos.x, pos.y, itemRadius, itemRadius));

    // Draw a simple icon shape
    Color iconColor = highlighted ? Color::WHITE : Color(200, 200, 200, 200);
    p->setFillBrush(Color::NONE);
    p->setStroke(Brush(iconColor), 2.5);

    if(items[i].command == ID_UNDO) {
      real iconSize = itemRadius * 1.25;
      SvgUse icon(Rect::centerwh(pos, iconSize, iconSize), "",
          SvgGui::useFile("icons/ic_menu_undo.svg"));
      icon.setAttribute("fill", highlighted ? "#FFFFFF" : "#C8C8C8");
      SvgPainter(p).drawNode(&icon);
    }
    else switch(items[i].mode) {
    case 13: { // MODE_ERASE - draw an X
      real s = itemRadius * 0.35;
      Path2D icon;
      icon.moveTo(pos.x - s, pos.y - s);
      icon.lineTo(pos.x + s, pos.y + s);
      icon.moveTo(pos.x + s, pos.y - s);
      icon.lineTo(pos.x - s, pos.y + s);
      p->drawPath(icon);
      break;
    }
    case 17: { // MODE_SELECT - draw a rectangle
      real s = itemRadius * 0.35;
      real hs = s * 0.8;
      Path2D icon;
      icon.moveTo(pos.x - hs, pos.y - hs);
      icon.lineTo(pos.x + hs, pos.y - hs);
      icon.lineTo(pos.x + hs, pos.y + hs);
      icon.lineTo(pos.x - hs, pos.y + hs);
      icon.lineTo(pos.x - hs, pos.y - hs);
      p->drawPath(icon);
      break;
    }
    case 24: { // MODE_INSSPACE - draw two horizontal arrows
      real s = itemRadius * 0.35;
      real hw = s;
      real gap = s * 0.4;
      Path2D icon;
      icon.moveTo(pos.x - hw, pos.y - gap);
      icon.lineTo(pos.x + hw, pos.y - gap);
      icon.moveTo(pos.x - hw, pos.y - gap);
      icon.lineTo(pos.x - hw + 5, pos.y - gap - 4);
      icon.moveTo(pos.x - hw, pos.y - gap);
      icon.lineTo(pos.x - hw + 5, pos.y - gap + 4);
      icon.moveTo(pos.x + hw, pos.y - gap);
      icon.lineTo(pos.x + hw - 5, pos.y - gap - 4);
      icon.moveTo(pos.x + hw, pos.y - gap);
      icon.lineTo(pos.x + hw - 5, pos.y - gap + 4);
      icon.moveTo(pos.x - hw, pos.y + gap);
      icon.lineTo(pos.x + hw, pos.y + gap);
      icon.moveTo(pos.x - hw, pos.y + gap);
      icon.lineTo(pos.x - hw + 5, pos.y + gap - 4);
      icon.moveTo(pos.x - hw, pos.y + gap);
      icon.lineTo(pos.x - hw + 5, pos.y + gap + 4);
      icon.moveTo(pos.x + hw, pos.y + gap);
      icon.lineTo(pos.x + hw - 5, pos.y + gap - 4);
      icon.moveTo(pos.x + hw, pos.y + gap);
      icon.lineTo(pos.x + hw - 5, pos.y + gap + 4);
      p->drawPath(icon);
      break;
    }
    case 28: { // MODE_BOOKMARK - draw a bookmark shape
      real s = itemRadius * 0.35;
      real bw = s * 0.7;
      real bh = s * 1.1;
      Path2D icon;
      icon.moveTo(pos.x - bw, pos.y - bh);
      icon.lineTo(pos.x + bw, pos.y - bh);
      icon.lineTo(pos.x + bw, pos.y + bh);
      icon.lineTo(pos.x, pos.y + bh * 0.5);
      icon.lineTo(pos.x - bw, pos.y + bh);
      icon.lineTo(pos.x - bw, pos.y - bh);
      p->setFillBrush(highlighted ? Color::WHITE : Color(200, 200, 200, 200));
      p->drawPath(icon);
      break;
    }
    }
  }

  // Draw center dot
  p->setFillBrush(Color(120, 124, 134, 180));
  p->setStrokeBrush(Color::NONE);
  p->drawPath(Path2D().addEllipse(0, 0, 6, 6));

  p->restore();
}
