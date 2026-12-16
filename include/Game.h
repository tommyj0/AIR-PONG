#pragma once
#include "SFML/Graphics.h"

#include "stdint.h"

typedef struct
{
  int width;
  int height;
} WindowConfig;

typedef struct
{
  int chunk_size;  // side length of one map tile in pixels
} MapConfig;

typedef struct
{
  float speed;          // pixels per frame
  float angular_speed;  // degrees per frame
} PlayerConfig;

typedef struct
{
  int horizontal_resolution;  // number of rays, 1..window width/2
  float fov;                  // field of view in degrees, (0, 180)
} RaycasterConfig;

typedef struct
{
  WindowConfig windowConfig;
  MapConfig mapConfig;
  PlayerConfig playerConfig;
  RaycasterConfig raycasterConfig;
} Config;

////////////////////////////////////////////////////////////
/// \brief main game loop
/// 
////////////////////////////////////////////////////////////
void g_Run();
