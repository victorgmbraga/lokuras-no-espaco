#include "WorldGen.h"
#include "Camera.h"
#include "GameRandom.h"
#include "GameSettings.h"
#include <algorithm>
#include <cmath>

namespace WorldGen
{

float random01()
{
	return static_cast<float>(nextRandom()) / static_cast<float>((std::minstd_rand::max)());
}

float randomRange(float minValue, float maxValue)
{
	if(maxValue <= minValue)
		return minValue;
	return minValue + (maxValue - minValue) * random01();
}

float distanceBetween(float ax, float ay, float bx, float by)
{
	float dx = ax - bx;
	float dy = ay - by;
	return sqrtf(dx*dx + dy*dy);
}

int clampi(int v, int minV, int maxV)
{
	if(v < minV) return minV;
	if(v > maxV) return maxV;
	return v;
}

VisibleArea visibleSpawnArea(int worldWidth, int worldHeight, int objW, int objH)
{
	Camera &cam = Camera::getInstance();
	VisibleArea area;
	area.minX = static_cast<int>(cam.getX());
	area.maxX = area.minX + cam.width() - objW;
	area.minY = static_cast<int>(cam.getY());
	area.maxY = area.minY + cam.height() - objH;
	if(area.minX < 0) area.minX = 0;
	if(area.minY < 0) area.minY = 0;
	if(area.maxX > worldWidth - objW) area.maxX = worldWidth - objW;
	if(area.maxY > worldHeight - objH) area.maxY = worldHeight - objH;
	if(area.maxX < area.minX || area.maxY < area.minY)
	{
		area.minX = 0;
		area.maxX = (std::max)(0, worldWidth - objW);
		area.minY = 0;
		area.maxY = (std::max)(0, worldHeight - objH);
	}
	return area;
}

std::unique_ptr<TileMap> buildRandomMap(TileSet *tileSet, int &worldWidth, int &worldHeight)
{
	// Pontos: 18 a 22. Travessia e Jornada: 22 a 26.
	int mapW = TILEMAP_MIN_SIZE + nextRandom() % (TILEMAP_MAX_SIZE - TILEMAP_MIN_SIZE + 1);
	int mapH = TILEMAP_MIN_SIZE + nextRandom() % (TILEMAP_MAX_SIZE - TILEMAP_MIN_SIZE + 1);

	if(GameSettings::gameMode() != MODE_PTS)
	{
		mapW += RACE_EXTRA_TILES;
		mapH += RACE_EXTRA_TILES;
	}

	worldWidth = mapW * TILE_SIZE;
	worldHeight = mapH * TILE_SIZE;

	std::unique_ptr<TileMap> tileMap(new TileMap(mapW, mapH, 2, tileSet));
	Camera::getInstance().setBounds(worldWidth, worldHeight);

	int totalTiles = tileSet ? tileSet->getTileCount() : 0;
	if(totalTiles <= 0)
		return tileMap;

	std::vector<std::vector<bool>> ocupado(mapW, std::vector<bool>(mapH, false));

	int alvo = (mapW * mapH) * (50 + nextRandom() % 21) / 100;
	int colocados = 0;

	int salas = 8 + nextRandom() % 7;
	for(int s = 0; s < salas && colocados < alvo; ++s)
	{
		int salaW = 2 + nextRandom() % 3;
		int salaH = 2 + nextRandom() % 3;
		if(salaW > mapW) salaW = mapW;
		if(salaH > mapH) salaH = mapH;

		int salaX = nextRandom() % (mapW - salaW + 1);
		int salaY = nextRandom() % (mapH - salaH + 1);
		int camada = (nextRandom() % 100 < 60) ? 0 : 1;

		for(int y = salaY; y < salaY + salaH; ++y)
			for(int x = salaX; x < salaX + salaW; ++x)
			{
				if(ocupado[x][y])
					continue;
				tileMap->at(x, y, camada) = 1 + nextRandom() % totalTiles;
				ocupado[x][y] = true;
				++colocados;
			}
	}

	int tentativas = 0;
	int limite = mapW * mapH * 10;
	while(colocados < alvo && tentativas < limite)
	{
		int x = nextRandom() % mapW;
		int y = nextRandom() % mapH;
		if(!ocupado[x][y])
		{
			int camada = (nextRandom() % 100 < 60) ? 0 : 1;
			tileMap->at(x, y, camada) = 1 + nextRandom() % totalTiles;
			ocupado[x][y] = true;
			++colocados;
		}
		++tentativas;
	}

	// Limpa o corredor nas coordenadas de cada camada na largada (com limites).
	for(int layer = 0; layer < 2; ++layer)
	{
		float offset = (worldHeight - SCREEN_H) * TileMap::scrollFactor(layer, 2);
		int row = static_cast<int>((offset + SCREEN_H - START_BOTTOM) / TILE_SIZE);
		for(int x = 0; x < 6 && x < mapW; ++x)
			for(int y = row - 4; y <= row + 2; ++y)
				if(tileMap->inBounds(x, y, layer))
					tileMap->at(x, y, layer) = 0;
	}

	return tileMap;
}

namespace
{
SpawnPoint pickUfoSpot(int worldWidth, int worldHeight, float shipCX, float shipCY,
                       float earthCX, float earthCY, float minPlayerDist, float minEarthDist,
                       float passo, int ufoSpriteWidth)
{
	float ufoMargin = ufoSpriteWidth / 2.0f + 4.0f;
	if(ufoMargin > worldWidth / 2.0f) ufoMargin = worldWidth / 2.0f;
	if(ufoMargin > worldHeight / 2.0f) ufoMargin = worldHeight / 2.0f;

	std::vector<SpawnPoint> candidatos;
	SpawnPoint best = {worldWidth / 2.0f, worldHeight / 2.0f};
	float bestDist = -1.0f;

	for(float cx = ufoMargin; cx <= worldWidth - ufoMargin; cx += passo)
		for(float cy = ufoMargin; cy <= worldHeight - ufoMargin; cy += passo)
		{
			float dPlayer = distanceBetween(cx, cy, shipCX, shipCY);
			float dEarth = distanceBetween(cx, cy, earthCX, earthCY);
			float scorePoint = dPlayer < dEarth ? dPlayer : dEarth;

			if(scorePoint > bestDist)
			{
				bestDist = scorePoint;
				best = {cx, cy};
			}

			if(dPlayer >= minPlayerDist && dEarth >= minEarthDist)
				candidatos.push_back({cx, cy});
		}

	if(!candidatos.empty())
		best = candidatos[nextRandom() % static_cast<int>(candidatos.size())];
	return best;
}
}

void placeEarthAndUfo(int worldWidth, int worldHeight, const GameObject &ship,
                      Earth *earth, FollowerObject &ufo, int ufoSpriteWidth)
{
	float shipCX = ship.x + ship.w/2;
	float shipCY = ship.y + ship.h/2;
	float diagonal = sqrtf(static_cast<float>(worldWidth * worldWidth + worldHeight * worldHeight));

	float earthCX = -1e9f;
	float earthCY = -1e9f;
	const float passo = 20.0f;

	if(earth)
	{
		float earthHalfW = earth->w / 2;
		float earthHalfH = earth->h / 2;
		float earthMargin = earthHalfW + 250.0f;
		if(earthMargin > worldWidth / 2.0f) earthMargin = worldWidth / 2.0f;
		if(earthMargin > worldHeight / 2.0f) earthMargin = worldHeight / 2.0f;

		std::vector<SpawnPoint> candidatosTerra;
		float earthX = worldWidth / 2.0f;
		float earthY = worldHeight / 2.0f;
		float bestDist = -1.0f;

		for(float cx = earthMargin; cx <= worldWidth - earthMargin; cx += passo)
			for(float cy = earthMargin; cy <= worldHeight - earthMargin; cy += passo)
			{
				float d = distanceBetween(cx, cy, shipCX, shipCY);
				if(d > bestDist)
				{
					bestDist = d;
					earthX = cx;
					earthY = cy;
				}
				if(d >= diagonal * 0.42f && cx >= worldWidth * 0.58f && cy <= worldHeight * 0.42f)
					candidatosTerra.push_back({cx, cy});
			}

		if(!candidatosTerra.empty())
		{
			int escolhido = nextRandom() % static_cast<int>(candidatosTerra.size());
			earthX = candidatosTerra[escolhido].x;
			earthY = candidatosTerra[escolhido].y;
		}

		earth->x = earthX - earthHalfW;
		earth->y = earthY - earthHalfH;
		earthCX = earth->x + earthHalfW;
		earthCY = earth->y + earthHalfH;
	}

	SpawnPoint pos = pickUfoSpot(worldWidth, worldHeight, shipCX, shipCY, earthCX, earthCY,
	                             diagonal * 0.50f, diagonal * 0.42f, passo, ufoSpriteWidth);
	ufo.x = pos.x - ufo.w/2;
	ufo.y = pos.y - ufo.h/2;
}

SpawnPoint pickUfoRespawn(int worldWidth, int worldHeight, const GameObject &ship,
                          const Earth *earth, int ufoSpriteWidth)
{
	float shipCX = ship.x + ship.w/2;
	float shipCY = ship.y + ship.h/2;
	float earthCX = earth ? earth->x + earth->w/2 : worldWidth / 2.0f;
	float earthCY = earth ? earth->y + earth->h/2 : worldHeight / 2.0f;
	float diagonal = sqrtf(static_cast<float>(worldWidth * worldWidth + worldHeight * worldHeight));

	return pickUfoSpot(worldWidth, worldHeight, shipCX, shipCY, earthCX, earthCY,
	                   diagonal * 0.45f, diagonal * 0.30f, 40.0f, ufoSpriteWidth);
}

void buildTurrets(const TileMap &tileMap, const GameObject &ship, const Earth *earth,
                  const FollowerObject &ufo, const Expedition &run,
                  bool hasGates, float shieldGateX, float shieldGateY,
                  std::vector<std::unique_ptr<Turret>> &turretArray)
{
	int maxTorres = GameSettings::turretCount();
	if(run.sector)
		maxTorres = (std::max)(0, maxTorres + (run.sector == 1 ? -3 : run.sector == 5 ? 2 : 0)
		                        + (run.route == Expedition::SAFE ? -2 : run.route == Expedition::DANGER ? 2 : 0));
	if(maxTorres <= 0)
		return;

	std::vector<SpawnPoint> candidatas;
	for(int tx = 0; tx < tileMap.width(); ++tx)
		for(int ty = 0; ty < tileMap.height(); ++ty)
		{
			if(tileMap.cells()[tx][ty][1] == 0)
				continue;

			float cx = tx * TILE_SIZE + TILE_SIZE / 2.0f;
			float cy = ty * TILE_SIZE + TILE_SIZE / 2.0f;

			if(hasGates && distanceBetween(cx, cy, shieldGateX, shieldGateY) < 320.0f)
				continue;
			if(distanceBetween(cx, cy, ship.x + ship.w/2, ship.y + ship.h/2) < 480.0f)
				continue;
			if(earth && distanceBetween(cx, cy, earth->x + earth->w/2, earth->y + earth->h/2) < 260.0f)
				continue;
			if(distanceBetween(cx, cy, ufo.x + ufo.w/2, ufo.y + ufo.h/2) < 260.0f)
				continue;

			candidatas.push_back({cx, cy});
		}

	int escolhas = static_cast<int>(turretArray.size());
	int tentativas = 0;
	while(escolhas < maxTorres && !candidatas.empty() && tentativas < 300)
	{
		++tentativas;
		int idx = nextRandom() % static_cast<int>(candidatas.size());
		float cx = candidatas[idx].x;
		float cy = candidatas[idx].y;

		bool pertoDemais = false;
		for(const auto &t : turretArray)
		{
			if(distanceBetween(cx, cy, t->x + t->w/2, t->y + t->h/2) < 200.0f)
			{
				pertoDemais = true;
				break;
			}
		}

		candidatas.erase(candidatas.begin() + idx);
		if(pertoDemais)
			continue;

		std::unique_ptr<Sprite> s(new Sprite("img/Torreta.png"));
		turretArray.emplace_back(new Turret(std::move(s), cx - 16.0f, cy - 16.0f));
		++escolhas;
	}
}

void spawnInitialPlanets(int worldWidth, int worldHeight, TileMap *tileMap,
                         Sprite *redPlanetSprite, Sprite *purplePlanetSprite,
                         const GameObject &ship, const Earth *earth, const FollowerObject &ufo,
                         std::vector<std::unique_ptr<PlanetRed>> &planetArray)
{
	if(!redPlanetSprite && !purplePlanetSprite)
		return;

	float shipCX = ship.x + ship.w/2;
	float shipCY = ship.y + ship.h/2;
	float earthCX = earth ? earth->x + earth->w/2 : -1e9f;
	float earthCY = earth ? earth->y + earth->h/2 : -1e9f;
	float ufoCX = ufo.x + ufo.w/2;
	float ufoCY = ufo.y + ufo.h/2;

	int quantidade = 2 + nextRandom() % 3;
	for(int i = 0; i < quantidade; ++i)
	{
		bool roxo = (nextRandom() % 100 < 25);
		Sprite *sprite = roxo ? purplePlanetSprite : redPlanetSprite;
		float planetW = static_cast<float>(sprite->getRenderWidth());
		float planetH = static_cast<float>(sprite->getRenderHeight());

		std::vector<SpawnPoint> candidatos;
		float bestX = 0.0f, bestY = 0.0f, bestScore = -1.0f;
		const float passo = 20.0f;

		for(float x = 0; x <= worldWidth - planetW; x += passo)
			for(float y = 0; y <= worldHeight - planetH; y += passo)
			{
				float cx = x + planetW / 2;
				float cy = y + planetH / 2;

				float dPlayer = distanceBetween(cx, cy, shipCX, shipCY);
				float dEarth = distanceBetween(cx, cy, earthCX, earthCY);
				float dUfo = distanceBetween(cx, cy, ufoCX, ufoCY);
				float dOther = 1e9f;

				for(const auto &other : planetArray)
				{
					float d = distanceBetween(cx, cy, other->x + other->w/2, other->y + other->h/2);
					if(d < dOther) dOther = d;
				}

				float scorePoint = (std::min)((std::min)(dPlayer, dEarth), (std::min)(dUfo, dOther));
				if(scorePoint > bestScore)
				{
					bestScore = scorePoint;
					bestX = x;
					bestY = y;
				}

				if(dPlayer >= 280.0f && dEarth >= 220.0f &&
				   dUfo >= 170.0f && dOther >= 120.0f &&
				   (!tileMap || !tileMap->solidAt(cx, cy)))
				{
					candidatos.push_back({x, y});
				}
			}

		if(!candidatos.empty())
		{
			int escolhido = nextRandom() % static_cast<int>(candidatos.size());
			bestX = candidatos[escolhido].x;
			bestY = candidatos[escolhido].y;
		}

		planetArray.emplace_back(new PlanetRed(sprite, bestX, bestY, roxo ? 4 : 2,
		                                       static_cast<float>(worldWidth),
		                                       static_cast<float>(worldHeight),
		                                       roxo ? 25 : 10, roxo ? 60 : 20,
		                                       roxo ? 0.55f : 1.0f, tileMap,
		                                       roxo ? 8 : 5));
	}
}

void spawnInitialAsteroids(int worldWidth, int worldHeight, const TileMap *tileMap,
                           Sprite *asteroidSprite, const GameObject &ship,
                           const Earth *earth, const FollowerObject *ufo,
                           const Expedition &run,
                           std::vector<std::unique_ptr<Asteroid>> &asteroidArray)
{
	if(!asteroidSprite)
		return;

	float shipCX = ship.x + ship.w/2;
	float shipCY = ship.y + ship.h/2;
	float earthCX = earth ? earth->x + earth->w/2 : -1e9f;
	float earthCY = earth ? earth->y + earth->h/2 : -1e9f;
	float ufoCX = ufo ? ufo->x + ufo->w/2 : -1e9f;
	float ufoCY = ufo ? ufo->y + ufo->h/2 : -1e9f;

	int asteroidW = asteroidSprite->getRenderWidth();
	int asteroidH = asteroidSprite->getRenderHeight();
	int quantidade = 14 + nextRandom() % 5;
	if(run.sector)
		quantidade = static_cast<int>((run.sector == 2 ? 44 : quantidade) * run.risk());

	for(int i = 0; i < quantidade; ++i)
	{
		float ax = 0.0f, ay = 0.0f;
		bool valido = false;

		for(int tentativa = 0; tentativa < 60 && !valido; ++tentativa)
		{
			ax = randomRange(0.0f, static_cast<float>(worldWidth - asteroidW));
			ay = randomRange(0.0f, static_cast<float>(worldHeight - asteroidH));

			float cx = ax + asteroidW / 2.0f;
			float cy = ay + asteroidH / 2.0f;

			if(distanceBetween(cx, cy, shipCX, shipCY) < 260.0f) continue;
			if(earth && distanceBetween(cx, cy, earthCX, earthCY) < 200.0f) continue;
			if(ufo && distanceBetween(cx, cy, ufoCX, ufoCY) < 160.0f) continue;
			if(tileMap && tileMap->solidAt(cx, cy)) continue;

			bool pertoDemais = false;
			for(const auto &other : asteroidArray)
			{
				if(distanceBetween(cx, cy, other->x + other->w/2, other->y + other->h/2) < 70.0f)
				{
					pertoDemais = true;
					break;
				}
			}
			if(!pertoDemais)
				valido = true;
		}

		if(!valido)
			continue;

		asteroidArray.emplace_back(new Asteroid(asteroidSprite, ax, ay,
		                                        static_cast<float>(worldWidth),
		                                        static_cast<float>(worldHeight)));
	}
}

} // namespace WorldGen
