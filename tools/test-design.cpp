// Execute com ./tools/simulate-design.sh --test (diretorio e save isolados).
#include "StateGame.h"
#include "StateWinLose.h"
#include "StateMenu.h"
#include <cmath>
#include <cassert>
#include <algorithm>
#include <cstdio>

static void snapshot(State &state, const char *name)
{
	state.render();
	const char *dir = getenv("LOKURAS_CAPTURE_DIR");
	if(dir)
	{
		std::string path = std::string(dir) + "/" + name + ".bmp";
		assert(SDL_SaveBMP(SDLBase::getScreen(), path.c_str()) == 0);
	}
}

static void testFlight(Uint8 *keys)
{
	InputManager &im = InputManager::getInstance();
	StateMenu menu;
	menu.load();
	snapshot(menu, "menu");
	im.mouseDown[1] = true;
	im.mouseX = 360; im.mouseY = 180;
	menu.update(16);
	assert(GameSettings::gameMode() == MODE_PTS);
	im.mouseY = 480;
	assert(menu.update(16) == STATE_GAME);
	im.mouseDown[1] = false;
	menu.unload();

	GameSettings::gameMode() = MODE_TRAV;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	AccObject &s = *g.ship;
	assert(g.hud->statusText->text == "Escudo 3,0s");
	Camera &cam = Camera::getInstance();
	assert(GameSettings::assist() && cam.width() == SCREEN_W);

	// Girar sem motor conserva o rumo. A assistencia atua ao reacelerar.
	keys[SDLK_w] = 1;
	for(int i = 0; i < 25; ++i) s.update(16);
	assert(fabsf(s.getVelY()+MAX_SPEED) < .001f);
	keys[SDLK_w] = 0;
	keys[SDLK_d] = 1;
	for(int i = 0; i < 12; ++i) s.update(50);
	assert(fabsf(s.getRotation()+90) < .01f && s.getVelY() < 0 && s.getVelX() == 0);
	keys[SDLK_d] = 0;
	keys[SDLK_w] = 1;
	s.update(50);
	float assisted = s.getVelY();
	GameSettings::assist() = false;
	s.stop();
	s.rotation = 0;
	for(int i = 0; i < 25; ++i) s.update(16);
	s.rotation = -90;
	s.update(50);
	assert(s.getVelY() < assisted && s.getVelX() > 0);
	s.rotation = 0;
	keys[SDLK_w] = 0;
	keys[SDLK_s] = 1;
	for(int i = 0; i < 10; ++i) s.update(50);
	assert(s.getVelY() > 0);
	keys[SDLK_s] = 0;
	s.stop();
	s.x = -40; s.vx = -.2f; s.vy = .1f;
	g.keepShipInBounds();
	assert(s.vx == 0 && s.vy == .1f);
	s.stop();
	// Atracao lateral durante uma rasante sem perder o movimento tangencial.
	s.x = g.earth->x + g.earth->w/2 - s.w/2 - 130;
	s.y = g.earth->y + g.earth->h/2 - s.h/2;
	s.vy = -.15f;
	s.attract(*g.earth, 600, .00048f, 16);
	assert(s.vx > 0 && s.vy == -.15f);
	s.vx = .33f; s.vy = 0;
	s.attract(*g.earth, 230, .00029f, 16, true);
	assert(!s.slingshot());
	s.vx = 0; s.vy = -.33f;
	s.attract(*g.earth, 230, .00029f, 16, true);
	assert(s.slingshot() && s.vy < -.33f);
	for(int i = 0; i < 12; ++i) s.update(50);
	assert(!s.slingshot());
	s.stop();
	s.x = 178;
	s.y = g.worldHeight-275;
	im.keyDown[SDLK_c] = 1;
	im.keyDown[SDLK_LSHIFT] = 1;
	float start = s.y;
	g.update(16);
	im.keyDown[SDLK_c] = im.keyDown[SDLK_LSHIFT] = 0;
	assert(GameSettings::assist() && s.dashing() && s.dashCooldown() == DASH_RECHARGE);
	im.keyDown[SDLK_ESCAPE] = 1;
	g.update(16);
	im.keyDown[SDLK_ESCAPE] = 0;
	g.update(50);
	assert(g.paused && g.gameTimeMs == 16 && s.dashCooldown() == DASH_RECHARGE);
	snapshot(g, "pausa");
	im.keyDown[SDLK_ESCAPE] = 1;
	g.update(16);
	im.keyDown[SDLK_ESCAPE] = 0;
	for(int i = 0; i < 8; ++i) g.update(16);
	assert(!s.dashing() && fabsf(start-s.y-115.2f) < 1);
	im.keyDown[SDLK_RSHIFT] = 1;
	g.update(16);
	im.keyDown[SDLK_RSHIFT] = 0;
	assert(!s.dashing() && cam.width() > SCREEN_W && cam.width() <= WORLD_BUFFER_W);
	while(s.dashCooldown() > 0) s.update(16);
	im.joyButtonState[1] = true;
	keys[SDLK_w] = keys[SDLK_d] = 1;
	g.update(16);
	im.joyButtonState[1] = false;
	assert(s.dashing());
	for(int i = 0; i < 7; ++i) g.update(16);
	keys[SDLK_w] = keys[SDLK_d] = 0;
	auto randomBefore = gameRandom();
	snapshot(g, "impulso");
	g.effects.burst(s.x + 280, s.y, 38, 0xFF924E);
	for(int i = 0; i < 12; ++i) g.update(16);
	snapshot(g, "particulas");
	assert(gameRandom() == randomBefore);
	for(int i = 0; i < 12; i++) g.effects.burst(200, 200, 40, 0xFF924E);
	assert(g.effects.particles.size() == 320);
	g.effects.update(1000, s);
	assert(g.effects.particles.empty());
	assert(cam.getX() >= 0 && cam.getX()+cam.width() <= g.worldWidth);
	assert(cam.getY() >= 0 && cam.getY()+cam.height() <= g.worldHeight);
	g.unload();
}

