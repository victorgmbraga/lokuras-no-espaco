/*
 * StateGame.cpp
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#include "GameRandom.h"
#include "StateGame.h"
#include "SpaceArt.h"
#include "StateWinLose.h"
#include "WorldGen.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

using std::string;
using std::to_string;

namespace
{
constexpr int UFO_COLLISION_DAMAGE = 30;
constexpr int MOON_COLLISION_DAMAGE = 10;
constexpr int ASTEROID_COLLISION_DAMAGE = 2;
constexpr int GATE_RADIUS = 85;

enum Marker { EARTH_MARK, UFO_MARK, FUEL_MARK, GATE_MARK };

SDL_Color makeColor(Uint8 r, Uint8 g, Uint8 b)
{
	return {r, g, b, 255};
}

void drawMarker(float x, float y, float shipX, float shipY, int color,
                Marker kind, Text *label = NULL, int timeMs = 0)
{
	float scale = Camera::getInstance().scale();
	x *= scale;
	y *= scale;
	shipX *= scale;
	shipY *= scale;
	const int radius = static_cast<int>(GATE_RADIUS * scale);
	const int pad = label ? 65 : 35;
	bool visible = x >= pad && x <= SCREEN_W - pad && y >= 103 && y <= SCREEN_H - 100;
	float dx = x - shipX, dy = y - shipY;
	float len = fmaxf(1, sqrtf(dx*dx + dy*dy));
	dx /= len;
	dy /= len;
	int cx = WorldGen::clampi(static_cast<int>(x), pad, SCREEN_W - pad);
	int cy = WorldGen::clampi(static_cast<int>(y), 151, SCREEN_H - 113);

	if(kind == GATE_MARK && visible)
	{
		cx = static_cast<int>(x);
		cy = static_cast<int>(y);
		SDLBase::drawCircle(cx, cy, radius, color);
		SDLBase::drawCircle(cx, cy, radius - 4, color);
		float phase = GameSettings::reduceFlash() ? 0 : timeMs * .0008f;
		for(int i = 0; i < 24; ++i)
		{
			float a = phase + i * PI / 12;
			int px = cx + static_cast<int>(cosf(a) * (radius - 2));
			int py = cy + static_cast<int>(sinf(a) * (radius - 2));
			if(i % 6 == 0)
			{
				SpaceArt::glow(px, py, (color == 0xFFBA5E || color == 0xFFCD72) ? SpaceArt::AMBER : SpaceArt::CYAN);
				SDLBase::drawRect(px - 6, py - 6, 12, 12, color);
				SDLBase::drawRect(px - 3, py - 3, 6, 6, 0xF3FFFF);
			}
			else SDLBase::drawRect(px - 2, py - 2, 4, 4, color);
		}
	}
	else if(visible)
	{
		if(kind == FUEL_MARK)
			SDLBase::drawCircle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(39 * scale), color);
		if(kind == EARTH_MARK)
			SDLBase::drawCircle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(103 * scale), color);
		return;
	}
	else
	{
		SDLBase::drawRect(cx - 18, cy - 18, 36, 36, 0x091323);
		for(int sign : {-1, 1})
		{
			for(int n = 0; n < 3; ++n)
				SDLBase::drawLine(cx + static_cast<int>(dx * 28), cy + static_cast<int>(dy * 28),
				                  cx + static_cast<int>(dx * (16 - n) - sign * dy * 12),
				                  cy + static_cast<int>(dy * (16 - n) + sign * dx * 12), color, 1);
			if(kind == UFO_MARK)
				SDLBase::drawLine(cx - 10, cy + sign * 10, cx + 10, cy - sign * 10, color, 1);
			if(kind == FUEL_MARK)
			{
				SDLBase::drawLine(cx - 11, cy, cx, cy + sign * 13, color, 1);
				SDLBase::drawLine(cx + 11, cy, cx, cy + sign * 13, color, 1);
			}
		}
		if(kind == EARTH_MARK || kind == GATE_MARK)
			SDLBase::drawCircle(cx, cy, 11, color);
	}
	if(label)
	{
		int top = visible ? cy-static_cast<int>(label->getHeight())/2 : cy+(dy > 0 ? -58 : 30);
		if(visible && GameSettings::gameMode() == MODE_JOURNEY)
			top = cy > radius+100 ? cy-radius-23 : cy+radius+6;
		int left = cx - static_cast<int>(label->getWidth()) / 2;
		SDLBase::drawRect(left - 9, top - 3,
		                  static_cast<int>(label->getWidth()) + 18,
		                  static_cast<int>(label->getHeight()) + 6, 0x091323);
		label->setPos(left, top);
		label->render();
	}
}
}

StateGame::~StateGame()
{
	unload();
}

void StateGame::load(int stack)
{
	PlayStats::load();
	PlayStats::beginRun(stack == RETRY_MAP);

	tileSet.reset(new TileSet(TILE_SIZE, TILE_SIZE, new Sprite(SpaceArt::panels())));
	const auto &profile = PlayStats::hangar();
	shipSprite.reset(new Sprite(SpaceArt::ship(profile.active(Hangar::HULL), profile.active(Hangar::PAINT))));
	cinema = Cinema();
	effects = FlightEffects();
	effects.paint = profile.active(Hangar::PAINT);

	earthSprite.reset(new Sprite("img/PlanetaTerra.png"));
	earthSprite->scale(3);
	ufoSprite.reset(new Sprite("img/ufo.png"));
	ufoSprite->scale(3);
	moonSprite.reset(new Sprite("img/Lua.png"));
	moonSprite->scale(3);
	redPlanetSprite.reset(new Sprite("img/PlanetaVermelho.png"));
	purplePlanetSprite.reset(new Sprite("img/PlanetaRoxo.png"));
	mineSprite.reset(new Sprite("img/Mina.png"));
	asteroidSprite.reset(new Sprite("img/Asteroide.png"));

	wave = 1;
	ufosKilledThisRun = 0;
	record = FlightRecord();
	record.code = FlightCode::current(PlayStats::runSeed());
	recording = Ghost();
	ghost = nullptr;
	run.begin(PlayStats::runSeed());
	createSector(100);
	if(record.code.mode == MODE_TRAV)
	{
		recording.code = record.code.str();
		recording.sample(0,ship->x+ship->w/2,ship->y+ship->h/2,ship->getRotation());
		ghost = PlayStats::logbook().findGhost(recording.code);
		if(ghost && ghost->path.back().ms != PlayStats::bestTime(record.code.seed)) ghost = nullptr;
	}

	beamLabel.reset(new Text(UI_FONT, "", 13, 0, {140,245,238,255}, 24, 113));
	bonusLabel.reset(new Text(UI_FONT, "", 14, 0, {251,207,132,255}));
	targetLabel.reset(new Text(UI_FONT, "", 15, 0, {120, 249, 234, 255}));
	pursuitTip.reset(new Text(UI_FONT,"",14,0,{243,172,125,255}));
	wantedTitle.reset(new Text(UI_FONT,"PROCURADO",13,0,{255,209,144,255},SCREEN_W-265,83));
	wantedLabel.reset(new Text(UI_FONT, "", 13, 0, {255,209,144,255}));
	for(auto &line : evolutions) line.reset(new Text(UI_FONT, "", 15, 0, {255,212,113,255}));
	for(auto &line : modules) line.reset(new Text(UI_FONT, "", 15, 0, {140, 226, 250, 255}));
	loadout.reset(new Text(UI_FONT, "", 15, 0, {255, 208, 143, 255}));
	sectorTip.reset(new Text(UI_FONT, "", 15, 0, {207, 222, 248, 255}));

	boom.reset(new Animation("img/BoomSheet.png", 200, 8));
	boom->setOneShot(true);
	boomX = boomY = 0;
	boomActive = false;

	powerUpSprites[0].reset(new Sprite("img/PowerVida.png"));
	powerUpSprites[1].reset(new Sprite("img/PowerEscudo.png"));
	powerUpSprites[2].reset(new Sprite("img/PowerTurbo.png"));
	powerUpSprites[3].reset(new Sprite("img/PowerCombustivel.png"));
	powerUpCooldown = 15000;

	floaters.init();

	score = 0;
	comboStreak = 0;
	comboTimer = 0;
	comboMult = 1.0f;
	bestStreak = 0;
	survivalTimer = 0;
	fuel = profile.active(Hangar::STARTER) ? 80.f : 100.f;
	fuelDamageTimer = 0;
	fuelAnnounced = false;
	fuelLowAnnounced = false;
	tookDamage = false;
	survWarnShown = false;
	tutThrustDone = tutTurnDone = tutShotDone = false;
	tutThrustShown = tutTurnShown = tutShotShown = false;
	projectiles.resetStats();
	debugMs = 0;

	sfxPickup.reset(new Audio("sfx/pickup.wav", AUDIOTYPE_SOUND));
	sfxEngine.reset(new Audio("sfx/engine.wav", AUDIOTYPE_SOUND));
	sfxEngine->play(-1);
	sfxEngine->setVolume(0);

	Camera::getInstance().bind(ship.get());

	sfx.reset(new Audio("sfx/boom.wav", AUDIOTYPE_SOUND));
	music.reset();
	if(GameSettings::gameMode() == MODE_TRAV || !soundtrack.start())
	{
		music.reset(new Audio("sfx/stateGame.ogg", AUDIOTYPE_MUSIC));
		music->play(-1);
	}
	dashSound.reset(new Audio("sfx/dash.wav", AUDIOTYPE_SOUND));
	installSound.reset(new Audio("sfx/install.wav", AUDIOTYPE_SOUND));
	jumpSound.reset(new Audio("sfx/jump.wav", AUDIOTYPE_SOUND));
	reserveSound.reset(new Audio("sfx/reserve.wav", AUDIOTYPE_SOUND));
	radio.start();
	radio.enter(run.sector);

	hud.reset(new HUD());
	hud->setLife(ship->hp);
	hud->setBossLife(ufo->hp, ufo->maxHp, wave, fleet.bossName(run.sector));
	hud->setFuel(static_cast<int>(ceilf(fuel)));

	gameTimeMs = 0;
	destroyedCount = 0;
	invulnTime = 0;
	shakeTime = 0;
	shootCooldown = 0;
	paused = false;

	ship->setShield(3000);
	hud->setFlight(*ship);
	if(run.sector)
		floaters.toast(Expedition::briefing(run.sector));
	else if(GameSettings::gameMode() == MODE_PTS)
		floaters.toast("Sobreviva por 3 minutos!");
	else
		floaters.toast(ghost && PlayStats::logbook().showGhost ? "Siga seu fantasma   /   V para ocultar" :
		               "Cruze um dos dois portais e siga para a Terra");

	updatePanel();

	returnState = STATE;
	returnStack = 0;
}

void StateGame::createSector(int health)
{
	if(run.sector)
		gameRandom().seed(run.seed);
	tileMap = WorldGen::buildRandomMap(tileSet.get(), worldWidth, worldHeight);

	ship.reset(new AccObject(shipSprite.get(), WorldGen::START_X - 47, worldHeight - WorldGen::START_BOTTOM - 50, 94, 100, health));

	bool arrival = GameSettings::gameMode() == MODE_TRAV || run.sector == Expedition::LAST;
	earth.reset(arrival ? new Earth(earthSprite.get(), 0, 0, 100) : NULL);

	beam = TractorBeam();
	droneTimer = cloneTimer = 0;
	run.wanted.x = worldWidth-220.f;
	run.wanted.y = 230.f;
	fleet.resetSector();
	ufo.reset(new FollowerObject(ufoSprite.get(), 0, 0));
	ufo->setHitbox(80, 48);
	ufo->setAutonomous(true);
	ufo->setChaseTarget(ship.get());
	ufo->setChaseSpeed(0.22f);
	fleet.prepareBoss(run);
	record.foes |= 1<<fleet.currentAttack().kind;
	ufo->maxHp = fleet.bossHP(run.sector, wave);
	ufo->hp = ufo->maxHp;

	WorldGen::placeEarthAndUfo(worldWidth, worldHeight, *ship, earth.get(), *ufo, ufoSprite->getRenderWidth());
	moon.reset(earth ? new Moon(moonSprite.get(), 1, earth.get()) : NULL);

	ufoRespawnTimer = 0;
	ufoShootTimer = static_cast<int>(2200 * GameSettings::enemyShotMult());
	ufoSummonTimer = 12000;
	chainTimer = 0;
	chainTick = 0;
	chainX = chainY = 0;
	gatePassed = false;
	earthWarning = false;
	bool hasGates = earth && !run.sector;
	if(hasGates)
		buildGates();
	WorldGen::buildTurrets(*tileMap, *ship, earth.get(), *ufo, run,
	                       hasGates, gates[1].x, gates[1].y, turretArray);

	WorldGen::spawnInitialPlanets(worldWidth, worldHeight, tileMap.get(),
	                              redPlanetSprite.get(), purplePlanetSprite.get(),
	                              *ship, earth.get(), *ufo, planetArray);
	WorldGen::spawnInitialAsteroids(worldWidth, worldHeight, tileMap.get(),
	                                asteroidSprite.get(), *ship, earth.get(), ufo.get(),
	                                run, asteroidArray);
	redPlanetCooldown = static_cast<int>((2500 + (nextRandom() % 1500)) * GameSettings::planetSpawnMult());

	if(run.sector)
	{
		for(int i = 0; i < 2; ++i)
		{
			wells[i].x = worldWidth * (i ? .68f : .32f);
			wells[i].y = worldHeight * (i ? .58f : .38f);
		}
		pursuer.x = static_cast<float>(worldWidth - 180);
		pursuer.y = worldHeight / 2.0f;
		nextObjective();
	}
}

void StateGame::buildGates()
{
	int gx = 4 + nextRandom() % 3;
	int gy = 5 + nextRandom() % 3;
	int sx = 14 + nextRandom() % 2;
	int sy = tileMap->height() - 3;
	gates[0].x = (gx + 0.5f) * TILE_SIZE;
	gates[0].y = (gy + 0.5f) * TILE_SIZE;
	gates[0].label.reset(new Text(UI_FONT, "ATALHO", 16, 0, {255, 186, 94, 255}));
	gates[1].x = (sx + 0.5f) * TILE_SIZE;
	gates[1].y = (sy + 0.5f) * TILE_SIZE;
	gates[1].label.reset(new Text(UI_FONT, "ESCUDO", 16, 0, {87, 233, 247, 255}));

	for(int dx = -1; dx <= 1; ++dx)
		for(int dy = -1; dy <= 1; ++dy)
		{
			if(tileMap->inBounds(gx + dx, gy + dy, 1))
				tileMap->at(gx + dx, gy + dy, 1) = 0;
			if(tileMap->inBounds(sx + dx, sy + dy, 1))
				tileMap->at(sx + dx, sy + dy, 1) = 0;
		}
	for(int i = -1; i <= 1; ++i)
		if(tileMap->inBounds(sx + i, sy - 2, 1))
			tileMap->at(sx + i, sy - 2, 1) = 1;

	if(tileMap->inBounds(gx - 2, gy, 1))
		tileMap->at(gx - 2, gy, 1) = 1;
	std::unique_ptr<Sprite> ts(new Sprite("img/Torreta.png"));
	turretArray.emplace_back(new Turret(std::move(ts),
	                                    gates[0].x - 2 * TILE_SIZE - 16, gates[0].y - 16));
}

void StateGame::checkGates()
{
	if(run.sector || !earth || gatePassed || !ship)
		return;
	for(int i = 0; i < 2; ++i)
	{
		if(WorldGen::distanceBetween(ship->x + ship->w/2, ship->y + ship->h/2,
		                             gates[i].x, gates[i].y) > GATE_RADIUS)
			continue;
		gatePassed = true;
		effects.burst(gates[i].x, gates[i].y, 42, i ? 0x57E9F7 : 0xFFBA5E);
		if(i == 1 && ship->getShieldTime() < 4000)
			ship->setShield(4000);
		sfxPickup->play(0);
		floaters.toast(i == 1 ? "Escudo ativo! Siga para a Terra" : "Atalho aberto! Siga para a Terra");
		break;
	}
}

void StateGame::keepShipInBounds()
{
	if(ship)
		ship->constrain(worldWidth, worldHeight);
}

// ------------------------------------------------------------------ pontuacao

void StateGame::addKillScore(int base, float x, float y)
{
	++comboStreak;
	if(comboStreak > bestStreak)
		bestStreak = comboStreak;
	comboTimer = (gameTimeMs < 60000) ? 4000 : 3000;

	comboMult = 1.0f + 0.25f * (comboStreak - 1);
	if(comboMult > 3.0f)
		comboMult = 3.0f;

	if(run.level[Expedition::RECYCLE])
		fuel = fminf(100, fuel + run.level[Expedition::RECYCLE]*2 + (run.level[Expedition::MAGNET] ? 2 : 0));
	if(run.sector)
	{
		if(!run.ready) run.charge += 2000;
		if(beam.scrap.size() >= 16) beam.scrap.erase(beam.scrap.begin());
		beam.scrap.push_back({x,y,12000});
	}
	int pontos = static_cast<int>(base * comboMult) * (run.route == Expedition::DANGER ? 2 : 1);
	if(run.sector)
	{
		pontos += pontos*(run.wanted.rank-1+run.level[Expedition::RISK])/4;
		provoke(base >= 300 ? 3 : 1);
		if(ship && ship->hp > 0) ship->hp = (std::min)(100,ship->hp+run.level[Expedition::REPAIR]);
		projectiles.discharge(x,y,3*run.level[Expedition::CHAIN]);
	}
	score += pontos;

	char buf[24];
	snprintf(buf, sizeof(buf), "+%d", pontos);
	floaters.add(buf, x, y, makeColor(255, 230, 130), false, 900);

	if(comboMult >= 3.0f)
		tryAch(ACH_COMBO);
}

void StateGame::spawnDrop(float x, float y, int chancePercent)
{
	if(nextRandom() % 100 >= chancePercent)
		return;
	if(powerUpArray.size() >= 4)
		return;

	int kind = nextRandom() % 4;
	int pw = powerUpSprites[kind]->getRenderWidth();
	int ph = powerUpSprites[kind]->getRenderHeight();

	float px = static_cast<float>(WorldGen::clampi(static_cast<int>(x), 0, worldWidth - pw));
	float py = static_cast<float>(WorldGen::clampi(static_cast<int>(y), 0, worldHeight - ph));

	powerUpArray.emplace_back(new PowerUp(powerUpSprites[kind].get(), px, py, kind));
}

void StateGame::tryAch(int id)
{
	if(PlayStats::unlockAch(id))
	{
		floaters.toast("CONQUISTA: " + string(PlayStats::achName(id)));
		if(sfxPickup)
			sfxPickup->play(0);
	}
}

void StateGame::checkAchievements()
{
	if(GameSettings::gameMode() == MODE_PTS && gameTimeMs >= 60000)
		tryAch(ACH_MINUTE);

	if(PlayStats::totalPlanets() + destroyedCount >= 50)
		tryAch(ACH_50);
}

// --------------------------------------------------------------------- chefe

void StateGame::updateUfoBehavior(int dt)
{
	if(chainTimer > 0)
	{
		chainTimer -= dt;
		chainTick -= dt;
		if(chainTick <= 0 && chainTimer > 0)
		{
			chainTick = 170;
			boomX = chainX + effects.scatter();
			boomY = chainY + effects.scatter();
			explode();
			sfx->play(0);
			if(shakeTime < 300)
				shakeTime = 300;
		}
	}

	if(!ufo)
	{
		if(ufoRespawnTimer > 0)
		{
			ufoRespawnTimer -= dt;
			if(ufoRespawnTimer <= 0)
				respawnUfo();
		}
		return;
	}

	if(!ship)
		return;

	int fase = (ufo->hp * 3 > ufo->maxHp * 2) ? 1 : (ufo->hp * 3 > ufo->maxHp) ? 2 : 3;
	float chase = 0.22f + 0.14f * (gameTimeMs / 120000.0f);
	if(chase > 0.36f)
		chase = 0.36f;
	chase += 0.03f * (wave - 1);
	if(run.sector)
	{
		if(run.sector == 5) fase = (std::max)(2, fase);
		chase = (.128f + .014f*run.sector + (run.sector == 5 ? .045f : 0))*run.risk();
	}
	chase *= (fase == 2) ? 1.1f : (fase == 3) ? 1.22f : 1.0f;
	chase *= GameSettings::chaseMult();
	if(chase > 0.33f)
		chase = 0.33f;

	bool distracted = run.echoMs > 0 && run.level[Expedition::CLONE];
	ufo->setChaseTarget(distracted ? static_cast<GameObject*>(&echo) : static_cast<GameObject*>(ship.get()));
	if(fleet.specialAttack(dt, distracted ? echo.x : ship->x + ship->w/2,
	                       distracted ? echo.y : ship->y + ship->h/2,
	                       *ufo, run, worldWidth, worldHeight, projectiles, effects))
		return;
	ufo->setChaseSpeed(run.retreatMs > 0 ? 0 : chase);
	ufo->update(dt);

	float ux = ufo->x + ufo->w/2;
	float uy = ufo->y + ufo->h/2;
	float sx = distracted ? echo.x : ship->x + ship->w/2;
	float sy = distracted ? echo.y : ship->y + ship->h/2;

	if(fase >= 2)
	{
		ufoShootTimer -= dt;
		if(ufoShootTimer <= 0)
		{
			if(fase == 3)
			{
				int danoTiro = GameSettings::enemyShotDamage();
				projectiles.addEnemyShot(ux, uy, sx, sy, 0.30f, danoTiro, -20);
				projectiles.addEnemyShot(ux, uy, sx, sy, 0.30f, danoTiro, 0);
				projectiles.addEnemyShot(ux, uy, sx, sy, 0.30f, danoTiro, 20);
				ufoShootTimer = static_cast<int>(1600 * GameSettings::enemyShotMult());
			}
			else
			{
				projectiles.addEnemyShot(ux, uy, sx, sy, 0.28f, GameSettings::enemyShotDamage(), 0);
				ufoShootTimer = static_cast<int>(2300 * GameSettings::enemyShotMult());
			}
		}
	}
	else
		ufoShootTimer = static_cast<int>(2300 * GameSettings::enemyShotMult());

	if(fase == 3)
	{
		ufoSummonTimer -= dt;
		if(ufoSummonTimer <= 0)
		{
			if(planetArray.size() < 14)
				addPlanet();
			ufoSummonTimer = 12000;
		}
	}
	else
		ufoSummonTimer = 12000;
}

void StateGame::killUfo()
{
	if(!ufo)
		return;

	float ux = ufo->x + ufo->w/2;
	float uy = ufo->y + ufo->h/2;

	bossImpact(ux,uy);
	addKillScore(300 * wave, ux, uy);
	floaters.toast("UFO DESTRUÍDO!");
	++ufosKilledThisRun;
	if(fleet.currentAttack().kind == FleetDirector::REGENT) radio.react(FlightRadio::REGENT_DOWN);
	else if(ufosKilledThisRun == 1) radio.react(FlightRadio::FIRST_UFO);
	++wave;
	tryAch(ACH_HUNT);

	chainTimer = 800;
	chainTick = 0;
	chainX = ux;
	chainY = uy;
	if(shakeTime < 700)
		shakeTime = 700;

	int tipos[2] = {PowerUp::FUEL, PowerUp::ESCUDO};
	for(int i = 0; i < 2; ++i)
	{
		makeRoomForItem();
		int pw = powerUpSprites[tipos[i]]->getRenderWidth();
		int ph = powerUpSprites[tipos[i]]->getRenderHeight();
		float px = static_cast<float>(WorldGen::clampi(static_cast<int>(ux + (i == 0 ? -40.0f : 40.0f)), 0, worldWidth - pw));
		float py = static_cast<float>(WorldGen::clampi(static_cast<int>(uy), 0, worldHeight - ph));
		powerUpArray.emplace_back(new PowerUp(powerUpSprites[tipos[i]].get(), px, py, tipos[i]));
	}
	floaters.add("RECOMPENSA!", ux, uy - 60.0f, makeColor(130, 255, 160), false, 1200);

	ufo.reset();
	hud->setBossLife(0, 0, wave);
	ufoRespawnTimer = fleet.currentAttack().kind == FleetDirector::REGENT ? 0 : (run.sector ? 13000 : 6500);
	if(run.sector && !run.ready) run.charge += 8000;
	run.draft();
	openChoice();
}

void StateGame::respawnUfo()
{
	if(!ship)
		return;

	ufo.reset(new FollowerObject(ufoSprite.get(), 0, 0));
	ufo->setHitbox(80, 48);
	ufo->setAutonomous(true);
	ufo->setChaseTarget(ship.get());
	fleet.prepareBoss(run);
	record.foes |= 1<<fleet.currentAttack().kind;
	ufo->maxHp = fleet.bossHP(run.sector, wave);
	ufo->hp = ufo->maxHp;

	WorldGen::SpawnPoint pos = WorldGen::pickUfoRespawn(
		worldWidth, worldHeight, *ship, earth.get(), ufoSprite->getRenderWidth());
	ufo->x = pos.x - ufo->w/2;
	ufo->y = pos.y - ufo->h/2;
	hud->setBossLife(ufo->hp, ufo->maxHp, wave, fleet.bossName(run.sector));

	if(run.sector) floaters.toast(string(fleet.bossName(run.sector)) + " em aproximação!");
	else floaters.toast("ONDA " + to_string(wave) + ": o UFO voltou mais forte!");
}

// -------------------------------------------------------------------- torres

void StateGame::updateTurrets(int dt)
{
	for(const auto &t : turretArray)
	{
		t->update(dt);
		if(!ship)
			continue;

		float tcx = t->x + t->w/2;
		float tcy = t->y + t->h/2;
		float scx = ship->x + ship->w/2;
		float scy = ship->y + ship->h/2;

		t->aimAt(scx, scy);

		if(t->cooldown <= 0 && WorldGen::distanceBetween(tcx, tcy, scx, scy) < 560.0f &&
		   ProjectileSystem::lineIsClear(tileMap.get(), tcx, tcy, scx, scy))
		{
			projectiles.addEnemyShot(tcx, tcy, scx, scy, 0.34f, GameSettings::enemyShotDamage(), 0);
			t->cooldown = static_cast<int>(2300 * GameSettings::enemyShotMult());
		}
	}
}

void StateGame::updateTutorial()
{
	if(!ship || returnState == STATE_WINLOSE)
		return;

	if(floaters.toastActive() || gameTimeMs > 12000)
		return;
	if(!tutThrustShown && !tutThrustDone && gameTimeMs >= 1900)
	{
		tutThrustShown = true;
		floaters.toast("W acelera   |   S freia e dá ré");
	}
	else if(!tutTurnShown && !tutTurnDone && gameTimeMs >= 2500)
	{
		tutTurnShown = true;
		floaters.toast("Gire com A e D para mudar de direção");
	}
	else if(!tutShotShown && gameTimeMs >= 3200 && (!earth || !tutShotDone))
	{
		tutShotShown = true;
		floaters.toast(earth ? "ESPAÇO ou Mouse 1 para atirar" : "Mire no UFO e use S + ESPAÇO para atirar de ré");
	}
}

void StateGame::explode()
{
	boomActive = true;
	boom->restart();
	effects.burst(boomX, boomY, 38, 0xFF924E);
}

void StateGame::damageShip(int amount, const char *cause)
{
	if(!ship || ship->hp <= 0)
		return;
	effects.burst(ship->x + ship->w/2, ship->y + ship->h/2, 15, 0xFF7752);
	if(amount > 0) InputManager::getInstance().rumble(65,110);
	record.damage += (std::min)(ship->hp,amount);
	ship->hp -= amount;
	hud->setLife(ship->hp);
	tookDamage = true;
	if(ship->hp <= 0)
		PlayStats::lastResult() = cause;
}

// ------------------------------------------------------------------ combustivel

void StateGame::makeRoomForItem()
{
	if(powerUpArray.size() < 6)
		return;
	auto oldest = std::find_if(powerUpArray.begin(), powerUpArray.end(),
		[](const std::unique_ptr<PowerUp> &item) { return item->kind != PowerUp::FUEL; });
	if(oldest == powerUpArray.end())
		oldest = powerUpArray.begin();
	powerUpArray.erase(oldest);
}

PowerUp *StateGame::nearestFuel() const
{
	if(!ship)
		return NULL;
	PowerUp *nearest = NULL;
	float best = 1e9f;
	for(const auto &item : powerUpArray)
	{
		if(item->kind != PowerUp::FUEL)
			continue;
		float d = WorldGen::distanceBetween(ship->x + ship->w/2, ship->y + ship->h/2,
		                                    item->x + item->w/2, item->y + item->h/2);
		if(d < best)
		{
			best = d;
			nearest = item.get();
		}
	}
	return nearest;
}

void StateGame::supplyReserve()
{
	if(nearestFuel() || !ship)
		return;
	makeRoomForItem();
	Sprite *sprite = powerUpSprites[PowerUp::FUEL].get();
	float cx = ship->x + ship->w/2;
	float cy = ship->y + ship->h/2;
	cx += cx < Camera::getInstance().getX() + Camera::getInstance().width()/2 ? 320 : -320;
	cy += cy < Camera::getInstance().getY() + Camera::getInstance().height()/2 ? 110 : -110;
	cx = fmaxf(72, fminf(cx, static_cast<float>(worldWidth - 72)));
	cy = fmaxf(90, fminf(cy, static_cast<float>(worldHeight - 90)));
	powerUpArray.emplace_back(new PowerUp(sprite, cx - sprite->getRenderWidth()/2,
	                                      cy - sprite->getRenderHeight()/2, PowerUp::FUEL));
}

void StateGame::updateFuel(int dt)
{
	float drain = GameSettings::fuelDrainPerSec() * (run.passenger ? 1.4f : 1.f);
	drain *= (1-.12f*run.level[Expedition::ECONOMY])*(1+.20f*run.level[Expedition::OVERDRIVE]);
	if(run.contract == Hangar::VACUUM) drain *= 1.5f;
	fuel = fmaxf(0, fuel - drain * dt / 1000.0f);
	hud->setFuel(static_cast<int>(ceilf(fuel)));
	if(fuel <= 25)
	{
		supplyReserve();
		if(!fuelLowAnnounced && fuel > 0)
		{
			floaters.toast("Reserva! Siga o losango amarelo");
			reserveSound->play(0);
		}
		fuelLowAnnounced = true;
	}
	else
		fuelLowAnnounced = false;

	if(fuel > 0)
	{
		fuelAnnounced = false;
		fuelDamageTimer = 0;
		return;
	}
	if(!fuelAnnounced)
	{
		fuelAnnounced = true;
		floaters.toast("Sem combustível! -3 de vida por segundo");
		return;
	}

	fuelDamageTimer += dt;
	if(fuelDamageTimer >= 1000)
	{
		fuelDamageTimer -= 1000;
		damageShip(3, "Pane por falta de combustível");
		if(ship)
			floaters.add("-3", ship->x + ship->w/2, ship->y, makeColor(255, 90, 90), false, 800);
	}
}

void StateGame::updateSurvivalScore(int dt)
{
	survivalTimer += dt;
	while(survivalTimer >= 10000)
	{
		survivalTimer -= 10000;
		score += 10;
	}
}

void StateGame::clearSector()
{
	tileMap.reset();
	for(auto &gate : gates)
		gate.label.reset();
	earth.reset();
	moon.reset();
	planetArray.clear();
	mineArray.clear();
	asteroidArray.clear();
	turretArray.clear();
	powerUpArray.clear();
	ufo.reset();
	ship.reset();
	projectiles.clearSector();
	fleet.resetSector();
}

int StateGame::unload()
{
	if(shipSprite) InputManager::getInstance().rumble(0,0);
	cinema = Cinema();
	clearSector();
	tileSet.reset();
	redPlanetSprite.reset();
	purplePlanetSprite.reset();
	mineSprite.reset();
	asteroidSprite.reset();
	earthSprite.reset();
	moonSprite.reset();
	floaters.clear();

	for(auto &s : powerUpSprites)
		s.reset();

	ufoSprite.reset();
	shipSprite.reset();
	boomActive = false;
	boom.reset();
	hud.reset();
	targetLabel.reset();
	beamLabel.reset();
	bonusLabel.reset();
	sectorTip.reset();
	loadout.reset();
	wantedLabel.reset();
	pursuitTip.reset();
	wantedTitle.reset();
	for(auto &m : evolutions) m.reset();
	for(auto &m : modules) m.reset();

	sfxPickup.reset();
	sfxEngine.reset();
	soundtrack.stop();
	radio.stop();
	dashSound.reset();
	installSound.reset();
	jumpSound.reset();
	reserveSound.reset();
	music.reset();
	sfx.reset();

	Camera::getInstance().unBind();
	Camera::getInstance().clearBounds();

	return returnStack;
}

void StateGame::checkCollision(int /*dt*/)
{
	for(auto it = powerUpArray.begin(); it != powerUpArray.end(); )
	{
		if(ship && (*it)->collidesWith(ship.get()))
		{
			char msg[32];
			switch((*it)->kind)
			{
				case PowerUp::VIDA:
					ship->hp = (ship->hp + 20 > 100) ? 100 : ship->hp + 20;
					snprintf(msg, sizeof(msg), "+20 VIDA");
					break;
				case PowerUp::ESCUDO:
					ship->setShield(6000);
					snprintf(msg, sizeof(msg), "ESCUDO!");
					break;
				case PowerUp::TURBO:
					ship->setBoost(BOOST_MULT, BOOST_TIME);
					snprintf(msg, sizeof(msg), "TURBO!");
					break;
				default:
					fuel = fminf(100.0f, fuel + 40.0f);
					hud->setFuel(static_cast<int>(ceilf(fuel)));
					snprintf(msg, sizeof(msg), "+40%% COMB.");
					break;
			}
			hud->setLife(ship->hp);
			sfxPickup->play(0);
			effects.burst(ship->x + ship->w/2, ship->y + ship->h/2, 26, 0x56EAC6);
			floaters.add(msg, (*it)->x + (*it)->w/2, (*it)->y, makeColor(130, 255, 160), false, 1000);
			it = powerUpArray.erase(it);
		}
		else
			++it;
	}

	if(!ship)
		return;

	float mult = GameSettings::damageMult();
	float scx = ship->x + ship->w/2;
	float scy = ship->y + ship->h/2;

	for(const auto &ast : asteroidArray)
	{
		if(!ast->collidesWith(ship.get()))
			continue;
		if(invulnTime > 0 || ship->getShieldTime() > 0)
			continue;

		int dano = (std::max)(1, static_cast<int>(ASTEROID_COLLISION_DAMAGE * mult));
		dano = collisionCost(dano);
		damageShip(dano, "Asteroide");
		invulnTime = 800;
		shakeTime = 100;

		char buf[16];
		snprintf(buf, sizeof(buf), "-%d", dano);
		floaters.add(buf, scx, scy, makeColor(255, 150, 120), false, 700);
	}

	auto &bullets = projectiles.allBullets();
	for(auto b = bullets.begin(); b != bullets.end(); )
	{
		if(b->enemy && run.vortexMs && hypotf(b->x-scx,b->y-scy) <= 119)
		{
			effects.burst(b->x,b->y,7,0xBD9DFF);
			b = bullets.erase(b);
			continue;
		}
		if(b->enemy && ProjectileSystem::hitTest(*b, *ship))
		{
			if(run.moonBlocks && ship->getShieldTime() <= 0 && invulnTime <= 0)
			{
				--run.moonBlocks;
				effects.burst(b->x,b->y,12,0xC29AFF);
				b = bullets.erase(b);
				continue;
			}
			if(ship->getShieldTime() <= 0 && beam.rocks)
			{
				--beam.rocks;
				effects.burst(b->x,b->y,18,0xFBB77F);
				b = bullets.erase(b);
				continue;
			}
			if(ship->getShieldTime() > 0)
			{
				b = bullets.erase(b);
				continue;
			}
			if(invulnTime <= 0)
			{
				b->damage += 2*run.level[Expedition::RISK];
				damageShip(b->damage, "Tiro inimigo");
				sfx->play(0);
				invulnTime = 800;
				shakeTime = 250;

				char buf[16];
				snprintf(buf, sizeof(buf), "-%d", b->damage);
				floaters.add(buf, scx, scy, makeColor(255, 90, 90), false, 900);

				b = bullets.erase(b);
				continue;
			}
		}
		++b;
	}

	for(auto it = planetArray.begin(); it != planetArray.end(); )
	{
		if((*it)->collidesWith(ship.get()) && invulnTime <= 0 && ship->getShieldTime() <= 0)
		{
			PlanetRed *p = it->get();
			boomX = p->x + p->w/2;
			boomY = p->y + p->h/2;
			explode();

			int dano = collisionCost(static_cast<int>(p->dano * mult));
			damageShip(dano, "Colisão com planeta");
			destroyedCount++;
			addKillScore((p->valor + 1) / 2, p->x + p->w/2, p->y);
			spawnDrop(p->x + p->w/2, p->y + p->h/2, p->dropChance);
			sfx->play(0);
			invulnTime = 800;
			shakeTime = 250;

			char buf[16];
			snprintf(buf, sizeof(buf), "-%d", dano);
			floaters.add(buf, scx, scy, makeColor(255, 90, 90), false, 900);

			it = planetArray.erase(it);
		}
		else
			++it;
	}

	for(const auto &mine : mineArray)
	{
		float mdx = mine->x + mine->w/2 - scx;
		float mdy = mine->y + mine->h/2 - scy;
		if(mdx*mdx + mdy*mdy < 110.0f * 110.0f && mine->fuse < 0)
		{
			mine->fuse = 600;
			floaters.add("!", mine->x + mine->w/2, mine->y, makeColor(255, 90, 90), false, 600);
		}
		if(mine->collidesWith(ship.get()))
			mine->fuse = 0;
	}

	for(size_t i = 0; i < mineArray.size(); )
	{
		if(mineArray[i]->fuse == 0)
		{
			detonateMine(i);
			i = 0;
		}
		else
			++i;
	}

	if(moon && moon->collidesWith(ship.get()) && invulnTime <= 0 && ship->getShieldTime() <= 0)
	{
		boomX = moon->x + moon->w/2;
		boomY = moon->y + moon->h/2;
		explode();

		int dano = collisionCost(static_cast<int>(MOON_COLLISION_DAMAGE * mult));
		damageShip(dano, "Colisão com a Lua");
		sfx->play(0);
		invulnTime = 800;
		shakeTime = 250;

		char buf[16];
		snprintf(buf, sizeof(buf), "-%d", dano);
		floaters.add(buf, scx, scy, makeColor(255, 90, 90), false, 900);
	}

	if(ufo && ship->collidesWith(ufo.get()) && invulnTime <= 0 && ship->getShieldTime() <= 0)
	{
		boomX = ufo->x + ufo->w/2;
		boomY = ufo->y + ufo->h/2;
		explode();

		int dano = static_cast<int>(UFO_COLLISION_DAMAGE * mult);
		if(run.sector)
		{
			dano = static_cast<int>(12 * mult);
			run.retreatMs = 2100;
		}
		dano = collisionCost(dano);
		damageShip(dano, "Colisão com o UFO");
		sfx->play(0);
		invulnTime = 800;
		shakeTime = 250;

		char buf[16];
		snprintf(buf, sizeof(buf), "-%d", dano);
		floaters.add(buf, scx, scy, makeColor(255, 90, 90), false, 900);
	}

	if(ship->hp <= 0)
	{
		ship->hp = 0;
		endGame(false);
		return;
	}

	if(earth && run.panel == Expedition::FLIGHT && ship->collidesWith(earth.get()))
	{
		if(gatePassed)
			endGame(true);
		else if(!earthWarning)
		{
			if(!run.sector) floaters.toast("Pouse depois de cruzar um portal!");
			else floaters.toast(ufo ? "Derrote o Regente antes de pousar!" : "Intercepte os invasores antes de pousar!");
			earthWarning = true;
		}
	}
}

