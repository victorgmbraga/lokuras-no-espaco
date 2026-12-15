#ifndef WORLD_GEN_H
#define WORLD_GEN_H

#include "Asteroid.h"
#include "Earth.h"
#include "Expedition.h"
#include "FollowerObject.h"
#include "PlanetRed.h"
#include "TileMap.h"
#include "Turret.h"
#include <memory>
#include <vector>

namespace WorldGen
{
constexpr float START_X = 225.0f;
constexpr float START_BOTTOM = 225.0f;

struct SpawnPoint { float x, y; };
struct VisibleArea { int minX, maxX, minY, maxY; };

float random01();
float randomRange(float minValue, float maxValue);
float distanceBetween(float ax, float ay, float bx, float by);
int clampi(int v, int minV, int maxV);
VisibleArea visibleSpawnArea(int worldWidth, int worldHeight, int objW, int objH);

std::unique_ptr<TileMap> buildRandomMap(TileSet *tileSet, int &worldWidth, int &worldHeight);

void placeEarthAndUfo(int worldWidth, int worldHeight, const GameObject &ship,
                      Earth *earth, FollowerObject &ufo, int ufoSpriteWidth);

SpawnPoint pickUfoRespawn(int worldWidth, int worldHeight, const GameObject &ship,
                          const Earth *earth, int ufoSpriteWidth);

void buildTurrets(const TileMap &tileMap, const GameObject &ship, const Earth *earth,
                  const FollowerObject &ufo, const Expedition &run,
                  bool hasGates, float shieldGateX, float shieldGateY,
                  std::vector<std::unique_ptr<Turret>> &turretArray);

void spawnInitialPlanets(int worldWidth, int worldHeight, TileMap *tileMap,
                         Sprite *redPlanetSprite, Sprite *purplePlanetSprite,
                         const GameObject &ship, const Earth *earth, const FollowerObject &ufo,
                         std::vector<std::unique_ptr<PlanetRed>> &planetArray);

void spawnInitialAsteroids(int worldWidth, int worldHeight, const TileMap *tileMap,
                           Sprite *asteroidSprite, const GameObject &ship,
                           const Earth *earth, const FollowerObject *ufo,
                           const Expedition &run,
                           std::vector<std::unique_ptr<Asteroid>> &asteroidArray);
}

#endif /* WORLD_GEN_H */