static void testBorders(Uint8 *keys)
{
	GameSettings::gameMode() = MODE_PTS;
	StateGame g;
	g.load();
	for(bool reverse : {false, true})
		for(bool turbo : {false, true})
			for(int angle : {0, 90, 180, 270})
			{
				g.ship->stop();
				g.ship->setBoost(turbo ? BOOST_MULT : 1, turbo ? BOOST_TIME : 0);
				g.ship->rotation = angle;
				keys[SDLK_w] = !reverse;
				keys[SDLK_s] = reverse;
				for(int i = 0; i < 130; ++i)
				{
					g.ship->update(50);
					g.keepShipInBounds();
					float x = g.ship->x + g.ship->w/2;
					float y = g.ship->y + g.ship->h/2;
					assert(x >= 64 && x <= g.worldWidth-64);
					assert(y >= 64 && y <= g.worldHeight-64);
				}
			}
	keys[SDLK_w] = keys[SDLK_s] = 0;
	g.ship->x = -30;
	g.ship->y = 230;
	g.keepShipInBounds();
	assert(g.ship->y == 230);
	g.unload();
}

static void testRace()
{
	GameSettings::gameMode() = MODE_TRAV;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	snapshot(g, "largada-atual");
	float targetX = g.earth->x, targetY = g.earth->y;
	auto map = g.tileMap->tileMatrix;
	g.ship->x = targetX;
	g.ship->y = targetY;
	g.checkCollision(0);
	assert(g.returnState == STATE && !g.gatePassed);
	g.ship->x = g.gates[1].x - g.ship->w/2;
	g.ship->y = g.gates[1].y - g.ship->h/2;
	g.checkGates();
	assert(g.gatePassed && g.ship->getShieldTime() == 4000);
	g.ship->x = targetX;
	g.ship->y = targetY;
	g.gameTimeMs = 5234;
	g.checkCollision(0);
	assert(g.returnState == STATE_WINLOSE && g.returnStack == WIN);
	assert(PlayStats::bestTime(42) == 5234 && PlayStats::newTime());
	assert(PlayStats::lastResult().find("OURO") != std::string::npos);
	g.unload();

	StateWinLose screen;
	screen.load(WIN);
	snapshot(screen, "resultado");
	InputManager &im = InputManager::getInstance();
	im.keyDown[SDLK_RETURN] = 1;
	assert(screen.update(16) == STATE_GAME);
	im.keyDown[SDLK_RETURN] = 0;
	int retry = screen.unload();
	assert(retry == RETRY_MAP);
	GameSettings::seed() = 0;
	StateGame repeat;
	repeat.load(retry);
	assert(repeat.tileMap->tileMatrix == map && repeat.earth->x == targetX && repeat.earth->y == targetY);
	repeat.gameTimeMs = 9000;
	repeat.endGame(true);
	assert(!PlayStats::newTime() && PlayStats::bestTime(42) == 5234);
	repeat.unload();
	GameSettings::difficulty() = DIF_DIFICIL;
	assert(PlayStats::bestTime(42) == -1);
	GameSettings::difficulty() = DIF_NORMAL;
}