void StateGame::updateBullets(int dt)
{
	projectiles.updateImpacts(dt);
	projectiles.releaseDischarges();

	auto &bullets = projectiles.allBullets();
	for(auto it = bullets.begin(); it != bullets.end(); )
	{
		bool remove = projectiles.advanceAndCheckWall(*it, dt, tileMap.get(), effects, run.level[Expedition::CHRONO]);
		if(!remove && !it->enemy && run.wanted.motherHP > 0)
			remove = hitMother(*it);

		if(!remove && !it->enemy)
		{
			remove = fleet.hitDrone(it->x, it->y, effects,
				[this](bool gunner, float dx, float dy) {
					addKillScore(gunner ? 40 : 20, dx, dy);
					spawnDrop(dx, dy, 35);
					++destroyedCount;
				}, it->damage);
		}

		if(!remove && !it->enemy)
		{
			for(auto p = planetArray.begin(); p != planetArray.end(); ++p)
			{
				if(ProjectileSystem::hitTest(*it, **p))
				{
					(*p)->hp -= it->damage;
					if((*p)->hp <= 0)
					{
						PlanetRed *pr = p->get();
						boomX = pr->x + pr->w/2;
						boomY = pr->y + pr->h/2;
						explode();
						sfx->play(0);
						destroyedCount++;
						addKillScore(pr->valor, pr->x + pr->w/2, pr->y);
						spawnDrop(pr->x + pr->w/2, pr->y + pr->h/2, pr->dropChance);
						planetArray.erase(p);
					}
					remove = true;
					break;
				}
			}
		}

		if(!remove && !it->enemy)
		{
			for(auto t = turretArray.begin(); t != turretArray.end(); ++t)
			{
				if(ProjectileSystem::hitTest(*it, **t))
				{
					(*t)->hp -= it->damage;
					if((*t)->hp <= 0)
					{
						boomX = (*t)->x + (*t)->w/2;
						boomY = (*t)->y + (*t)->h/2;
						explode();
						sfx->play(0);
						addKillScore(30, (*t)->x + (*t)->w/2, (*t)->y);
						spawnDrop((*t)->x + (*t)->w/2, (*t)->y + (*t)->h/2, 40);
						turretArray.erase(t);
					}
					remove = true;
					break;
				}
			}
		}

		if(!remove && !it->enemy)
		{
			for(auto m = mineArray.begin(); m != mineArray.end(); ++m)
			{
				if(ProjectileSystem::hitTest(*it, **m))
				{
					boomX = (*m)->x + (*m)->w/2;
					boomY = (*m)->y + (*m)->h/2;
					explode();
					sfx->play(0);
					destroyedCount++;
					addKillScore(15, (*m)->x + (*m)->w/2, (*m)->y);
					spawnDrop((*m)->x + (*m)->w/2, (*m)->y + (*m)->h/2, 25);
					mineArray.erase(m);
					remove = true;
					break;
				}
			}
		}

		bool openedPanel = false;
		if(!remove && !it->enemy && ufo && ProjectileSystem::hitTest(*it, *ufo))
		{
			ufo->hp -= it->damage;
			if(ufo->hp > 0) effects.debris(it->x,it->y,2);
			if(ufo->hp <= 0)
			{
				killUfo();
				openedPanel = run.panel != Expedition::FLIGHT;
			}
			remove = true;
		}

		if(remove)
			it = bullets.erase(it);
		else
			++it;

		if(openedPanel)
			break;
	}
}

