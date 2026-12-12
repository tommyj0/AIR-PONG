#include "Game.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>

#include "EntityManager.h"
#include "Physics.h"
#include "SFML/Graphics/Text.h"
#include "SFML/System/Vector2.h"
#include "ini.h"

static sfRenderWindow * m_window;
static size_t m_currentFrame = 0;
static bool m_running = true;
static bool m_paused = false;
static Entity *m_player, *m_player2;
static const float width = 800, height = 400;
static sfText *fps_counter, *score1, *paused_text;
static sfFont * font;

unsigned char raycaster_map[8] = {
  0b11111111,
  0b11010111,
  0b11000101,
  0b10000001,
  0b11000001,
  0b10001001,
  0b10001001,
  0b11111111,
};


__attribute__((unused)) static sfColor m_white = {255, 255, 255, 255};
__attribute__((unused)) static sfColor m_black = {0, 0, 0, 255};
__attribute__((unused)) static sfColor m_red = {255, 0, 0, 255};
__attribute__((unused)) static sfColor m_green = {0, 255, 0, 255};
__attribute__((unused)) static sfColor m_blue = {0, 0, 255, 255};
__attribute__((unused)) static sfColor m_dgrey = {50, 50, 50, 255};

static Config m_config;

static void Render();
static void Destroy();
static void spawnPlayer();
static void spawnMap();
static void Movement();
static void UserInput();
static void Init();
static void Collision();
static int ReadConfig();
static void UpdateText();
static void setPaused(bool paused);

void g_Run()
{
  Init();
  printf("Starting game loop...\n");
  while (m_running) {
    printf("Frame: %zu\n", m_currentFrame);
    Collision();
    Render();
    printf("Rendering done\n");
    printf("Collision done\n");
    UserInput();
    printf("User input done\n");
    UpdateText();
    printf("Text update done\n");
    if (!m_paused) {
      Movement();
      printf("Movement done\n");
    }
    m_currentFrame++;
  }
  Destroy();
  printf("Game loop exited\n");
}

static void Init()
{
  ReadConfig();
  sfVideoMode mode = {m_config.windowConfig.width, m_config.windowConfig.height,
                      32};
  m_window = sfRenderWindow_create(mode, "AIR PONG", sfDefaultStyle, NULL);
  font = sfFont_createFromFile("./res/Roboto-Regular.ttf");
  fps_counter = sfText_create();
  paused_text = sfText_create();
  score1 = sfText_create();

  sfText_setFont(fps_counter, font);
  sfText_setFont(paused_text, font);
  sfText_setFont(score1, font);
  sfText_setCharacterSize(paused_text, 120);
  sfText_setPosition(
      fps_counter,
      (sfVector2f){width - 200, height - sfText_getCharacterSize(fps_counter)});
  sfText_setPosition(paused_text, (sfVector2f){width / 2, height / 2});
  sfText_setPosition(score1, (sfVector2f){width / 2 - 50, height / 2 - 50});
  sfRenderWindow_setFramerateLimit(m_window, 60);
  spawnPlayer();
  spawnMap();
  em_Update();
}

static int INIHandler(__attribute__((unused)) void * user, const char * section,
                      const char * name, const char * value)
{
#define MATCH_S(s) strcmp(section, s) == 0
#define MATCH_N(n) strcmp(name, n) == 0

  if (MATCH_S("window")) {
    if (MATCH_N("height")) {
      m_config.windowConfig.height = atoi(value);
    } else if (MATCH_N("width")) {
      m_config.windowConfig.width = atoi(value);
    }
  } else if (MATCH_S("player")) {
    if (MATCH_N("height")) {
      m_config.playerConfig.height = atoi(value);
    } else if (MATCH_N("width")) {
      m_config.playerConfig.width = atoi(value);
    }
  } else {
    return 0;
  }
  return 1;
}