static void testArcade()
{
	GameSettings::gameMode() = MODE_PTS;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	assert(!g.earth && !g.moon);
	for(int i = 0; i < 8; ++i)
		g.addKillScore(10, 10, 10);
	assert(!PlayStats::ach(ACH_COMBO) && g.comboMult == 2.75f);
	g.addKillScore(10, 10, 10);
	assert(PlayStats::ach(ACH_COMBO) && g.comboMult == 3);
	g.gameTimeMs = 59999;
	g.checkAchievements();
	assert(!PlayStats::ach(ACH_MINUTE));
	g.update(16);
	assert(PlayStats::ach(ACH_MINUTE));
	snapshot(g, "pontos");

	for(int i = 0; i < 6; ++i)
		g.powerUpArray.push_back(new PowerUp(g.powerUpSprites[0], 10, 10, PowerUp::VIDA));
	g.fuel = 25;
	g.updateFuel(16);
	assert(g.nearestFuel() && g.powerUpArray.size() == 6);
	g.fuel = 1;
	g.updateFuel(16);
	assert(g.hud->fuel == 1 && !g.fuelAnnounced);
	g.fuel = 0;
	g.updateFuel(16);
	g.updateFuel(999);
	assert(g.hud->fuel == 0 && g.ship->hp == 100);
	g.updateFuel(1);
	assert(g.ship->hp == 97);

	g.wave = 2;
	int score = g.score;
	g.killUfo();
	assert(g.score == score + 600 * 3 && g.powerUpArray.size() == 6);
	assert(g.powerUpArray[4]->kind == PowerUp::FUEL && g.powerUpArray[5]->kind == PowerUp::ESCUDO);
	assert(g.run.panel == Expedition::TECHNOLOGY);
	int previous = g.gameTimeMs;
	g.update(16);
	assert(g.gameTimeMs == previous && g.ufoRespawnTimer == 6500);
	InputManager &im = InputManager::getInstance();
	im.keyDown[SDLK_2] = 1;
	g.update(16);
	im.keyDown[SDLK_2] = 0;
	assert(g.run.level[g.run.offer[1]] == 1 && g.run.panel == Expedition::FLIGHT);
	g.gameTimeMs = SURVIVAL_MS - 8;
	assert(g.update(16) == STATE_WINLOSE && g.returnStack == WIN);
	assert(PlayStats::lastTimeMs() == SURVIVAL_MS && PlayStats::ach(ACH_SURV));
	g.unload();

	StateGame loss;
	loss.load();
	loss.ship->hp = 3;
	loss.fuel = 0;
	loss.updateFuel(16);
	loss.fuelDamageTimer = 990;
	assert(loss.update(16) == STATE_WINLOSE && loss.returnStack == LOSE);
	assert(PlayStats::lastResult().find("combustível") != std::string::npos);
	loss.unload();
}

static void press(StateGame &g, int key)
{
	auto &im = InputManager::getInstance();
	im.keyDown[key] = true;
	g.update(16);
	im.keyDown[key] = false;
}