void StateGame::addPlanet()
{
	if(!ship)
		return;

	float sx = ship->x + ship->w/2;
	float sy = ship->y + ship->h/2;

	bool roxo = (nextRandom() % 100 < 25);
	Sprite *sprite = roxo ? purplePlanetSprite.get() : redPlanetSprite.get();
	int planetW = sprite->getRenderWidth();
	int planetH = sprite->getRenderHeight();

	WorldGen::VisibleArea area = WorldGen::visibleSpawnArea(worldWidth, worldHeight, planetW, planetH);
	int planetX = area.minX + nextRandom() % (area.maxX - area.minX + 1);
	int planetY = area.minY + nextRandom() % (area.maxY - area.minY + 1);
	for(int tentativa = 0; tentativa < 20; ++tentativa)
	{
		planetX = area.minX + nextRandom() % (area.maxX - area.minX + 1);
		planetY = area.minY + nextRandom() % (area.maxY - area.minY + 1);

		float dx = planetX + planetW/2.0f - sx;
		float dy = planetY + planetH/2.0f - sy;
		if(sqrtf(dx*dx + dy*dy) > 260.0f && !tileMap->solidAt(planetX + planetW/2.0f, planetY + planetH/2.0f))
			break;
	}

	if((run.sector ? run.elapsed : gameTimeMs) > 45000 && mineArray.size() < 4 && (nextRandom() % 100 < 15))
	{
		spawnMineAt(planetX, planetY);
		return;
	}

	planetArray.emplace_back(new PlanetRed(sprite, static_cast<float>(planetX), static_cast<float>(planetY),
	                                       roxo ? 4 : 2, static_cast<float>(worldWidth),
	                                       static_cast<float>(worldHeight),
	                                       roxo ? 25 : 10, roxo ? 60 : 20,
	                                       roxo ? 0.55f : 1.0f, tileMap.get(),
	                                       roxo ? 8 : 5));
}

