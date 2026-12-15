// Execute com ./tools/simulate-design.sh --test (diretorio e save isolados).
#include "StateGame.h"
#include "StateWinLose.h"
#include "StateMenu.h"
#include <cmath>
#include <cassert>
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
	assert(g.update(16) == STATE_WINLOSE && g.returnStack == WIN);
	assert(PlayStats::lastResult().find("Terra alcançada") == 0);
	int finalScore = PlayStats::lastScore();
	g.unload();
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
	testDaily();
	SDLBase::unloadSDL();
	puts("OK: jornada, setores, rotas, eventos, tecnologias, voo, deriva, impulso, pausa, zoom, efeitos, bordas, portais, reinicio, medalhas, combo, combustivel, ondas, conquistas e recordes.");
}