static void testJourney()
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	assert(!g.earth && !g.moon && g.run.sector == 1);
	snapshot(g, "cemiterio");
	auto map = g.tileMap->tileMatrix;
	g.ship->hp = 65;
	g.fuel = 72;
	g.ship->x = g.run.targetX - g.ship->w/2;
	g.ship->y = g.run.targetY - g.ship->h/2;
	g.update(16);
	assert(g.run.charge == 3016 && g.ship->hp == 70 && g.ufo->hp == g.ufo->maxHp-2);
	g.killUfo();
	assert(g.run.panel == E::TECHNOLOGY);
	auto offer = g.run.offer;
	assert(offer[0] != offer[1] && offer[0] != offer[2] && offer[1] != offer[2]);
	int t = g.gameTimeMs;
	float fuel = g.fuel;
	snapshot(g, "tecnologias");
	press(g, SDLK_RIGHT);
	press(g, SDLK_RETURN);
	assert(g.gameTimeMs == t && g.fuel == fuel && g.run.level[offer[1]] == 1);
	g.gameTimeMs = 190000;
	for(int i = 1; i < 6; ++i)
	{
		g.run.charge = g.run.required() - 1;
		g.update(16);
		assert(g.run.ready && !g.earth && g.run.panel == E::FLIGHT);
		g.ship->x = g.run.targetX - g.ship->w/2;
		g.ship->y = g.run.targetY - g.ship->h/2;
		g.update(16);
		assert(g.run.panel == E::ROUTE && g.returnState == STATE);
		int score = g.score;
		int time = g.gameTimeMs;
		if(i == 1) snapshot(g, "rotas");
		press(g, i == 1 ? SDLK_1 : i == 2 ? SDLK_2 : SDLK_3);
		assert(g.run.sector == i+1 && !g.run.ready && !g.run.charge);
		assert(g.run.level[offer[1]] == 1 && g.score == score && g.gameTimeMs == time);
		assert(g.ship->hp == 90 && g.ship->getShieldTime() == 4000);
		assert(g.bulletArray.empty() && g.mineArray.empty() && !g.chainTimer);
		if(i == 1)
		{
			assert(g.asteroidArray.size() > 20 && g.run.route == E::SAFE);
			snapshot(g, "cinturao");
		}
		if(i == 2)
		{
			assert(g.run.panel == E::ENCOUNTER);
			snapshot(g, "evento");
			press(g, SDLK_2);
			assert(g.run.event == E::NONE && g.run.panel == E::FLIGHT);
			g.run.stormClock = 6999;
			g.update(16);
			assert(g.run.stormX > 0);
			snapshot(g, "nebulosa");
		}
		if(i == 3)
		{
			g.ship->x = g.wells[0].x-47;
			g.ship->y = g.wells[0].y-50;
			Camera::getInstance().bind(g.ship);
			snapshot(g, "gravidade");
		}
		if(i == 4)
		{
			assert(g.run.route == E::DANGER);
			g.ufoShootTimer = 1;
			g.update(16);
			assert(g.enemyShotsFired > 0);
			snapshot(g, "colonia");
		}
	}
	assert(g.earth && g.moon && !g.gatePassed);
	g.ship->x = g.earth->x;
	g.ship->y = g.earth->y;
	g.checkCollision(0);
	assert(g.returnState == STATE);
	g.run.charge = g.run.required();
	assert(g.attack.kind == StateGame::REGENT && g.update(16) == STATE && !g.run.ready);
	// A carga cheia nao deve repetir o pulso na mesma baliza.
	g.ufo->hp = 4;
	g.run.targetX = g.ship->x+g.ship->w/2;
	g.run.targetY = g.ship->y+g.ship->h/2;
	g.update(16);
	g.update(16);
	assert(g.ufo && g.ufo->hp == 2 && !g.run.ready);
	g.run.targetX = g.ship->x+g.ship->w/2;
	g.run.targetY = g.ship->y+g.ship->h/2;
	g.update(16);
	assert(!g.ufo && !g.ufoRespawnTimer && g.run.panel == E::TECHNOLOGY && g.run.ready);
	press(g,SDLK_1);
	assert(g.update(16) == STATE_WINLOSE && g.returnStack == WIN);
	assert(PlayStats::lastResult().find("Terra alcançada") == 0);
	int finalScore = PlayStats::lastScore();
	g.unload();
	StateWinLose ending;
	ending.load(WIN);
	assert(ending.epilogue && ending.epilogue->getWidth() < 900);
	snapshot(ending,"final");
	ending.unload();
	PlayStats::bestScoreM(MODE_JOURNEY, DIF_NORMAL) = -1;
	StateGame retry;
	retry.load(RETRY_MAP);
	assert(PlayStats::bestScoreM(MODE_JOURNEY, DIF_NORMAL) == finalScore);
	assert(!retry.run.acquired && retry.run.sector == 1 && retry.tileMap->tileMatrix == map);
	retry.killUfo();
	assert(retry.run.offer == offer);
	retry.unload();
}