void StateGame::spawnMineAt(int px, int py)
{
	int mineW = mineSprite->getRenderWidth();
	int mineH = mineSprite->getRenderHeight();
	int mx = WorldGen::clampi(px, 0, worldWidth - mineW);
	int my = WorldGen::clampi(py, 0, worldHeight - mineH);
	mineArray.emplace_back(new Mine(mineSprite.get(), static_cast<float>(mx), static_cast<float>(my),
	                                static_cast<float>(worldWidth), static_cast<float>(worldHeight),
	                                tileMap.get()));
}

void StateGame::detonateMine(size_t index)
{
	Mine *m = mineArray[index].get();
	float ux = m->x + m->w/2;
	float uy = m->y + m->h/2;

	boomX = ux;
	boomY = uy;
	explode();
	sfx->play(0);
	if(shakeTime < 250)
		shakeTime = 250;

	destroyedCount++;
	addKillScore(15, ux, uy);
	spawnDrop(ux, uy, 25);

	for(size_t i = 0; i < mineArray.size(); ++i)
	{
		if(i == index || mineArray[i]->fuse == 0)
			continue;
		float odx = mineArray[i]->x + mineArray[i]->w/2 - ux;
		float ody = mineArray[i]->y + mineArray[i]->h/2 - uy;
		if(odx*odx + ody*ody < 140.0f * 140.0f)
		{
			if(mineArray[i]->fuse < 0 || mineArray[i]->fuse > 150)
				mineArray[i]->fuse = 150;
		}
	}

	if(ship)
	{
		float sdx = ship->x + ship->w/2 - ux;
		float sdy = ship->y + ship->h/2 - uy;
		if(sdx*sdx + sdy*sdy < 130.0f * 130.0f &&
		   invulnTime <= 0 && ship->getShieldTime() <= 0)
		{
			int dano = static_cast<int>(m->dano * GameSettings::damageMult());
			damageShip(dano, "Explosão de mina");
			invulnTime = 800;
			shakeTime = 250;

			char buf[16];
			snprintf(buf, sizeof(buf), "-%d", dano);
			floaters.add(buf, ship->x + ship->w/2, ship->y + ship->h/2, makeColor(255, 90, 90), false, 900);
		}
	}

	mineArray.erase(mineArray.begin() + static_cast<ptrdiff_t>(index));
}

