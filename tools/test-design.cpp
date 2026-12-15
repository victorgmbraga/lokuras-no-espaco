// Execute com ./tools/simulate-design.sh --test (diretorio e save isolados).
#include "StateGame.h"
#include "StateWinLose.h"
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
	testBorders(keys);
	testRace();
	testArcade();
	testDaily();
	SDLBase::unloadSDL();
	puts("OK: bordas, portais, reinicio, medalhas, combo, combustivel, ondas, conquistas e recordes.");
}