static void testModules()
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	StateGame g;
	g.load();
	for(auto &level : g.run.level) level = 1;
	g.ship->hp = 50;
	g.fuel = 30;
	g.addKillScore(20,0,0);
	assert(g.fuel == 34);
	auto *p = new PowerUp(g.powerUpSprites[0],g.ship->x+180,g.ship->y,0);
	g.powerUpArray.push_back(p);
	float x = p->x;
	g.updateModules(16);
	assert(p->x < x && g.ship->engine > 1);
	float oldY = g.ship->y;
	press(g, SDLK_LSHIFT);
	assert(g.ship->y < oldY - 100 && g.run.echoMs == 1550);
	g.ufo->x = g.echo.x+140; g.ufo->y = g.echo.y;
	x = g.ufo->x;
	g.updateModules(16);
	assert(g.ufo->x < x);
	g.updateUfoBehavior(16);
	assert(g.ufo->target == &g.echo);
	assert(g.collisionCost(12) < 12 && !g.ship->dashCooldown());
	g.updateModules(1800);
	g.updateUfoBehavior(16);
	assert(g.ufo->target == g.ship);
	for(auto &level : g.run.level) level = 3;
	press(g, SDLK_ESCAPE);
	assert(g.paused && g.modules[0]->getWidth() < 810 && g.modules[1]->getWidth() < 810);
	snapshot(g, "pausa-modulos");
	press(g, SDLK_ESCAPE);
	g.run.draft();
	assert(g.run.offer[0] == E::TECH_COUNT && g.run.offer[2] == E::TECH_COUNT+2);
	g.unload();

	for(auto event : {E::STATION,E::HITCHHIKER,E::WORMHOLE,E::STALKER,E::TRADER})
	{
		StateGame game;
		game.load();
		game.run.events[0] = event;
		game.travel(E::UNKNOWN);
		assert(game.run.panel == E::ENCOUNTER);
		game.fuel = 20;
		if(event == E::STATION)
		{
			game.ship->hp = 10;
			press(game, SDLK_1);
			assert(game.run.panel == E::ENCOUNTER && game.ship->hp == 10 && game.fuel == 20);
			game.ship->hp = 100;
		}
		if(event == E::TRADER || event == E::WORMHOLE)
		{
			press(game, SDLK_1);
			assert(game.run.panel == E::ENCOUNTER && game.fuel == 20);
			game.fuel = 70;
		}
		press(game, SDLK_1);
		if(event == E::STATION) assert(game.fuel == 100 && game.ship->hp == 90);
		if(event == E::HITCHHIKER) assert(game.run.passenger);
		if(event == E::WORMHOLE) assert(game.run.percent() == 35 && game.fuel == 45);
		if(event == E::STALKER)
		{
			x = game.pursuer.x;
			game.update(16);
			assert(game.pursuer.x < x);
		}
		if(event == E::TRADER) assert(game.run.panel == E::TECHNOLOGY && game.fuel == 40);
		game.unload();
	}
}