int StateGame::nextPlanetInterval()
{
	int base = 4200 - 20 * ((run.sector ? run.elapsed : gameTimeMs) / 1000);
	if(base < 1300)
		base = 1300;

	int variacao = base / 5;
	int intervalo = base - variacao + (nextRandom() % (2 * variacao + 1));

	return static_cast<int>(intervalo * GameSettings::planetSpawnMult() / run.risk());
}

void StateGame::spawnPowerUp()
{
	if(powerUpArray.size() >= 2)
	{
		powerUpCooldown = 2000;
		auto old = std::find_if(powerUpArray.begin(), powerUpArray.end(),
			[this](const std::unique_ptr<PowerUp> &item) {
				return item->bobT >= 15000 && (item->kind != PowerUp::FUEL || fuel > 25);
			});
		if(old == powerUpArray.end())
			return;
		powerUpArray.erase(old);
	}

	powerUpCooldown = static_cast<int>((15000 + (nextRandom() % 10000)) / run.risk());
	if(!ship)
		return;

	float sx = ship->x + ship->w/2;
	float sy = ship->y + ship->h/2;

	int kind = nextRandom() % 4;
	int powerW = powerUpSprites[kind]->getRenderWidth();
	int powerH = powerUpSprites[kind]->getRenderHeight();

	WorldGen::VisibleArea area = WorldGen::visibleSpawnArea(worldWidth, worldHeight, powerW, powerH);
	int px = area.minX + nextRandom() % (area.maxX - area.minX + 1);
	int py = area.minY + nextRandom() % (area.maxY - area.minY + 1);
	for(int tentativa = 0; tentativa < 20; ++tentativa)
	{
		px = area.minX + nextRandom() % (area.maxX - area.minX + 1);
		py = area.minY + nextRandom() % (area.maxY - area.minY + 1);

		float dx = px - sx;
		float dy = py - sy;
		if(sqrtf(dx*dx + dy*dy) > 300.0f)
			break;
	}

	powerUpArray.emplace_back(new PowerUp(powerUpSprites[kind].get(), static_cast<float>(px),
	                                      static_cast<float>(py), kind));
}

