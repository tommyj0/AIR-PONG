#include "EntityManager.h"

#include <stdio.h>
#include <stdlib.h>

#include "Utils.h"

#define MAX_ENTITIES 300

static EntityManager m_entityManager;
static size_t m_entities_to_add;
static size_t m_passed_count;

static void Init()
{
  m_entities_to_add = 0;
  m_entityManager.total = 0;
  m_entityManager.entities = safe_malloc(sizeof(Entity) * MAX_ENTITIES);
  m_entityManager.entitiesToAdd = safe_malloc(sizeof(Entity) * MAX_ENTITIES);
  m_entityManager.entitiesToPass = safe_malloc(sizeof(Entity) * MAX_ENTITIES);
}

Entity * em_Add(eEntitiesType id, eLevelEntities tag)
{
  if (m_entityManager.entities == NULL ||
      m_entityManager.entitiesToAdd == NULL) {
    Init();
  }
  // live entities plus pending ones must all fit in the entities array once
  // em_Update() moves them across, so check against both
  if (m_entityManager.total + m_entities_to_add >= MAX_ENTITIES) {
    fprintf(stderr,
            "Fatal: entity limit of %d reached (%d live, %zu pending) while "
            "adding tag %d. Raise MAX_ENTITIES in EntityManager.c or lower "
            "horizontal_resolution in config.ini.\n",
            MAX_ENTITIES, m_entityManager.total, m_entities_to_add, tag);
    abort();
  }
  Entity entity = {.active = true, .tag = tag, .id = id};
  m_entityManager.entitiesToAdd[m_entities_to_add++] = entity;
  return (m_entityManager.entitiesToAdd + m_entities_to_add - 1);
}

static void FreeComponents(Entity * e)
{
  if (e->cShape != NULL) {
    if (e->cShape->rect != NULL) {
      sfRectangleShape_destroy(e->cShape->rect);
    } else if (e->cShape->circle != NULL) {
      sfCircleShape_destroy(e->cShape->circle);
    }
    free(e->cShape);
  }
  free(e->cTransform);
  free(e->cInput);
  free(e->cScore);
  free(e->cLifespan);
  free(e->cBoundingBox);
}

// Compacts the entity array in place, keeping the order of live entities.
static void RemoveDeadEntities()
{
  int alive = 0;
  for (int i = 0; i < m_entityManager.total; ++i) {
    Entity * entity = &m_entityManager.entities[i];
    if (!entity->active) {
      FreeComponents(entity);
      continue;
    }
    if (alive != i) {
      m_entityManager.entities[alive] = *entity;
    }
    alive++;
  }
  m_entityManager.total = alive;
}

void em_Update()
{
  for (size_t i = 0; i < m_entities_to_add; ++i) {
    Entity * entity = &m_entityManager.entitiesToAdd[i];
    assert(entity != NULL);
    entity->id = m_entityManager.total;
    m_entityManager.entities[m_entityManager.total++] = *entity;
  }
  m_entities_to_add = 0;
  RemoveDeadEntities();
}

Entity * em_GetEntitiesByTag(eLevelEntities tag)
{
  m_passed_count = 0;

  for (int i = 0; i < m_entityManager.total; ++i) {
    if (m_entityManager.entities[i].tag == tag) {
      m_entityManager.entitiesToPass[m_passed_count++] =
          m_entityManager.entities[i];
    }
  }
  return m_entityManager.entitiesToPass;
}

Entity * em_GetEntitiesById(eEntitiesType id)
{
  m_passed_count = 0;

  for (int i = 0; i < m_entityManager.total; ++i) {
    if (m_entityManager.entities[i].id == id) {
      m_entityManager.entitiesToPass[m_passed_count++] =
          m_entityManager.entities[i];
    }
  }
  return m_entityManager.entitiesToPass;
}

size_t em_GetPassedCount()
{
  return m_passed_count;
}

Entity * em_GetEntities()
{
  return m_entityManager.entities;
}

int em_GetTotalEntities()
{
  return m_entityManager.total;
}

void em_Destroy()
{
  for (int i = 0; i < m_entityManager.total; ++i) {
    FreeComponents(m_entityManager.entities + i);
  }
  free(m_entityManager.entities);
  free(m_entityManager.entitiesToAdd);
  free(m_entityManager.entitiesToPass);
}