static void testFleet()
{
	GameSettings::gameMode() = MODE_JOURNEY;
	StateGame g;
	g.load();
	assert(g.attack.kind == StateGame::SCOUT);
	g.travel(Expedition::UNKNOWN);
	if(g.run.panel == Expedition::ENCOUNTER) press(g,SDLK_2);
	float x = g.ship->x+47, y = g.ship->y+50;
	g.ufo->x = x+420-g.ufo->w/2;
	g.ufo->y = y-230-g.ufo->h/2;
	g.attack.cooldown = 1;
	g.updateUfoBehavior(16);
	assert(g.attack.kind == StateGame::LANCER && g.attack.warning == 1100);
	float dir = g.attack.dx, ox = g.ufo->x;
	snapshot(g,"ariete");
	g.specialAttack(1100,x+700,y);
	assert(g.attack.dash && g.ufo->x == ox && g.attack.dx == dir);
	g.specialAttack(200,x+700,y);
	assert(g.ufo->x < ox-100 && g.ufo->y > y-200);

	g.travel(Expedition::SAFE);
	assert(g.attack.kind == StateGame::HIVE && g.drones.empty() && !g.attack.dash);
	g.ufo->x = x+300;
	g.ufo->y = g.ship->y-220;
	g.attack.cooldown = 1;
	g.updateUfoBehavior(16);
	assert(g.drones.size() == 1 && g.drones[0].gunner);
	auto d = g.drones[0];
	assert(g.hitDrone(d.x,d.y) && g.drones[0].hp == 1);
	assert(g.hitDrone(d.x,d.y) && g.drones.empty() && g.score == 40);
	y = g.ship->y+50;
	g.ship->setShield(1);
	g.ship->update(16);
	g.launchDrone(x+90,y,false);
	g.updateDrones(16);
	assert(g.drones[0].timer > 0 && g.ship->hp == 100);
	g.updateDrones(950);
	assert(g.drones.empty() && g.ship->hp == 92);
	for(int n = 0; n < 3; ++n) g.travel(Expedition::DANGER);
	assert(g.attack.kind == StateGame::REGENT && g.drones.empty());
	g.ufo->x = x+420;
	g.ufo->y = g.ship->y-260;
	g.attack.volley = 1;
	g.ufo->hp = g.ufo->maxHp/2;
	g.updateUfoBehavior(16);
	assert(g.enemyShotsFired == 9 && g.drones.size() == 1);
	g.launchDrone(x+220,g.ship->y-70,false);
	g.drones[1].timer = 650;
	g.updateBullets(440);
	g.updatePanel();
	snapshot(g,"regente");
	g.unload();
}