void StateGame::observeFleet()
{
	for(const auto &d : fleet.allDrones())
	{
		int id = d.role == FleetDirector::PATROL ? (d.gunner ? FlightLog::GUNNER : FlightLog::SEEKER)
		         : d.role == FleetDirector::INTERCEPTOR ? FlightLog::INTERCEPTOR
		         : d.role == FleetDirector::HUNTER ? FlightLog::HUNTER : FlightLog::ELITE;
		record.foes |= 1<<id;
	}
	if(run.wanted.motherHP) record.foes |= 1<<FlightLog::MOTHER;
}

void StateGame::finishLog(bool won, int points)
{
	record.won = won;
	record.ms = gameTimeMs;
	record.points = points;
	record.kills = destroyedCount;
	record.ufos = ufosKilledThisRun;
	record.combo = bestStreak;
	record.hull = run.hull;
	record.sector = run.sector;
	record.levels = run.level;
	auto &book = PlayStats::logbook();
	book.finish(record,PlayStats::runWeek());
	if(won && record.code.mode == MODE_TRAV && gameTimeMs > 0)
	{
		int best = PlayStats::bestTime(record.code.seed);
		if(best <= 0 || gameTimeMs < best || (best == gameTimeMs && !ghost))
		{
			recording.sample(gameTimeMs,ship->x+ship->w/2,ship->y+ship->h/2,ship->getRotation(),true);
			ghost = nullptr;
			auto &list = book.ghosts;
			list.erase(std::remove_if(list.begin(),list.end(),[this](const Ghost &g) {
				return g.code == recording.code;
			}),list.end());
			list.insert(list.begin(),std::move(recording));
			if(list.size() > 8) list.pop_back();
		}
	}
}

void StateGame::endGame(bool win)
{
	if(returnState == STATE_WINLOSE)
		return;

	if(win && run.sector)
		score += run.passenger ? 600 : run.event == Expedition::STALKER ? 800 : 0;
	if(win)
	{
		if(GameSettings::gameMode() == MODE_PTS)
			tryAch(ACH_SURV);
		else
			tryAch(ACH_EARTH);
		if(!tookDamage && earth)
			tryAch(ACH_NODMG);
	}

	int scoreFinal = score + (win ? 500 : 0);

	PlayStats::lastTimeMs() = gameTimeMs;
	PlayStats::lastDestroyed() = destroyedCount;
	PlayStats::lastScore() = scoreFinal;
	PlayStats::lastWave() = wave;
	PlayStats::lastCombo() = bestStreak;
	if(run.sector)
	{
		string outcome = win ? "Terra alcançada" : PlayStats::lastResult();
		PlayStats::lastResult() = outcome + "   /   Setor " + to_string(run.sector) +
		                          " de 6   /   Melhorias " + to_string(run.acquired);
	}
	else if(win && earth)
	{
		string medal = !tookDamage && gameTimeMs <= 5500 ? "OURO" :
		               (!tookDamage || gameTimeMs <= 9000 ? "PRATA" : "BRONZE");
		PlayStats::lastResult() = medal + (tookDamage ? "" : "   |   INTACTO");
	}
	if(run.sector && !GameSettings::daily()) PlayStats::hangar().contacts = run.contacts;
	finishLog(win,scoreFinal);
	PlayStats::saveRun(scoreFinal, destroyedCount, ufosKilledThisRun, win, run.sector,
	                   run.scrapTrade, PlayStats::logbook().bonus);

	if(ship)
	{
		ship->stop();
		boomX = ship->x + ship->w/2;
		boomY = ship->y + ship->h/2;
	}
	if(sfxEngine)
		sfxEngine->setVolume(0);

	Camera::getInstance().unBind();
	ufo.reset();

	explode();
	sfx->play(0);

	if(win)
		returnStack = WIN;
	else
	{
		ship.reset();
		returnStack = LOSE;
	}

	returnState = STATE_WINLOSE;
}

int StateGame::dangerLevel() const
{
	if(!ship)
		return 0;
	float sx = ship->x + ship->w/2, sy = ship->y + ship->h/2;
	if(ship->hp <= 25 || run.wanted.motherHP > 0 || fleet.isSpecialThreatActive() ||
	   (ufo && fleet.currentAttack().kind == FleetDirector::REGENT) ||
	   (run.sector == 3 && run.stormX && run.stormClock < 2400 && fabsf(sx - run.stormX) < 115))
		return 2;
	if(fleet.hasArmedDroneNear(sx, sy, 185.0f) || projectiles.hasEnemyThreatNear(sx, sy, 200.0f))
		return 2;
	if(fuel <= 25 || ship->hp <= 50 || run.route == Expedition::DANGER ||
	   (ufo && hypotf(ufo->x + ufo->w/2 - sx, ufo->y + ufo->h/2 - sy) < 570))
		return 1;
	return 0;
}

