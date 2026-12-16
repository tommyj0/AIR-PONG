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
static Entity *m_player;
static sfText *fps_counter, *score1, *paused_text;
static sfFont * font;
static sfClock * fps_clock;
#define FPS_SAMPLE_FRAMES 60
#define DEFAULT_FOV_DEG 90.f
// map tile (column, row) the player starts in; must be empty in raycaster_map
#define PLAYER_SPAWN_X 5
#define PLAYER_SPAWN_Y 5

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
static void spawnRays();
static void UpdateRays();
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
    UpdateRays();
    Render();
    UserInput();
    UpdateText();
    if (!m_paused) {
      Movement();
    }
    m_currentFrame++;
  }
  Destroy();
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
  const float width = m_config.windowConfig.width;
  const float height = m_config.windowConfig.height;
  sfText_setPosition(
      fps_counter,
      (sfVector2f){width - 200, height - sfText_getCharacterSize(fps_counter)});
  sfText_setPosition(paused_text, (sfVector2f){width / 2, height / 2});
  sfText_setPosition(score1, (sfVector2f){width / 2 - 50, height / 2 - 50});
  sfText_setString(fps_counter, "FPS: --");
  sfRenderWindow_setFramerateLimit(m_window, 60);
  fps_clock = sfClock_create();
  spawnPlayer();
  spawnRays();
  spawnMap();
  em_Update();
  UpdateRays(); // place rays on the player before the first frame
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
  } else if (MATCH_S("map")) {
    if (MATCH_N("chunk_size")) {
      m_config.mapConfig.chunk_size = atoi(value);
    }
  } else if (MATCH_S("player")) {
    if (MATCH_N("speed")) {
      m_config.playerConfig.speed = atof(value);
    } else if (MATCH_N("angular_speed")) {
      m_config.playerConfig.angular_speed = atof(value);
    }
  } else if (MATCH_S("raycaster")) {
    if (MATCH_N("horizontal_resolution")) {
      m_config.raycasterConfig.horizontal_resolution = atoi(value);
    } else if (MATCH_N("fov")) {
      m_config.raycasterConfig.fov = atof(value);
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

  // one ray per pixel column of the view (right half of the window) at most
  const int max_res = m_config.windowConfig.width / 2;
  int * res = &m_config.raycasterConfig.horizontal_resolution;
  if (*res == 0) {
    *res = max_res; // not set in config: use full resolution
  } else if (*res < 1 || *res > max_res) {
    int clamped = *res < 1 ? 1 : max_res;
    fprintf(stderr, "horizontal_resolution=%d out of range 1..%d, using %d\n",
            *res, max_res, clamped);
    *res = clamped;
  }

  // the 8x8 map is drawn in the left half of the window, so it must fit there
  const int max_chunk = m_config.windowConfig.height / 8;
  int * chunk = &m_config.mapConfig.chunk_size;
  if (*chunk == 0) {
    *chunk = max_chunk; // not set in config: fill the map area
  } else if (*chunk < 2 || *chunk > max_chunk) {
    int clamped = *chunk < 2 ? 2 : max_chunk;
    fprintf(stderr, "chunk_size=%d out of range 2..%d, using %d\n", *chunk,
            max_chunk, clamped);
    *chunk = clamped;
  }

  // a field of view must be wider than 0 and narrower than a half-turn
  float * fov = &m_config.raycasterConfig.fov;
  if (*fov == 0.f) {
    *fov = DEFAULT_FOV_DEG; // not set in config
  } else if (*fov < 1.f || *fov >= 180.f) {
    fprintf(stderr, "fov=%.1f out of range 1..179, using %.1f\n", *fov,
            DEFAULT_FOV_DEG);
    *fov = DEFAULT_FOV_DEG;
  }

  printf(
      "Config loaded from 'config.ini':\nWindow: width=%d, height=%d\n"
      "map: chunk_size=%d\nplayer: speed=%.2f, angular_speed=%.2f\n"
      "raycaster: horizontal_resolution=%d, fov=%.1f\n",
      m_config.windowConfig.width, m_config.windowConfig.height,
      m_config.mapConfig.chunk_size, m_config.playerConfig.speed, m_config.playerConfig.angular_speed,
      m_config.raycasterConfig.horizontal_resolution,
      m_config.raycasterConfig.fov);
  return 0;
}

static void UpdateText()
{
  char counter[32];
  char buf[4];
  if (m_currentFrame > 0 && m_currentFrame % FPS_SAMPLE_FRAMES == 0) {
    // wall-clock time since the last sample, then restart the clock
    float elapsed = sfTime_asSeconds(sfClock_restart(fps_clock));
    float fps = elapsed > 0.f ? FPS_SAMPLE_FRAMES / elapsed : 0.f;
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
  const int chunkSize = m_config.mapConfig.chunk_size;
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 8; ++x) {
      if ((raycaster_map[y] >> (7 - x)) & 1) {
        Entity * e = em_Add(TILE, BLOCK);
        e->cTransform =
            com_CreateTransform((Vec2){(x + 0.5f) * chunkSize, (y + 0.5f) * chunkSize},
                                (Vec2){0, 0}, 0);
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
  assert(!((raycaster_map[PLAYER_SPAWN_Y] >> (7 - PLAYER_SPAWN_X)) & 1));
  const int chunkSize = m_config.mapConfig.chunk_size;
  // centre of the spawn tile; the player is half a tile, so it fits inside
  const Vec2 spawn = {(PLAYER_SPAWN_X + 0.5f) * chunkSize,
                      (PLAYER_SPAWN_Y + 0.5f) * chunkSize};
  m_player->cTransform = com_CreateTransform(spawn, (Vec2){0, 0}, 0);
  m_player->cInput = com_CreateInput();
  const float size = m_config.mapConfig.chunk_size / 2.f;
  m_player->cShape = com_CreateRectangle((Vec2){0, 0}, size, size, m_red);
  m_player->cBoundingBox = com_CreateBounding((Vec2){size, size});
}

// Rays have no input of their own: UpdateRays() places them on the player
// every frame, so they are created at the origin here.
static void spawnRays()
{
  const int horiz_res = m_config.raycasterConfig.horizontal_resolution;
  for (int i = 0; i < horiz_res; i++) {
    Entity * e = em_Add(DYNAMIC, RAY);
    e->cTransform = com_CreateTransform((Vec2){0, 0}, (Vec2){0, 0}, 0);
    e->cShape = com_CreateRectangle((Vec2){0, 0}, 2, 100, m_green);
    // pivot rays around one end (on the player), not their centre
    sfRectangleShape_setOrigin(e->cShape->rect, (sfVector2f){1, 0});
  }
}

// Moves every ray to the player's centre and fans them across the FOV around
// the player's facing angle. Run after Collision() so rays follow the
// collision-corrected position.
static void UpdateRays()
{
  assert(m_player != NULL);
  const Vec2 centre = m_player->cTransform->pos; // pos is the centre
  const float fov = (m_config.raycasterConfig.fov / 360.f) * 2 * M_PI;
  const float n = m_config.raycasterConfig.horizontal_resolution;

  Entity * rays = em_GetEntitiesByTag(RAY);
  for (size_t i = 0; i < em_GetPassedCount(); ++i) {
    // these are copies, but they share cTransform pointers with the real rays
    rays[i].cTransform->pos = centre;
    rays[i].cTransform->angle =
        m_player->cTransform->angle + ((-n / 2.f + i) / n) * fov;
  }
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
    sfShape_setRotation(e->cShape->shape,e->cTransform->angle*180.f/M_PI);
    sfRenderWindow_drawShape(m_window, e->cShape->shape, NULL);
  }
  // draw text after all entities so nothing covers it
  sfRenderWindow_drawText(m_window, fps_counter, NULL);
  sfRenderWindow_drawText(m_window, score1, NULL);
  sfRenderWindow_display(m_window);
}

static void Destroy()
{
  printf("Exiting...\n");
  sfClock_destroy(fps_clock);
  sfRenderWindow_destroy(m_window);
  em_Destroy();
}

static void Movement()
{
  Entity * m_entities = em_GetEntities();
  Entity * e;

  const float entity_velocity = m_config.playerConfig.speed;
  const float entity_rotation_speed = m_config.playerConfig.angular_speed;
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
      e->cTransform->angle += (-entity_rotation_speed/360.f)*(2*M_PI);
    }
    if (e->cInput->right) {
      e->cTransform->angle += (entity_rotation_speed/360.f)*(2*M_PI);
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
    if (ent_GetTag(e) == BLOCK) {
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
