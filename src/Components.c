#include "Components.h"

#include "Utils.h"

CScore * com_CreateScore(int initVal)
{
  CScore * score = safe_malloc(sizeof(CScore));
  score->score = initVal;

  return score;
}

CInput * com_CreateInput()
{
  CInput * input = safe_malloc(sizeof(CInput));
  *input = (CInput){.canJump = true, .canShoot = true};

  return input;
}

CTransform * com_CreateTransform(Vec2 pos, Vec2 vel, float angle)
{
  CTransform * transform = safe_malloc(sizeof(CTransform));
  // prevpos starts at pos so a collision on the first frame can't snap to (0, 0)
  *transform =
      (CTransform){.pos = pos, .prevpos = pos, .vel = vel, .angle = angle};

  return transform;
}

CShape * com_CreateRectangle(Vec2 pos, float width, float height,
                             sfColor FillColor)
{
  CShape * shape = safe_malloc(sizeof(CShape));
  sfRectangleShape * rect = sfRectangleShape_create();
  sfRectangleShape_setPosition(rect, (sfVector2f){pos.x, pos.y});
  sfRectangleShape_setSize(rect, (sfVector2f){width, height});
  // position and rotate around the centre, matching CTransform.pos
  sfRectangleShape_setOrigin(rect, (sfVector2f){width / 2, height / 2});
  sfRectangleShape_setFillColor(rect, FillColor);
  *shape = (CShape){.shape = (sfShape *)rect, .rect = rect};

  return shape;
}

CShape * com_CreateCircle(Vec2 pos, float radius, int points, sfColor FillColor,
                          float thickness, sfColor OutColor)
{
  CShape * shape = safe_malloc(sizeof(CShape));
  sfCircleShape * circ = sfCircleShape_create();
  sfCircleShape_setPosition(circ, (sfVector2f){pos.x, pos.y});
  sfCircleShape_setRadius(circ, radius);
  // position and rotate around the centre, matching CTransform.pos
  sfCircleShape_setOrigin(circ, (sfVector2f){radius, radius});
  sfCircleShape_setFillColor(circ, FillColor);
  sfCircleShape_setPointCount(circ, points);
  sfCircleShape_setOutlineThickness(circ, thickness);
  sfCircleShape_setOutlineColor(circ, OutColor);
  *shape = (CShape){.shape = (sfShape *)circ, .circle = circ};

  return shape;
}

CBoundingBox * com_CreateBounding(Vec2 size)
{
  CBoundingBox * bounds = safe_malloc(sizeof(CBoundingBox));
  *bounds = (CBoundingBox){.size = size};
  bounds->size = size;

  return bounds;
}