int StateGame::update(int dt)
{
	InputManager &im = InputManager::getInstance();

	if(im.isKeyDown(SDLK_b))
	{
		PlayStats::toggleRadio();
		radio.clear();
		hud->refreshRadio();
		if(!paused && run.panel == Expedition::FLIGHT)
			floaters.toast(PlayStats::radioOn() ? "Rádio de bordo ligado" : "Rádio de bordo desligado");
	}

	if(im.isKeyDown(SDLK_v) && record.code.mode == MODE_TRAV)
	{
		PlayStats::toggleGhost();
		floaters.toast(PlayStats::logbook().showGhost ? "Fantasma ativado" : "Fantasma oculto");
	}

	if(im.isKeyDown(SDLK_h) && hud)
		hud->toggleHints();

	if(im.isKeyDown(SDLK_f))
	{
		GameSettings::reduceFlash() = !GameSettings::reduceFlash();
		if(GameSettings::reduceFlash())
		{
			cinema = Cinema();
			im.rumble(0,0);
		}
		floaters.toast(GameSettings::reduceFlash() ? "Efeitos reduzidos" : "Efeitos completos");
	}

	if(im.isKeyDown(SDLK_ESCAPE))
	{
		paused = !paused;
		if(paused) { im.rumble(0,0); updatePause(); }
		sfxEngine->setVolume(0);
	}

	bool quiet = paused || cinema.jumpMs || cinema.impactMs || run.panel != Expedition::FLIGHT;
	if(!music) soundtrack.update(dt, quiet ? 0 : dangerLevel(), quiet);
	if(paused)
	{
		if(im.quitGame())
			returnState = STATE_QUIT;
		else if(im.isKeyDown(SDLK_q))
			returnState = STATE_MENU;
		return returnState;
	}

	if(im.quitGame())
		returnState = STATE_QUIT;

	if(advanceCinema(dt)) return returnState;

	if(run.panel != Expedition::FLIGHT)
	{
		int selected = choices.input();
		if(selected >= 0 && !im.quitGame())
			choose(selected);
		return returnState;
	}

	if(GameSettings::gameMode() == MODE_PTS)
		dt = (std::min)(dt, SURVIVAL_MS - gameTimeMs);
	gameTimeMs += dt;
	updateSurvivalScore(dt);

	if(ship)
	{
		if(!tutThrustDone && ship->isAccelerating())
			tutThrustDone = true;
		if(!tutTurnDone && (ship->getRotation() > 8.0f || ship->getRotation() < -8.0f))
			tutTurnDone = true;
	}
	updateTutorial();

	if(GameSettings::gameMode() == MODE_PTS && returnState != STATE_WINLOSE)
	{
		if(!survWarnShown && gameTimeMs >= 150000)
		{
			survWarnShown = true;
			floaters.toast("FALTAM 30 S!");
		}
		if(gameTimeMs >= SURVIVAL_MS)
		{
			hud->update(gameTimeMs, destroyedCount, score, comboMult, comboStreak, comboTimer, false);
			endGame(true);
			return returnState;
		}
	}

	if(comboTimer > 0)
	{
		comboTimer -= dt;
		if(comboTimer <= 0)
		{
			comboStreak = 0;
			comboMult = 1.0f;
		}
	}

	for(const auto &item : powerUpArray)
		item->update(dt);
	updateModules(dt);
	if(run.sector)
	{
		updateBeam(dt);
		if(run.panel == Expedition::FLIGHT) updateJourney(dt);
		if(ship && ship->hp <= 0)
		{
			endGame(false);
			return returnState;
		}
	}
	if(run.panel != Expedition::FLIGHT)
	{
		updatePanel();
		return returnState;
	}

	for(const auto &p : planetArray) p->update(dt);
	for(const auto &m : mineArray) m->update(dt);
	for(const auto &a : asteroidArray) a->update(run.sector == 2 ? dt * 5 : dt);

	if(earth) earth->update(dt);
	if(moon) moon->update(dt);

	updateUfoBehavior(dt);
	if(run.sector && ship)
	{
		float sx = ship->x + ship->w/2, sy = ship->y + ship->h/2;
		bool decoy = run.echoMs > 0 && run.level[Expedition::CLONE];
		updatePursuit(dt);
		fleet.updateDrones(dt, sx, sy, decoy, echo.x, echo.y, run, worldWidth, worldHeight,
		                   tileMap.get(), projectiles, effects,
		                   [this, sx, sy](float dx, float dy) {
			                   sfx->play(0);
			                   if(hypotf(sx - dx, sy - dy) <= 138 && invulnTime <= 0 && ship->getShieldTime() <= 0)
			                   {
				                   int damage = GameSettings::enemyShotDamage();
				                   damageShip(damage, "Drone de ruptura");
				                   floaters.add("-" + to_string(damage), sx, sy, {255, 139, 99, 255}, false, 800);
				                   invulnTime = 800;
				                   shakeTime = 160;
			                   }
		                   });
	}
	if(ship && ship->hp <= 0)
	{
		endGame(false);
		return returnState;
	}

	observeFleet();
	updateTurrets(dt);

	if(im.isKeyDown(SDLK_c))
	{
		GameSettings::assist() = !GameSettings::assist();
		floaters.toast(GameSettings::assist() ? "Assistência de voo ligada" : "Voo livre   /   Use S para frear");
	}

	if(earth && gatePassed)
		ship->attract(*earth, 600, 0.00048f, dt);
	for(const auto &planet : planetArray)
		ship->attract(*planet, 230, 0.00029f, dt, true);
	float oldX = ship->x + ship->w/2, oldY = ship->y + ship->h/2;
	ship->update(dt);
	if(ship->consumeDash())
	{
		++record.dashes;
		if(record.code.modifier() == 2) ship->shortenDash(700);
		im.rumble(33,65);
		dashModules(oldX, oldY);
	}
	keepShipInBounds();
	if(record.code.mode == MODE_TRAV)
		recording.sample(gameTimeMs,ship->x+ship->w/2,ship->y+ship->h/2,ship->getRotation());
	effects.update(dt, *ship);
	checkGates();

	if(shootCooldown > 0)
		shootCooldown -= dt;

	bool atirando = im.isKeyPressed(SDLK_SPACE) || im.isMouseHeld(1) || im.isMouseDown(1) || im.isJoyHeld(0);
	if(run.panel == Expedition::FLIGHT && ship && atirando && shootCooldown <= 0)
	{
		tutShotDone = true;
		++record.shots;
		projectiles.addPlayerShot(*ship);
		int fury = run.level[Expedition::FURY];
		if(fury && fuel >= .2f*fury)
		{
			fuel -= .2f*fury;
			projectiles.allBullets().back().damage += fury;
		}
		shootCooldown = 220-30*run.level[Expedition::RAPID];
		if(record.code.modifier() == 3) shootCooldown = shootCooldown*3/4;
		if(run.warrantyMs) shootCooldown /= 2;
	}
	updateBullets(dt);
	if(run.panel != Expedition::FLIGHT)
	{
		Camera::getInstance().update(dt);
		updatePanel();
		return returnState;
	}

	updateFuel(dt);
	if(ship && ship->hp <= 0)
	{
		endGame(false);
		return returnState;
	}

	if(invulnTime > 0) invulnTime -= dt;
	if(shakeTime > 0) shakeTime -= dt;

	if(redPlanetCooldown > 0)
		redPlanetCooldown -= dt;
	if(redPlanetCooldown <= 0)
	{
		if(planetArray.size() < 12)
		{
			addPlanet();
			redPlanetCooldown = nextPlanetInterval();
		}
		else
			redPlanetCooldown = 500;
	}

	if(powerUpCooldown > 0)
		powerUpCooldown -= dt;
	else
		spawnPowerUp();

	boom->update(dt);
	if(boomActive && boom->isFinished())
		boomActive = false;

	updateCamera(dt);
	checkCollision(dt);
	if(ship && returnState == STATE && run.panel == Expedition::FLIGHT)
		checkNearMiss(oldX,oldY,dt);

	if(returnState == STATE_WINLOSE)
	{
		hud->setBossLife(0, 0, wave);
		return returnState;
	}

	if(run.panel == Expedition::FLIGHT && ship && ship->isAccelerating())
		sfxEngine->setVolume(ship->dashing() ? 125 : static_cast<int>(90 * fabsf(ship->thrust())));
	else
		sfxEngine->setVolume(0);

	floaters.update(dt);
	checkAchievements();
	if(GameSettings::gameMode() != MODE_TRAV && ship)
	{
		if(ship->hp <= 20) radio.react(FlightRadio::LOW_HP);
		if(fuel > 0 && fuel <= 10) radio.react(FlightRadio::LOW_FUEL);
		if(ship->slingshot()) radio.react(FlightRadio::FLYBY);
		if(comboStreak >= 5) radio.react(FlightRadio::COMBO);
		radio.update(dt, run.event);
	}

	updatePanel();

	#ifdef __EMSCRIPTEN__
	debugMs += dt;
	if(debugMs >= 200)
	{
		debugMs = 0;
		char buf[576];
		snprintf(buf, sizeof(buf),
			"{\"t\":%d,\"st\":%d,\"p\":%d,\"x\":%.0f,\"y\":%.0f,\"r\":%.1f,"
			"\"uh\":%d,\"um\":%d,\"ux\":%.0f,\"uy\":%.0f,\"w\":%d,\"k\":%d,"
			"\"tp\":%d,\"tt\":%d,\"tm\":%d,\"es\":%d,\"f\":%.0f,\"sc\":%d,\"cb\":%d,"
			"\"dash\":%d,\"assist\":%d,\"view\":%d,\"sector\":%d,\"heat\":%d,\"modules\":%d,\"wanted\":%d,\"alert\":%d,\"techCount\":%d,\"radio\":%d,\"musicLayers\":%d}",
			gameTimeMs, returnState, ship ? ship->hp : -1,
			static_cast<double>(ship ? ship->x : -1.0f), static_cast<double>(ship ? ship->y : -1.0f),
			static_cast<double>(ship ? ship->getRotation() : 0.0f),
			ufo ? ufo->hp : -1, ufo ? ufo->maxHp : 0,
			static_cast<double>(ufo ? ufo->x + ufo->w/2 : -1.0f),
			static_cast<double>(ufo ? ufo->y + ufo->h/2 : -1.0f),
			wave, ufosKilledThisRun, static_cast<int>(planetArray.size()),
			static_cast<int>(turretArray.size()), static_cast<int>(mineArray.size()),
			projectiles.enemyShotsFired(), static_cast<double>(fuel), score, comboStreak,
			ship ? ship->dashCooldown() : 0, static_cast<int>(GameSettings::assist()),
			Camera::getInstance().width(), run.sector, beam.heat, run.acquired,
			run.sector ? run.wanted.rank : 0, run.wanted.alert, static_cast<int>(Expedition::TECH_COUNT),
			static_cast<int>(PlayStats::radioOn()),
			music ? 0 : Mix_Playing(0) + Mix_Playing(1) + Mix_Playing(2));

		EM_ASM({ window.__lokuras_debug = UTF8ToString($0); }, buf);

		// Hook restrito ao modo ?selftest=1 (smoke test automatizado).
		if(EM_ASM_INT({
			if (!window.__lokuras_selftest) return 0;
			var v = window.__lokuras_killBoss | 0;
			if (v) window.__lokuras_killBoss = 0;
			return v;
		}))
		{
			killUfo();
		}
	}
	#endif

	return returnState;
}

void StateGame::renderNavigation(float cameraX, float cameraY)
{
	if(!ship)
		return;
	float sx = ship->x + ship->w/2 - cameraX;
	float sy = ship->y + ship->h/2 - cameraY;
	if(run.wanted.motherHP > 0)
		drawMarker(run.wanted.x-cameraX,run.wanted.y-cameraY,sx,sy,0xFF974F,UFO_MARK);
	if(ufo)
		drawMarker(ufo->x + ufo->w/2 - cameraX, ufo->y + ufo->h/2 - cameraY, sx, sy, 0xFF5757, UFO_MARK);
	if(run.sector == 3 && !run.ready && hypotf(run.targetX-cameraX-sx,run.targetY-cameraY-sy) > 380)
	{
		float a = atan2f(run.targetY-cameraY-sy,run.targetX-cameraX-sx);
		float scale = Camera::getInstance().scale();
		int px = static_cast<int>(sx*scale), py = static_cast<int>(sy*scale);
		for(int j = 0; j < 3; ++j)
		{
			int r = 90+20*j;
			int x = px+static_cast<int>(r*cosf(a)), y = py+static_cast<int>(r*sinf(a));
			for(int side : {-1,1})
				for(int k = -2; k <= 2; ++k)
				{
					int ox = x+static_cast<int>(k*cosf(a)), oy = y+static_cast<int>(k*sinf(a));
					SDLBase::drawLine(ox,oy,ox-static_cast<int>(15*cosf(a+side*.65f)),
					                  oy-static_cast<int>(15*sinf(a+side*.65f)),abs(k)==2 ? 0x231337 : 0xE7DAFF,1);
				}
		}
	}
	else if(run.sector && !(run.ready && earth))
		drawMarker(run.targetX - cameraX, run.targetY - cameraY, sx, sy, run.ready ? 0xFFCD72 : 0x62F7DD,
		           GATE_MARK, targetLabel.get(), gameTimeMs);
	else if(earth && !gatePassed)
	{
		for(int i = 0; i < 2; ++i)
			drawMarker(gates[i].x - cameraX, gates[i].y - cameraY, sx, sy,
			           i == 0 ? 0xFFBA5E : 0x57E9F7, GATE_MARK, gates[i].label.get(), gameTimeMs);
	}
	else if(earth)
		drawMarker(earth->x + earth->w/2 - cameraX, earth->y + earth->h/2 - cameraY, sx, sy, 0xFFDE42, EARTH_MARK);
	if(fuel <= 25)
	{
		PowerUp *item = nearestFuel();
		if(item)
			drawMarker(item->x + item->w/2 - cameraX, item->y + item->h/2 - cameraY, sx, sy, 0xFFDE42, FUEL_MARK);
	}
}