static int ReadConfig()
{
  if (ini_parse("config.ini", INIHandler, NULL) < 0) {
    perror("Can't load 'config.ini'");
    return 1;
  }

  printf(
      "Config loaded from 'test.ini':\nWindow: width=%d, height=%d\nplayer: "
      "width=%d, height=%d\n",
      m_config.windowConfig.width, m_config.windowConfig.height,
      m_config.playerConfig.width, m_config.playerConfig.height);
  return 0;
}

static void UpdateText()
{
  char counter[32];
  char buf[4];
  clock_t curr;
  static clock_t last = 0;
  float fps = 0;
  if (m_currentFrame % 60 == 0) {
    curr = clock();
    fps = 60.f / (curr - last);
    fps *= 1e3;
    last = curr;
    snprintf(counter, sizeof(counter), "FPS: %.0f", fps);
    sfText_setString(fps_counter, counter);
  }
  snprintf(buf, sizeof(buf), "%d", m_player->cScore->score);
  sfText_setString(score1, buf);
  if (m_paused) {
    sfText_setString(paused_text, "PAUSED");
  } else {
    sfText_setString(paused_text, "");
  }
}

static void setPaused(bool paused)
{
  m_paused = paused;
}

static void spawnMap()
{
  assert(sizeof(raycaster_map) / sizeof(raycaster_map[0]) == 8);
  assert(m_config.windowConfig.width == 2*m_config.windowConfig.height);
  const int chunkSize = m_config.windowConfig.height / 8;
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 8; ++x) {
      if ((raycaster_map[y] >> (7 - x)) & 1) {
        Entity * e = em_Add(TILE, BLOCK);
        e->cTransform =
            com_CreateTransform((Vec2){x * chunkSize, y * chunkSize}, (Vec2){0, 0}, 0);
        e->cShape =
            com_CreateRectangle((Vec2){0, 0}, chunkSize, chunkSize,m_blue);
        e->cBoundingBox = com_CreateBounding((Vec2){chunkSize, chunkSize});
      }
    }
  }
}

static void spawnPlayer()
{
  m_player = em_Add(DYNAMIC, PLAYER);
  m_player->cScore = com_CreateScore(0);
  m_player->cTransform = com_CreateTransform((Vec2){m_config.windowConfig.width/4 + 50,m_config.windowConfig.height/2 + 50}, (Vec2){0, 0}, 0);
  m_player->cInput = com_CreateInput();
  m_player->cShape =
      com_CreateRectangle((Vec2){0, 0}, m_config.playerConfig.width,
                          m_config.playerConfig.height, m_red);
  m_player->cBoundingBox = com_CreateBounding(
      (Vec2){m_config.playerConfig.width, m_config.playerConfig.height});

}

static void Render()
{
  sfRenderWindow_clear(m_window, m_dgrey);
  Entity * m_entities = em_GetEntities();
  Entity * e;

  for (int i = 0; i < em_GetTotalEntities(); ++i) {
    e = m_entities + i;
    if (e->cShape == NULL || e->cTransform == NULL) {
      continue;
    }
    sfShape_setPosition(e->cShape->shape, (sfVector2f){e->cTransform->pos.x,
                                                       e->cTransform->pos.y});
    sfRenderWindow_drawShape(m_window, e->cShape->shape, NULL);
    sfRenderWindow_drawText(m_window, fps_counter, NULL);
    sfRenderWindow_drawText(m_window, score1, NULL);
  }
  sfRenderWindow_display(m_window);
}

static void Destroy()
{
  printf("Exiting...\n");
  sfRenderWindow_destroy(m_window);
  em_Destroy();
}