static void testHangar()
{
	using H = Hangar;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::daily() = false;
	auto &h = PlayStats::hangar();
	assert(h.logs == 7 && h.scrap >= 12);
	assert(!PlayStats::equip(H::LOGS,1));
	int balance = h.scrap;
	StateMenu menu;
	menu.load();
	auto key = [&](int code) {
		auto &im = InputManager::getInstance();
		im.keyDown[code] = true;
		assert(menu.update(16) == STATE);
		im.keyDown[code] = false;
	};
	key(SDLK_g);
	assert(menu.inHangar);
	key(SDLK_DOWN);
	snapshot(menu,"hangar");
	key(SDLK_RETURN);
	assert(h.active(H::HULL) == H::VESPER && h.scrap == balance-12);
	key(SDLK_UP);
	key(SDLK_RETURN);
	key(SDLK_DOWN);
	key(SDLK_RETURN);
	assert(h.scrap == balance-12);
	key(SDLK_6);
	snapshot(menu,"diario");
	key(SDLK_ESCAPE);
	assert(!menu.inHangar);
	menu.unload();
	h = Hangar();
	PlayStats::load();
	assert(h.active(H::HULL) == H::VESPER && h.scrap == balance-12 && h.logs == 7);
	h.scrap = 0;
	assert(!PlayStats::equip(H::HULL,H::ATLAS) && h.active(H::HULL) == H::VESPER);
	h.scrap = 60;
	for(int i = H::STARTER; i <= H::CONTRACT; ++i) assert(PlayStats::equip(i,1));
	StateGame g;
	g.load();
	g.updateModules(16);
	assert(g.ship->engine > 1 && g.collisionCost(10) == 13 && g.effects.paint == 1);
	assert(g.fuel == 80 && g.run.level[Expedition::MAGNET] == 1);
	assert(std::count(g.run.events.begin(),g.run.events.end(),Expedition::RELAY)==1);
	g.patrolTimer = 1;
	g.updateDrones(16);
	assert(!g.drones.empty());
	g.run.events[0] = Expedition::RELAY;
	g.travel(Expedition::UNKNOWN);
	press(g,SDLK_1);
	assert(g.run.percent()==50 && g.ship->hp==85 && g.run.hull == H::VESPER);
	g.unload();

	for(int i = H::HULL; i <= H::CONTRACT; ++i) assert(PlayStats::equip(i,2));
	StateGame heavy;
	heavy.load();
	heavy.updateModules(16);
	assert(heavy.ship->engine < 1 && heavy.collisionCost(10) == 7);
	assert(heavy.run.level[Expedition::WARP] && heavy.run.contract == H::VACUUM);
	heavy.updateFuel(1000);
	assert(fabsf(heavy.fuel-78.8f)<.01f);
	heavy.ship->hp = 60;
	heavy.run.events[0] = Expedition::SALVAGE;
	heavy.travel(Expedition::UNKNOWN);
	press(heavy,SDLK_1);
	assert(heavy.ship->hp == 95 && fabsf(heavy.fuel-58.8f)<.01f);
	balance = h.scrap;
	heavy.endGame(false);
	heavy.endGame(false);
	assert(PlayStats::lastScrap() == 4 && h.scrap == balance+4);
	heavy.unload();

	GameSettings::daily() = true;
	StateGame daily;
	daily.load();
	assert(daily.run.hull == 0 && daily.run.contract == 0 && !daily.run.acquired);
	assert(daily.fuel == 100 && daily.effects.paint == 2);
	assert(std::count(daily.run.events.begin(),daily.run.events.end(),Expedition::SALVAGE)==0);
	daily.unload();
	GameSettings::daily() = false;
	GameSettings::gameMode() = MODE_TRAV;
	assert(h.active(H::HULL)==0 && h.active(H::STARTER)==0);
	FILE *legacy = fopen(PLAYSTATS_FILE,"w");
	assert(legacy);
	fputs("best0_1=994\nufos=9\n",legacy);
	fclose(legacy);
	PlayStats::load();
	assert(!h.scrap && !h.owned && !h.equipped[0] && PlayStats::bestScore(1)==994);
	h.equipped = {{-1,500,3,1,2}};
	h.scrap = -10;
	h.validate();
	for(auto slot : h.equipped) assert(slot == 0);
	assert(h.scrap == 0);
	assert(PlayStats::totalUfos()==9);
}