void StateGame::render()
{
	if(cinema.jumpMs && !paused && ship)
	{
		renderJump();
		return;
	}
	float cameraX = Camera::getInstance().getX();
	float cameraY = Camera::getInstance().getY();
	cameraY -= fmaxf(0, 72 / Camera::getInstance().scale() - cameraY * 0.25f);

	if(shakeTime > 0 && !GameSettings::reduceFlash())
	{
		int mag = (std::min)(6, 1 + shakeTime / 50);
		cameraX += ((gameTimeMs / 17) % 2 == 0 ? 1 : -1) * mag;
		cameraY += ((gameTimeMs / 29) % 2 == 0 ? 1 : -1) * mag;
	}

	SDLBase::beginWorld();
	SpaceArt::background(cameraX, cameraY, run.sector);
	if(ship && run.sector > 1 && !GameSettings::reduceFlash())
		SpaceArt::arrival(ship->x + ship->w/2 - cameraX, ship->y + ship->h/2 - cameraY, run.elapsed);

	tileMap->render(cameraX, cameraY);
	projectiles.renderImpacts(cameraX, cameraY);
	renderFields(cameraX, cameraY);

	for(const auto &p : planetArray)
	{
		p->render(cameraX,cameraY);
		FlightEffects::scars(p->x+p->w/2-cameraX,p->y+p->h/2-cameraY,p->hp,p->maxHp,0,p->w/54);
	}
	for(const auto &a : asteroidArray) a->render(cameraX, cameraY);
	for(const auto &m : mineArray)
		if(m->fuse < 0 || GameSettings::reduceFlash() || (gameTimeMs / 120) % 2 == 0)
			m->render(cameraX, cameraY);

	if(earth) earth->render(cameraX, cameraY);
	if(moon) moon->render(cameraX, cameraY);
	for(const auto &t : turretArray)
	{
		t->render(cameraX,cameraY);
		FlightEffects::scars(t->x+t->w/2-cameraX,t->y+t->h/2-cameraY,t->hp,2,t->angle,.65f);
	}

	for(const auto &item : powerUpArray)
	{
		SpaceArt::glow(static_cast<int>(item->x + item->w/2 - cameraX),
		               static_cast<int>(item->y + item->h/2 - cameraY),
		               item->kind >= PowerUp::TURBO ? SpaceArt::AMBER : SpaceArt::CYAN);
		item->render(cameraX, cameraY);

		int pcx = static_cast<int>(item->x + item->w/2 - cameraX);
		int ptop = static_cast<int>(item->y - cameraY - 12.0f);
		if(item->kind == PowerUp::VIDA)
		{
			SDLBase::drawLine(pcx - 6, ptop, pcx + 6, ptop, 0xFFFFFF, 1);
			SDLBase::drawLine(pcx, ptop - 6, pcx, ptop + 6, 0xFFFFFF, 1);
		}
		else if(item->kind == PowerUp::ESCUDO)
			SDLBase::drawCircle(pcx, ptop, 6, 0xFFFFFF);
		else if(item->kind == PowerUp::TURBO)
		{
			SDLBase::drawLine(pcx - 6, ptop + 5, pcx, ptop - 6, 0xFFFFFF, 1);
			SDLBase::drawLine(pcx, ptop - 6, pcx + 6, ptop + 5, 0xFFFFFF, 1);
			SDLBase::drawLine(pcx - 6, ptop + 5, pcx + 6, ptop + 5, 0xFFFFFF, 1);
		}
		else
		{
			SDLBase::drawLine(pcx, ptop - 7, pcx + 6, ptop, 0xFFFFFF, 1);
			SDLBase::drawLine(pcx + 6, ptop, pcx, ptop + 7, 0xFFFFFF, 1);
			SDLBase::drawLine(pcx, ptop + 7, pcx - 6, ptop, 0xFFFFFF, 1);
			SDLBase::drawLine(pcx - 6, ptop, pcx, ptop - 7, 0xFFFFFF, 1);
		}
	}

	if(run.sector && ship) renderPursuit(cameraX,cameraY);
	fleet.render(cameraX, cameraY, ufo.get(), run.elapsed);
	if(ufo && fleet.currentAttack().kind == FleetDirector::SCOUT)
	{
		if(!ufo->isAutonomous())
			ufo->renderQueueLines(cameraX, cameraY);
		ufo->render(cameraX, cameraY);
	}

	if(ufo) FlightEffects::scars(ufo->x+ufo->w/2-cameraX,ufo->y+ufo->h/2-cameraY,ufo->hp,ufo->maxHp);
	projectiles.renderBullets(cameraX, cameraY);
	renderModules(cameraX, cameraY);
	if(run.sector && ship)
	{
		renderMission(cameraX, cameraY);
		renderBeam(cameraX, cameraY);
		renderGift(cameraX,cameraY);
	}
	if(ghost && PlayStats::logbook().showGhost) ghost->render(gameTimeMs,cameraX,cameraY);
	effects.render(cameraX, cameraY);

	if(ship)
	{
		if(ship->isAccelerating() && !GameSettings::reduceFlash())
		{
			float a = ship->getRotation() * PI / 180;
			float offset = ship->thrust() < 0 && !ship->dashing() ? -5 : 42;
			SpaceArt::glow(static_cast<int>(ship->x + ship->w/2 - cameraX + sinf(a) * offset),
			               static_cast<int>(ship->y + ship->h/2 - cameraY + cosf(a) * offset),
			               ship->dashing() ? SpaceArt::VIOLET : (ship->boosted() ? SpaceArt::AMBER : SpaceArt::CYAN));
		}
		if(invulnTime <= 0 || GameSettings::reduceFlash() || (gameTimeMs / 90) % 2 == 0)
		{
			ship->render(cameraX, cameraY);
			FlightEffects::scars(ship->x+ship->w/2-cameraX,ship->y+ship->h/2-cameraY,
			                     ship->hp,100,ship->getRotation());
		}

		if(ship->getShieldTime() > 0)
		{
			float scx = ship->x + ship->w/2 - cameraX;
			float scy = ship->y + ship->h/2 - cameraY;
			SDLBase::drawCircle(static_cast<int>(scx), static_cast<int>(scy), 64, 0x00E5C8);
			for(int i = 0; i < 12; ++i)
			{
				float a = i * PI / 6 + (GameSettings::reduceFlash() ? 0 : gameTimeMs * .0007f);
				SDLBase::drawRect(static_cast<int>(scx + 64 * cosf(a) - 2),
				                  static_cast<int>(scy + 64 * sinf(a) - 2), 4, 4, 0x7AFFF7);
			}
		}

		float angulo = (ship->getRotation() - 90.0f) * PI / 180.0f;
		float dirX = -cosf(angulo);
		float dirY = sinf(angulo);
		float scx = ship->x + ship->w/2 - cameraX;
		float scy = ship->y + ship->h/2 - cameraY;
		SDLBase::drawLine(static_cast<int>(scx + dirX * 58.0f), static_cast<int>(scy + dirY * 58.0f),
		                  static_cast<int>(scx + dirX * 130.0f), static_cast<int>(scy + dirY * 130.0f), 0x80D0FF, 12);

		if(projectiles.hasEnemyThreatNear(ship->x + ship->w/2, ship->y + ship->h/2, 180.0f))
		{
			SDLBase::drawRect(static_cast<int>(scx) - 2, static_cast<int>(scy) - 92, 4, 16, 0xFFE14D);
			SDLBase::drawRect(static_cast<int>(scx) - 2, static_cast<int>(scy) - 72, 4, 4, 0xFFE14D);
		}
	}

	if(boomActive)
		boom->render(static_cast<int>(boomX - cameraX - boom->getClip()->w/2),
		             static_cast<int>(boomY - cameraY - boom->getClip()->h/2));

	SDLBase::endWorld(Camera::getInstance().width(), Camera::getInstance().height());

	renderCues(cameraX,cameraY);
	renderNavigation(cameraX, cameraY);
	floaters.render(cameraX, cameraY, Camera::getInstance().scale());

	if(run.acquired)
	{
		int x = 23;
		for(int i = 0; i < Expedition::TECH_COUNT; ++i)
			if(run.level[i])
			{
				if(x > 310) break;
				SDLBase::drawRect(x - 11, 77, 23, 26, 0x091323);
				ChoicePanel::icon(i, x, 89, 0x89EFFB, 2);
				SDLBase::drawRect(x - 8, 98, run.level[i] * 5, 2, 0xBFA0FC);
				x += 26;
			}
	}
	if(run.sector && ship)
	{
		SDLBase::drawRect(16,107,static_cast<int>(beamLabel->getWidth())+16,27,0x081326);
		beamLabel->render();
		renderWanted();
		SDLBase::drawRect(16,132,static_cast<int>((beamLabel->getWidth()+16)*beam.heat/TractorBeam::HEAT_LIMIT),3,
		                  beam.overheated || beam.heat > 7500 ? 0xFF8160 : 0x63F5DE);
	}
	bool speaking = ship && !paused && run.panel == Expedition::FLIGHT && returnState == STATE && radio.visible();
	float bottom = ship ? (ship->y + ship->h - cameraY) * Camera::getInstance().scale() : 0;
	hud->render(!speaking && bottom < SCREEN_H - 70);
	if(speaking) radio.render(bottom > SCREEN_H - 126);

	if(paused)
	{
		hud->renderPause(pauseBottom);
		if(run.sector) pursuitTip->render();
		for(const auto &line : modules) line->render();
		for(const auto &line : evolutions) line->render();
		sectorTip->render();
		if(run.sector) bonusLabel->render();
		loadout->render();
	}
	else if(!cinema.impactMs && run.panel != Expedition::FLIGHT && returnState == STATE)
		choices.render();
}
