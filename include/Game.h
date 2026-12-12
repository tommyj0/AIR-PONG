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
  int width;
  int height;
} PlayerConfig;


typedef struct
{
  WindowConfig windowConfig;
  PlayerConfig playerConfig;
} Config;

////////////////////////////////////////////////////////////
/// \brief main game loop
/// 
////////////////////////////////////////////////////////////
void g_Run();