static void testRadio()
{
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::daily() = false;
	StateGame g;
	g.load();
	auto &radio = g.radio;
	auto &score = g.soundtrack;
	assert(g.dashSound->sound && g.installSound->sound && g.jumpSound->sound && g.reserveSound->sound);
	assert(!g.music && Mix_Playing(0) && Mix_Playing(1) && Mix_Playing(2));
	assert(g.sfxEngine->channel >= 3);
	assert(score.volume[0] > 0 && !score.volume[1] && !score.volume[2]);
	assert(g.dangerLevel() == 0);
	g.ship->hp = 45;
	assert(g.dangerLevel() == 1);
	g.ship->hp = 15;
	assert(g.dangerLevel() == 2);
	for(int i=0;i<100;++i) score.update(16,g.dangerLevel(),false);
	assert(score.volume[1] > 65 && score.volume[2] > 50);
	for(int i=0;i<100;++i) score.update(16,0,true);
	assert(score.volume[1] < 30 && score.volume[2] < 30);
	for(int i=0;i<900;++i) score.update(16,0,false);
	assert(!score.volume[1] && !score.volume[2]);
	g.ship->hp = 100;

	Audio::setSoundVolume(48);
	Audio::setMusicVolume(80);
	assert(Mix_Volume(1,-1) == 80 && Mix_Volume(g.sfxEngine->channel,-1) == 48);
	Audio::toggleMute();
	assert(!Mix_Volume(1,-1) && !Mix_Volume(g.sfxEngine->channel,-1));
	Audio::setMusicVolume(64);
	assert(!Audio::isMuted() && Mix_Volume(g.sfxEngine->channel,-1) == 48);
	Audio::setSoundVolume(MIX_MAX_VOLUME);
	Audio::setMusicVolume(MIX_MAX_VOLUME);

	assert(PlayStats::radioOn());
	radio.update(4199,Expedition::NONE);
	assert(!radio.visible());
	radio.update(1,Expedition::NONE);
	assert(radio.visible() && radio.voice == FlightRadio::BIA);
	snapshot(g,"bia");
	int remaining = radio.remaining;
	press(g,SDLK_ESCAPE);
	g.update(500);
	assert(g.paused && radio.remaining == remaining);
	press(g,SDLK_b);
	assert(!radio.visible() && !PlayStats::radioOn());
	PlayStats::radioOn() = true;
	PlayStats::load();
	assert(!PlayStats::radioOn());
	press(g,SDLK_b);
	press(g,SDLK_ESCAPE);

	for(int n = 1; n <= 6; ++n)
	{
		radio.enter(n);
		for(int i=0;i<2;++i)
		{
			radio.update(i ? 21000 : 4200,Expedition::NONE);
			assert(radio.visible() && radio.message->getWidth() < 1010);
		}
	}
	for(int e=0; e<Expedition::NONE; ++e)
	{
		radio.enter(3);
		auto event = static_cast<Expedition::Event>(e);
		for(int ms : {4200,21000,15000}) radio.update(ms,event);
		assert(radio.chapter == 3 && radio.message->getWidth() < 1010);
	}
	unsigned seed = PlayStats::runSeed();
	for(unsigned sample : {0u,255u})
	{
		PlayStats::runSeed() = sample;
		radio.heard.reset();
		for(int i=0;i<FlightRadio::COUNT;++i)
		{
			radio.clear();
			auto cue = static_cast<FlightRadio::Cue>(i);
			radio.react(cue);
			radio.update(16,Expedition::NONE);
			assert(radio.visible() && radio.message->getWidth() < 1010);
			radio.clear();
			radio.react(cue);
			assert(radio.pending == FlightRadio::COUNT);
		}
	}
	PlayStats::runSeed() = seed;
	g.unload();
	assert(!Mix_Playing(0) && !Mix_Playing(1) && !Mix_Playing(2));
}

static void testDaily()
{
	assert(PlayStats::todayKey(3*3600 - 1) == "19691231");
	assert(PlayStats::todayKey(3*3600) == "19700101");
	GameSettings::daily() = true;
	GameSettings::gameMode() = MODE_TRAV;
	PlayStats::beginRun(false);
	int first = nextRandom();
	PlayStats::saveRun(123, 0, 0, false);
	PlayStats::beginRun(true);
	assert(nextRandom() == first && PlayStats::dailyBestToday() == 123);
	GameSettings::gameMode() = MODE_PTS;
	assert(PlayStats::dailyBestToday() == -1);
	PlayStats::saveRun(456, 0, 0, false);
	GameSettings::difficulty() = DIF_FACIL;
	assert(PlayStats::dailyBestToday() == -1);
	PlayStats::dailyMap().clear();
	PlayStats::times().clear();
	PlayStats::load();
	GameSettings::difficulty() = DIF_NORMAL;
	assert(PlayStats::dailyBestToday() == 456 && PlayStats::bestTime(42) == 5234);
	GameSettings::gameMode() = MODE_TRAV;
	assert(PlayStats::dailyBestToday() == 123);
}

int main()
{
	SDLBase::loadSDL();
	SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
	InputManager &im = InputManager::getInstance();
	im.update();
	Uint8 keys[N_KEYS] = {};
	im.keyboard = keys;
	testFlight(keys);
	testBorders(keys);
	testRace();
	testArcade();
	testJourney();
	testModules();
	testFleet();
	testRadio();
	testDaily();
	testHangar();
	SDLBase::unloadSDL();
	puts("OK: radio, trilha, volume, frota, chefes, hangar, sucata, diario, jornada, setores, rotas, eventos, tecnologias, voo, deriva, impulso, pausa, zoom, efeitos, bordas, portais, reinicio, medalhas, combo, combustivel, ondas, conquistas e recordes.");
}