static void Movement()
{
  Entity * m_entities = em_GetEntities();
  Entity * e;

  int32_t entity_velocity = 7;
  for (int i = 0; i < em_GetTotalEntities(); ++i) {
    e = m_entities + i;
    if (e->cTransform == NULL) {
      continue;
    }
    if (e->cInput == NULL) {
      goto transforms;
    }
    e->cTransform->vel = (Vec2){0, 0};
    // e->cTransform->angle = 0;

    if (e->cInput->left) {
      e->cTransform->angle += (-1/360.f)*(2*M_PI);
    }
    if (e->cInput->right) {
      e->cTransform->angle += (1/360.f)*(2*M_PI);
    }
    if (e->cInput->up) {
      e->cTransform->vel.y = cos(e->cTransform->angle) * entity_velocity;
      e->cTransform->vel.x = -sin(e->cTransform->angle) * entity_velocity;
    }
    if (e->cInput->down) {
      e->cTransform->vel.y = -cos(e->cTransform->angle) * entity_velocity;
      e->cTransform->vel.x = sin(e->cTransform->angle) * entity_velocity;
    }
  transforms:
    e->cTransform->prevpos = e->cTransform->pos;
    e->cTransform->pos = Vec2_add(e->cTransform->pos, e->cTransform->vel);
  }
}

static void Collision()
{
  Entity * m_entities = em_GetEntities();
  Entity * e;
  Entity * player = em_GetEntitiesByTag(PLAYER);

  for (int i = 0; i < em_GetTotalEntities(); ++i) {
    e = m_entities + i;
    if (e->cBoundingBox == NULL || e->cTransform == NULL) {
      continue;
    }
    if (ent_GetTag(e) != PLAYER) {
      Vec2 overlap = phy_GetOverlap(player, e);
      if (overlap.x != 0 || overlap.y != 0) {
        player->cTransform->pos = player->cTransform->prevpos;
      }
    }
  }
}


static void UserInput()
{
  sfEvent event;
  while (sfRenderWindow_pollEvent(m_window, &event)) {
    if (event.type == sfEvtClosed) {
      m_running = false;
    }
    if (event.type == sfEvtKeyPressed) {
      switch (event.key.code) {
      case sfKeyW:
        // printf("W pressed\n");
        m_player->cInput->up = true;
        break;
      case sfKeyS:
        // printf("S pressed\n");
        m_player->cInput->down = true;
        break;
      case sfKeyA:
        // printf("A released\n");
        m_player->cInput->left = true;
        break;
      case sfKeyD:
        // printf("D released\n");
        m_player->cInput->right = true;
        break;
      case sfKeyUp:
        // printf("Up Arrow Pressed\n");
        m_player->cInput->up = true;
        break;
      case sfKeyDown:
        // printf("Down Arrow Pressed\n");
        m_player->cInput->down = true;
        break;
      case sfKeyLeft:
        // printf("Down Arrow released\n");
        m_player->cInput->left = true;
        break;
      case sfKeyRight:
        // printf("Down Arrow released\n");
        m_player->cInput->right = true;
        break;
      case sfKeyR:
        printf("Reseting game...\n");
        break;
      case sfKeySpace:
        // printf("Space pressed\n");
        setPaused(!m_paused);
        break;
      default:
        break;
      }
    }

    if (event.type == sfEvtKeyReleased) {
      switch (event.key.code) {
      case sfKeyW:
        // printf("W released\n");
        m_player->cInput->up = false;
        break;
      case sfKeyUp:
        // printf("Up Arrow released\n");
        m_player->cInput->up = false;
        break;
      case sfKeyDown:
        // printf("Down Arrow released\n");
        m_player->cInput->down = false;
        break;
      case sfKeyLeft:
        // printf("Down Arrow released\n");
        m_player->cInput->left = false;
        break;
      case sfKeyRight:
        // printf("Down Arrow released\n");
        m_player->cInput->right = false;
        break;
      case sfKeyA:
        // printf("A released\n");
        m_player->cInput->left = false;
        break;
      case sfKeyS:
        // printf("S released\n");
        m_player->cInput->down = false;
        break;
      case sfKeyD:
        // printf("D released\n");
        m_player->cInput->right = false;
        break;

      default:
        break;
      }
    }
  }
}
