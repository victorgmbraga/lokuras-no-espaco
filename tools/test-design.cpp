// Execute com ./tools/simulate-design.sh --test (diretorio e save isolados).
#include "StateGameTestProbe.h"
#include "StateWinLose.h"
#include "StateMenu.h"
#include <algorithm>
#include <cassert>
#include <cmath>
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

static void press(StateGame &g, int key)
{
	auto &im = InputManager::getInstance();
	im.injectKeyDown(key, true);
	g.update(16);
	im.injectKeyDown(key, false);
}

static void testFlight(Uint8 *keys)
{
	InputManager &im = InputManager::getInstance();
	StateMenu menu;
	menu.load();
	snapshot(menu, "menu");
	im.injectMouseDown(1, true);
	im.injectMousePos(360, 180);
	menu.update(16);
	assert(GameSettings::gameMode() == MODE_PTS);
	im.injectMousePos(360, 480);
	assert(menu.update(16) == STATE_GAME);
	im.injectMouseDown(1, false);
	menu.unload();

	GameSettings::gameMode() = MODE_TRAV;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	AccObject &s = *p.ship();
	assert(p.hud()->statusLabel() == "Escudo 3,0s");
	Camera &cam = Camera::getInstance();
	assert(GameSettings::assist() && cam.width() == SCREEN_W);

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
	s.setRotation(0);
	for(int i = 0; i < 25; ++i) s.update(16);
	s.setRotation(-90);
	s.update(50);
	assert(s.getVelY() < assisted && s.getVelX() > 0);
	s.setRotation(0);
	keys[SDLK_w] = 0;
	keys[SDLK_s] = 1;
	for(int i = 0; i < 10; ++i) s.update(50);
	assert(s.getVelY() > 0);
	keys[SDLK_s] = 0;
	s.stop();
	s.x = -40; s.setVelocity(-.2f, .1f);
	p.keepShipInBounds();
	assert(s.getVelX() == 0 && s.getVelY() == .1f);
	s.stop();

	s.x = p.earth()->x + p.earth()->w/2 - s.w/2 - 130;
	s.y = p.earth()->y + p.earth()->h/2 - s.h/2;
	s.setVelocity(0, -.15f);
	s.attract(*p.earth(), 600, .00048f, 16);
	assert(s.getVelX() > 0 && s.getVelY() == -.15f);
	s.setVelocity(.33f, 0);
	s.attract(*p.earth(), 230, .00029f, 16, true);
	assert(!s.slingshot());
	s.setVelocity(0, -.33f);
	s.attract(*p.earth(), 230, .00029f, 16, true);
	assert(s.slingshot() && s.getVelY() < -.33f);
	for(int i = 0; i < 12; ++i) s.update(50);
	assert(!s.slingshot());
	s.stop();
	s.x = 178;
	s.y = p.worldHeight() - 275;
	im.injectKeyDown(SDLK_c, true);
	im.injectKeyDown(SDLK_LSHIFT, true);
	float start = s.y;
	g.update(16);
	im.injectKeyDown(SDLK_c, false);
	im.injectKeyDown(SDLK_LSHIFT, false);
	assert(GameSettings::assist() && s.dashing() && s.dashCooldown() == DASH_RECHARGE);
	press(g, SDLK_ESCAPE);
	g.update(50);
	assert(p.paused() && p.gameTimeMs() == 16 && s.dashCooldown() == DASH_RECHARGE);
	snapshot(g, "pausa");
	press(g, SDLK_ESCAPE);
	for(int i = 0; i < 8; ++i) g.update(16);
	assert(!s.dashing() && fabsf(start - s.y - 115.2f) < 1);
	press(g, SDLK_RSHIFT);
	assert(!s.dashing() && cam.width() > SCREEN_W && cam.width() <= WORLD_BUFFER_W);
	while(s.dashCooldown() > 0) s.update(16);
	im.injectJoyDown(1, true);
	keys[SDLK_w] = keys[SDLK_d] = 1;
	g.update(16);
	im.injectJoyDown(1, false);
	assert(s.dashing());
	for(int i = 0; i < 7; ++i) g.update(16);
	keys[SDLK_w] = keys[SDLK_d] = 0;
	auto randomBefore = gameRandom();
	snapshot(g, "impulso");
	p.effects().burst(s.x + 280, s.y, 38, 0xFF924E);
	for(int i = 0; i < 12; ++i) g.update(16);
	snapshot(g, "particulas");
	assert(gameRandom() == randomBefore);
	for(int i = 0; i < 12; i++) p.effects().burst(200, 200, 40, 0xFF924E);
	assert(p.effects().particleCount() == 320);
	p.effects().update(1000, s);
	assert(p.effects().particleCount() == 0);
	assert(cam.getX() >= 0 && cam.getX()+cam.width() <= p.worldWidth());
	assert(cam.getY() >= 0 && cam.getY()+cam.height() <= p.worldHeight());
	g.unload();
}

static void testBorders(Uint8 *keys)
{
	GameSettings::gameMode() = MODE_PTS;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	for(bool reverse : {false, true})
		for(bool turbo : {false, true})
			for(int angle : {0, 90, 180, 270})
			{
				p.ship()->stop();
				p.ship()->setBoost(turbo ? BOOST_MULT : 1, turbo ? BOOST_TIME : 0);
				p.ship()->setRotation(static_cast<float>(angle));
				keys[SDLK_w] = !reverse;
				keys[SDLK_s] = reverse;
				for(int i = 0; i < 130; ++i)
				{
					p.ship()->update(50);
					p.keepShipInBounds();
					float x = p.ship()->x + p.ship()->w/2;
					float y = p.ship()->y + p.ship()->h/2;
					assert(x >= 64 && x <= p.worldWidth()-64);
					assert(y >= 64 && y <= p.worldHeight()-64);
				}
			}
	keys[SDLK_w] = keys[SDLK_s] = 0;
	p.ship()->x = -30;
	p.ship()->y = 230;
	p.keepShipInBounds();
	assert(p.ship()->y == 230);
	g.unload();
}

static void testRace()
{
	GameSettings::gameMode() = MODE_TRAV;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	snapshot(g, "largada-atual");
	float targetX = p.earth()->x, targetY = p.earth()->y;
	auto map = p.tileMap()->cells();
	p.ship()->x = targetX;
	p.ship()->y = targetY;
	p.checkCollision(0);
	assert(p.returnState() == STATE && !p.gatePassed());
	p.ship()->x = p.gateX(1) - p.ship()->w/2;
	p.ship()->y = p.gateY(1) - p.ship()->h/2;
	p.checkGates();
	assert(p.gatePassed() && p.ship()->getShieldTime() == 4000);
	p.ship()->x = targetX;
	p.ship()->y = targetY;
	p.gameTimeMs() = 5234;
	p.checkCollision(0);
	assert(p.returnState() == STATE_WINLOSE && p.returnStack() == WIN);
	assert(PlayStats::bestTime(42) == 5234 && PlayStats::newTime());
	FlightCode::current(42).setGoal(5350);
	assert(PlayStats::lastResult().find("OURO") != std::string::npos);
	auto code = FlightCode::current(42).str();
	auto best = PlayStats::logbook().findGhost(code);
	assert(best && best->path.back().ms == 5234 && best->path.front().ms == 0);
	g.unload();

	StateWinLose screen;
	screen.load(WIN);
	snapshot(screen, "resultado");
	FlightCode::current(42).setGoal(0);
	InputManager &im = InputManager::getInstance();
	im.injectKeyDown(SDLK_RETURN, true);
	assert(screen.update(16) == STATE_GAME);
	im.injectKeyDown(SDLK_RETURN, false);
	int retry = screen.unload();
	assert(retry == RETRY_MAP);
	GameSettings::seed() = 0;
	StateGame repeat;
	repeat.load(retry);
	StateGameTestProbe pr(repeat);
	assert(pr.tileMap()->cells() == map && pr.earth()->x == targetX && pr.earth()->y == targetY);
	assert(pr.ghost() && pr.ghost()->path.back().ms == 5234);
	pr.gameTimeMs() = 700;
	snapshot(repeat,"fantasma");
	press(repeat,SDLK_v);
	assert(!PlayStats::logbook().showGhost);
	press(repeat,SDLK_v);
	pr.gameTimeMs() = 9000;
	pr.endGame(true);
	assert(!PlayStats::newTime() && PlayStats::bestTime(42) == 5234);
	assert(PlayStats::logbook().findGhost(code)->path.back().ms == 5234);
	repeat.unload();
	GameSettings::difficulty() = DIF_DIFICIL;
	assert(PlayStats::bestTime(42) == -1);
	assert(!PlayStats::logbook().findGhost(FlightCode::current(42).str()));
	GameSettings::difficulty() = DIF_NORMAL;
}

static void testArcade()
{
	GameSettings::gameMode() = MODE_PTS;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	assert(!p.earth() && !p.moon());
	for(int i = 0; i < 8; ++i)
		p.addKillScore(10, 10, 10);
	assert(!PlayStats::ach(ACH_COMBO) && p.comboMult() == 2.75f);
	p.addKillScore(10, 10, 10);
	assert(PlayStats::ach(ACH_COMBO) && p.comboMult() == 3);
	p.gameTimeMs() = 59999;
	p.checkAchievements();
	assert(!PlayStats::ach(ACH_MINUTE));
	g.update(16);
	assert(PlayStats::ach(ACH_MINUTE));
	snapshot(g, "pontos");

	for(int i = 0; i < 6; ++i)
		p.powerUps().emplace_back(new PowerUp(p.powerUpSprite(0), 10, 10, PowerUp::VIDA));
	p.fuel() = 25;
	p.updateFuel(16);
	assert(p.nearestFuel() && p.powerUps().size() == 6);
	p.fuel() = 1;
	p.updateFuel(16);
	assert(p.hud()->displayedFuel() == 1 && !p.fuelAnnounced());
	p.fuel() = 0;
	p.updateFuel(16);
	p.updateFuel(999);
	assert(p.hud()->displayedFuel() == 0 && p.ship()->hp == 100);
	p.updateFuel(1);
	assert(p.ship()->hp == 97);

	p.wave() = 2;
	int score = p.score();
	p.killUfo();
	assert(p.score() == score + 600 * 3 && p.powerUps().size() == 6);
	assert(p.powerUps()[4]->kind == PowerUp::FUEL && p.powerUps()[5]->kind == PowerUp::ESCUDO);
	assert(p.run().panel == Expedition::TECHNOLOGY);
	int previous = p.gameTimeMs();
	g.update(16);
	assert(p.gameTimeMs() == previous && p.ufoRespawnTimer() == 6500);
	assert(p.cinema().impactMs == 94);
	g.update(94);
	press(g, SDLK_2);
	assert(p.run().level[p.run().offer[1]] == 1 && p.run().panel == Expedition::FLIGHT);
	p.gameTimeMs() = SURVIVAL_MS - 8;
	assert(g.update(16) == STATE_WINLOSE && p.returnStack() == WIN);
	assert(PlayStats::lastTimeMs() == SURVIVAL_MS && PlayStats::ach(ACH_SURV));
	g.unload();

	StateGame loss;
	loss.load();
	StateGameTestProbe pl(loss);
	pl.ship()->hp = 3;
	pl.fuel() = 0;
	pl.updateFuel(16);
	pl.fuelDamageTimer() = 990;
	assert(loss.update(16) == STATE_WINLOSE && pl.returnStack() == LOSE);
	assert(PlayStats::lastResult().find("combustível") != std::string::npos);
	loss.unload();
}

static void testBeam(Uint8 *keys)
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	auto &beam = p.beam();
	float x = p.ship()->x+47, y = p.ship()->y+50;
	assert(p.asteroids().size() >= 4);
	for(auto &a : p.asteroids()) { a->x = x+90; a->y = y; }
	size_t count = p.asteroids().size();
	keys[SDLK_e] = 1;
	g.update(16);
	assert(beam.active && beam.rocks == 1 && p.asteroids().size() == count-1);
	p.updateBeam(300);
	assert(beam.rocks == 2);
	p.updatePanel();
	snapshot(g,"feixe");
	int heat = beam.heat;
	press(g,SDLK_ESCAPE);
	g.update(500);
	assert(beam.heat == heat);
	snapshot(g,"pausa-missao");
	press(g,SDLK_ESCAPE);
	p.ship()->setShield(0);
	p.projectiles().allBullets().push_back({x,y,0,0,400,8,0,true});
	p.checkCollision(0);
	assert(p.ship()->hp == 100 && beam.rocks == 1 && p.projectiles().empty());
	keys[SDLK_e] = 0;
	p.updateBeam(16);
	assert(!beam.rocks && p.projectiles().allBullets().size() == 1);
	auto &rock = p.projectiles().allBullets().front();
	assert(!rock.enemy && rock.damage == 4 && rock.vy < 0);
	p.ufo()->x = rock.x-40;
	p.ufo()->y = rock.y-24;
	p.updateBullets(16);
	assert(p.ufo()->hp == p.ufo()->maxHp-4);

	keys[SDLK_e] = 1;
	p.updateBeam(300);
	p.updateBeam(300);
	assert(beam.rocks == 2);
	p.updateBeam(2000);
	assert(beam.overheated && !beam.active && !beam.rocks);
	keys[SDLK_e] = 0;
	p.updateBeam(2500);
	assert(!beam.overheated && !beam.heat);

	p.launchDrone(x+100,y,true);
	auto &im = InputManager::getInstance();
	im.injectMouseDown(3,true);
	p.updateBeam(16);
	im.injectMouseDown(3,false);
	assert(p.fleet().allDrones().empty() && beam.ally == 12000 && p.run().wanted.alert == 2);
	p.updateBeam(16);
	assert(!p.projectiles().empty() && !p.projectiles().allBullets().back().enemy);
	p.updateBeam(12000);
	assert(!beam.ally);
	p.fuel() = 60;
	size_t previousScrap = beam.scrap.size();
	p.addKillScore(10,x,y);
	im.injectJoyDown(2,true);
	p.updateBeam(16);
	im.injectJoyDown(2,false);
	assert(p.fuel() == 72 && beam.scrap.size() == previousScrap);
	p.ufo()->hp = p.ufo()->maxHp/4;
	keys[SDLK_e] = 1;
	g.update(16);
	assert(!p.ufo() && p.run().phaseCores == 1 && p.run().panel == E::TECHNOLOGY);
	keys[SDLK_e] = 0;
	p.powerUps().clear();
	g.update(110);
	press(g,SDLK_1);
	press(g,SDLK_LSHIFT);
	assert(p.ship()->getShieldTime() == 550);
	p.travel(E::SAFE);
	assert(!beam.active && !beam.heat && beam.scrap.empty() && p.run().phaseCores == 1);
	while(!p.earth()) p.travel(E::SAFE);
	p.killUfo();
	g.update(110);
	press(g,SDLK_1);
	assert(!p.run().ready);
	for(int i = 0; i < 3; ++i)
	{
		p.ship()->x = 0; p.ship()->y = 0;
		p.run().mission.timer = 15000;
		g.update(16);
	}
	assert(p.returnStack() == LOSE && PlayStats::lastResult().find("Defesa da Terra") == 0);
	g.unload();
}

static void testJourney()
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	assert(!p.earth() && !p.moon() && p.run().sector == 1);
	snapshot(g, "cemiterio");
	auto map = p.tileMap()->cells();
	p.ship()->hp = 65;
	p.fuel() = 72;
	p.ship()->x = p.run().targetX - p.ship()->w/2;
	p.ship()->y = p.run().targetY - p.ship()->h/2;
	g.update(16);
	assert(p.run().mission.steps == 1 && !p.run().mission.bonus && p.run().percent() == 20 && p.ship()->hp == 70 && p.ufo()->hp == p.ufo()->maxHp-2);
	p.killUfo();
	assert(p.run().panel == E::TECHNOLOGY);
	auto offer = p.run().offer;
	assert(offer[0] != offer[1] && offer[0] != offer[2] && offer[1] != offer[2]);
	int t = p.gameTimeMs();
	float fuel = p.fuel();
	g.update(110);
	snapshot(g, "tecnologias");
	press(g, SDLK_RIGHT);
	press(g, SDLK_RETURN);
	assert(p.gameTimeMs() == t && p.fuel() == fuel && p.run().level[offer[1]] == 1);
	p.gameTimeMs() = 190000;
	for(int i = 1; i < 6; ++i)
	{
		auto &m = p.run().mission;
		int originalCharge = p.run().charge;
		p.run().charge = p.run().required();
		p.updateJourney(0);
		assert(!p.run().ready);
		p.run().charge = originalCharge;
		if(i == 2)
		{
			p.ship()->y = p.worldHeight()-120;
			m.timer = 6099;
			p.updateJourney(16);
			assert(!m.steps && m.misses == 1 && !m.bonus);
		}
		if(i == 5)
		{
			p.ship()->x = p.run().targetX-47;
			p.ship()->y = p.run().targetY-50;
			p.updateJourney(100);
			assert(!m.steps && !m.timer);
			InputManager::getInstance().injectKeyDown(SDLK_e,true);
			p.updateBeam(16);
			InputManager::getInstance().injectKeyDown(SDLK_e,false);
			assert(p.beam().active);
		}
		for(int j = m.steps; j < m.goal(i); ++j)
		{
			p.ship()->x = p.run().targetX-47;
			p.ship()->y = p.run().targetY-50;
			if(i == 2) m.timer = 6099;
			if(i == 5 && !j)
			{
				p.ship()->x -= 120;
				Camera::getInstance().bind(p.ship());
				p.updatePanel();
				snapshot(g,"estacao");
			}
			p.updateJourney(16);
			if(i == 3 || i == 5)
			{
				assert(m.steps == j && m.timer == 16);
				for(int tick = 0; tick < 200 && m.steps == j; ++tick) p.updateJourney(16);
			}
			assert(m.steps == j+1);
			if(p.run().panel == E::TECHNOLOGY)
			{
				if(p.cinema().impactMs) g.update(110);
				press(g,SDLK_1);
			}
		}
		assert(p.run().ready && !p.earth() && p.run().panel == E::FLIGHT);
		assert(p.run().charge >= p.run().required());
		p.ship()->hp = i == 1 ? 70 : 90;
		p.ship()->x = p.run().targetX - p.ship()->w/2;
		p.ship()->y = p.run().targetY - p.ship()->h/2;
		g.update(16);
		assert(p.run().panel == E::ROUTE && p.returnState() == STATE);
		int score = p.score();
		int time = p.gameTimeMs();
		if(i == 1) snapshot(g, "rotas");
		press(g, i == 1 ? SDLK_1 : i == 2 ? SDLK_2 : SDLK_3);
		assert(p.run().sector == i+1 && !p.run().ready && !p.run().charge);
		assert(p.cinema().jumpMs == 760);
		g.update(380);
		if(i == 1) snapshot(g,"salto");
		if(i == 2) press(g,SDLK_RETURN);
		else g.update(380);
		assert(!p.cinema().jumpMs && !p.run().elapsed);
		assert(p.run().level[offer[1]] >= 1 && p.score() == score && p.gameTimeMs() == time);
		assert(p.ship()->hp == 90 && p.ship()->getShieldTime() == 4000);
		assert(p.projectiles().empty() && p.mines().empty() && !p.chainTimer());
		if(i == 1)
		{
			assert(p.asteroids().size() > 20 && p.run().route == E::SAFE);
			snapshot(g, "cinturao");
		}
		if(i == 2)
		{
			assert(p.run().panel == E::ENCOUNTER);
			snapshot(g, "evento");
			press(g, p.run().event == E::TOLL ? SDLK_3 : SDLK_2);
			assert(p.run().event == E::NONE && p.run().panel == E::FLIGHT);
			p.run().stormClock = 6999;
			g.update(16);
			assert(p.run().stormX > 0);
			snapshot(g, "nebulosa");
		}
		if(i == 3)
		{
			p.ship()->x = p.wellX(0) - 47;
			p.ship()->y = p.wellY(0) - 50;
			Camera::getInstance().bind(p.ship());
			snapshot(g, "gravidade");
		}
		if(i == 4)
		{
			assert(p.run().route == E::DANGER);
			p.ufoShootTimer() = 1;
			g.update(16);
			assert(p.projectiles().enemyShotsFired() > 0);
			snapshot(g, "colonia");
		}
	}
	assert(p.earth() && p.moon() && !p.gatePassed());
	p.ship()->x = p.earth()->x;
	p.ship()->y = p.earth()->y;
	p.checkCollision(0);
	assert(p.returnState() == STATE);
	p.run().charge = p.run().required();
	assert(p.fleet().currentAttack().kind == FleetDirector::REGENT && g.update(16) == STATE && !p.run().ready);
	p.run().charge = 0;
	p.ufo()->maxHp = p.ufo()->hp = 26;
	int before = p.score();
	p.fuel() = 50;
	for(int n = 0; n < 5; ++n)
	{
		p.ship()->x = p.run().targetX-47;
		p.ship()->y = p.run().targetY-50;
		p.run().mission.timer = 0;
		if(!n)
		{
			p.ship()->x += 170;
			Camera::getInstance().bind(p.ship());
			p.updatePanel();
			snapshot(g,"invasor");
			p.ship()->x -= 170;
		}
		p.updateJourney(16);
		assert(p.run().mission.steps == n+1 && !p.run().ready);
	}
	assert(p.ufo() && p.ufo()->hp == 4);
	assert(p.fuel() == 65 && p.score() == before+5*50+300 && p.run().upgrades == 1);
	p.updateJourney(16);
	assert(p.fuel() == 65 && p.score() == before+5*50+300 && p.run().upgrades == 1);
	p.ship()->x = p.run().targetX-47;
	p.ship()->y = p.run().targetY-50;
	p.updateJourney(16);
	p.ship()->x = p.earth()->x;
	p.ship()->y = p.earth()->y;
	assert(!p.ufo() && !p.ufoRespawnTimer() && p.run().panel == E::TECHNOLOGY && p.run().ready);
	g.update(110);
	press(g, SDLK_1);
	assert(g.update(16) == STATE_WINLOSE && p.returnStack() == WIN);
	assert(PlayStats::lastResult().find("Terra alcançada") == 0);
	int finalScore = PlayStats::lastScore();
	g.unload();
	StateWinLose ending;
	ending.load(WIN);
	assert(ending.epilogueText() && ending.epilogueText()->getWidth() < 900);
	snapshot(ending, "final");
	ending.unload();
	PlayStats::bestScoreM(MODE_JOURNEY, DIF_NORMAL) = -1;
	StateGame retry;
	retry.load(RETRY_MAP);
	StateGameTestProbe pr(retry);
	assert(PlayStats::bestScoreM(MODE_JOURNEY, DIF_NORMAL) == finalScore);
	assert(!pr.run().acquired && pr.run().sector == 1 && pr.tileMap()->cells() == map);
	pr.killUfo();
	assert(pr.run().offer == offer);
	retry.unload();
}

static void testModules()
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	for(auto &level : p.run().level) level = 1;
	p.ship()->hp = 50;
	p.fuel() = 30;
	p.addKillScore(20, 0, 0);
	assert(p.fuel() == 34);
	auto *item = new PowerUp(p.powerUpSprite(0), p.ship()->x + 180, p.ship()->y, 0);
	p.powerUps().emplace_back(item);
	float x = item->x;
	p.updateModules(16);
	assert(item->x < x && p.ship()->engineFactor() > 1);
	float oldY = p.ship()->y;
	press(g, SDLK_LSHIFT);
	assert(p.ship()->y < oldY - 100 && p.run().echoMs == 1550);
	p.ufo()->x = p.echoX() + 140;
	p.ufo()->y = p.echoY();
	x = p.ufo()->x;
	p.updateModules(16);
	assert(p.ufo()->x < x);
	p.updateUfoBehavior(16);
	assert(p.ufo()->chaseTarget() == p.echoAnchor());
	assert(p.collisionCost(12) < 12 && !p.ship()->dashCooldown());
	p.updateModules(1800);
	p.updateUfoBehavior(16);
	assert(p.ufo()->chaseTarget() == p.ship());
	for(auto &level : p.run().level) level = 3;
	press(g, SDLK_ESCAPE);
	assert(p.paused() && p.moduleLine(0)->getWidth() < 810 && p.moduleLine(1)->getWidth() < 810);
	snapshot(g, "pausa-modulos");
	press(g, SDLK_ESCAPE);
	p.run().draft();
	assert(p.run().offer[0] == E::TECH_COUNT && p.run().offer[2] == E::TECH_COUNT+2);
	g.unload();

	for(auto event : {E::STATION, E::HITCHHIKER, E::WORMHOLE, E::STALKER, E::TRADER})
	{
		StateGame game;
		game.load();
		StateGameTestProbe pg(game);
		pg.run().events[0] = event;
		pg.travel(E::UNKNOWN);
		assert(pg.run().panel == E::ENCOUNTER);
		pg.fuel() = 20;
		if(event == E::STATION)
		{
			pg.ship()->hp = 10;
			press(game, SDLK_1);
			assert(pg.run().panel == E::ENCOUNTER && pg.ship()->hp == 10 && pg.fuel() == 20);
			pg.ship()->hp = 100;
		}
		if(event == E::TRADER || event == E::WORMHOLE)
		{
			press(game, SDLK_1);
			assert(pg.run().panel == E::ENCOUNTER && pg.fuel() == 20);
			pg.fuel() = 70;
		}
		press(game, SDLK_1);
		if(event == E::STATION) assert(pg.fuel() == 100 && pg.ship()->hp == 90);
		if(event == E::HITCHHIKER) assert(pg.run().passenger);
		if(event == E::WORMHOLE) assert(pg.run().percent() == 35 && pg.fuel() == 45);
		if(event == E::STALKER)
		{
			float px = pg.pursuerX();
			game.update(16);
			assert(pg.pursuerX() < px);
		}
		if(event == E::TRADER) assert(pg.run().panel == E::TECHNOLOGY && pg.fuel() == 40);
		game.unload();
	}
}

static void testEvolutions(Uint8 *keys)
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = 42;
	StateGame game;
	game.load();
	StateGameTestProbe p(game);
	auto &r = p.run();
	assert(E::TECH_COUNT == 24);
	std::array<bool,E::TECH_COUNT> found{};
	for(unsigned seed = 1; seed <= 500; ++seed)
	{
		E a, b;
		a.begin(seed);
		b.begin(seed);
		a.draft();
		b.draft();
		assert(a.offer == b.offer);
		for(int id : a.offer)
		{
			assert(id >= 0 && id < E::TECH_COUNT && std::count(a.offer.begin(),a.offer.end(),id) == 1);
			found[id] = true;
			assert(*a.family(id) && *E::techName(id) && !a.techDetail(id).empty() && !a.techValue(id).empty());
		}
	}
	for(bool seen : found) assert(seen);
	for(int i = 0; i < E::EVOLUTION_COUNT; ++i)
	{
		auto id = static_cast<E::Evolution>(i);
		const auto &recipe = E::recipes[i];
		r.level.fill(0);
		r.level[recipe.a] = 3;
		r.level[recipe.b] = 1;
		r.focus = recipe.b;
		r.upgrades = 1;
		r.draft();
		assert(!r.evolved(id) && r.offer[0] == recipe.b && r.fusionFor(recipe.b) == &recipe);
		p.openChoice();
		if(!i) snapshot(game,"fusao");
		press(game,SDLK_1);
		assert(r.evolved(id) && !r.upgrades && r.level[recipe.b] == 3);
		r.draft();
		for(int offered : r.offer) assert(offered != recipe.a && offered != recipe.b);
		r.panel = E::FLIGHT;
	}
	auto &shots = p.projectiles().allBullets();
	p.updateModules(16);
	assert(shots.size() == 3 && p.beamRange() == 365);
	shots.clear();
	r.level.fill(0);
	r.level[E::MAGNET] = r.level[E::WELL] = 3;
	float x = p.ship()->x+47, y = p.ship()->y+50;
	p.beam().scrap.push_back({x+420,y,1000});
	p.updateModules(100);
	assert(p.beam().scrap.back().x < x+400);
	r.level[E::REPAIR] = 2;
	r.level[E::CHAIN] = 2;
	p.ship()->hp = 60;
	p.addKillScore(10,x,y);
	assert(p.ship()->hp == 62 && shots.empty());
	p.projectiles().releaseDischarges();
	assert(shots.size() == 6);
	shots.clear();
	r.level.fill(0);
	r.level[E::RECYCLE] = r.level[E::KINETIC] = 3;
	p.fuel() = 40;
	p.ship()->setShield(0);
	assert(p.collisionCost(20) == 11 && p.fuel() == 48 && p.ship()->getShieldTime() == 1500);
	r.level.fill(0);
	r.level[E::WARP] = r.level[E::CLONE] = r.level[E::UNSTABLE] = 3;
	p.dashModules(x,y);
	p.updateModules(16);
	assert(p.ship()->boosted() && shots.size() == 2);
	shots.clear();
	r.level.fill(0);
	r.level[E::ARC] = r.level[E::REPULSE] = 2;
	shots.emplace_back(x,y,0,0,500,1,0,true);
	p.dashModules(x,y);
	assert(shots.empty());
	p.projectiles().releaseDischarges();
	assert(shots.size() == 12);
	shots.clear();
	r.level.fill(0);
	r.level[E::CAPACITOR] = r.level[E::PHASE] = r.level[E::RAPID] = r.level[E::FURY] = 2;
	p.ship()->setShield(0);
	p.ship()->rechargeDash();
	float fuel = p.fuel();
	keys[SDLK_SPACE] = 1;
	press(game,SDLK_LSHIFT);
	keys[SDLK_SPACE] = 0;
	assert(p.ship()->dashCooldown() == DASH_RECHARGE-600 && p.ship()->getShieldTime() == 500);
	assert(p.shotCooldown() == 160 && p.fuel() < fuel-.39f);
	assert(!shots.empty() && shots.front().damage == 3 && !shots.front().rock);
	p.travel(E::SAFE);
	assert(r.level[E::CAPACITOR] == 2 && shots.empty());
	r.level.fill(0);
	r.level[E::COOLER] = 2;
	p.beam().heat = 6000;
	p.updateBeam(500);
	assert(p.beam().heat == 2000);
	r.level[E::CHRONO] = 3;
	shots.emplace_back(50,80,1,0,500,1,200,true);
	p.updateBullets(100);
	assert(shots.size() == 1 && fabsf(shots.front().x-120) < .01f && shots.front().life == 400);
	shots.clear();
	r.level[E::OVERDRIVE] = 2;
	r.level[E::ECONOMY] = 1;
	p.updateModules(16);
	assert(fabsf(p.ship()->engineFactor()-1.2f) < .001f);
	p.fuel() = 70;
	p.updateFuel(1000);
	assert(fabsf(p.fuel()-(70-GameSettings::fuelDrainPerSec()*1.4f*.88f)) < .001f);
	r.level[E::RISK] = 2;
	p.ship()->setShield(0);
	shots.emplace_back(p.ship()->x+47,p.ship()->y+50,0,0,300,6,0,true);
	int life = p.ship()->hp;
	p.checkCollision(0);
	assert(p.ship()->hp == life-10);
	p.travel(E::SAFE);
	r.level[E::RESONANCE] = 2;
	p.ship()->x = r.targetX-47;
	p.ship()->y = r.targetY-50;
	p.updateJourney(2400);
	assert(p.ufo()->hp == p.ufo()->maxHp-4);
	r.level[E::MASS] = 2;
	p.beam().active = true;
	p.beam().rocks = 1;
	p.updateBeam(16);
	assert(shots.size() == 1 && shots.front().damage == 8 && shots.front().rock);
	game.unload();
	GameSettings::gameMode() = MODE_PTS;
	E arcade;
	arcade.begin(42);
	for(int n = 0; n < 30; ++n)
	{
		arcade.draft();
		for(int id : arcade.offer) assert(id < E::ABDUCTION || id >= E::TECH_COUNT);
		if(arcade.offer[0] < E::TECH_COUNT) ++arcade.level[arcade.offer[0]];
	}
	assert(!arcade.evolved(E::ARMY));
}

static void testPursuit()
{
	using E = Expedition;
	using F = FleetDirector;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = 42;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	auto &w = p.run().wanted;
	auto &drones = p.fleet().allDrones();
	assert(w.rank == 1 && !w.alert);
	assert(p.run().upgrades == 0);
	for(int i = 0; i < 4; ++i) p.addKillScore(20,0,0);
	assert(w.rank == 2 && w.alert == 4);
	p.updatePursuit(899);
	assert(drones.empty());
	p.updatePursuit(1);
	assert(drones.size() == 1 && drones[0].role == F::INTERCEPTOR);
	int score = p.score();
	p.addKillScore(20,0,0);
	assert(p.score() == score+50);
	assert(w.provoke(4) && w.rank == 3);
	p.updatePursuit(900);
	assert(drones.size() == 1 && drones.front().role == F::HUNTER && drones.front().hp == 4);
	assert(w.provoke(6) && w.rank == 4);
	p.updatePursuit(900);
	assert(drones.size() == 3 && drones[1].role == F::ELITE);
	assert(w.provoke(7) && w.rank == 5);
	p.updatePursuit(2399);
	assert(!w.motherHP);
	p.updatePursuit(1);
	assert(w.motherHP == E::Pursuit::MAX_HP && p.dangerLevel() == 2);
	assert(p.cinema().introMs == 1500);
	g.update(16);
	for(int frame = 0; frame < 45; ++frame) g.update(16);
	assert(p.cinema().introMs == 764 && Camera::getInstance().width() > SCREEN_W);
	snapshot(g,"chegada");
	p.updatePanel();
	snapshot(g,"nave-mae");
	press(g,SDLK_ESCAPE);
	int volley = w.volley;
	g.update(500);
	assert(w.volley == volley);
	press(g,SDLK_ESCAPE);
	w.volley = 1;
	p.updatePursuit(16);
	assert(p.projectiles().enemyShotsFired() >= 5);
	auto &shots = p.projectiles().allBullets();
	shots.emplace_back(w.x,w.y,0,0,500,4,100,false,true);
	p.updateBullets(16);
	assert(w.motherHP == E::Pursuit::MAX_HP-4);
	p.travel(E::SAFE);
	assert(w.motherHP == E::Pursuit::MAX_HP-4 && drones.empty());
	score = p.score();
	p.fuel() = 20;
	int boss = p.ufo()->hp;
	shots.emplace_back(w.x,w.y,0,0,500,30,100,false);
	p.updateBullets(16);
	assert(w.defeated && !w.motherHP && w.rank == 1 && w.alert == 0);
	assert(p.fuel() == 50 && p.score() == score+1600 && p.run().upgrades == 1);
	assert(p.ufo()->hp == boss && p.run().panel == E::FLIGHT);
	w.provoke(30);
	assert(w.rank == 4);
	g.unload();
	StateGame retry;
	retry.load(RETRY_MAP);
	StateGameTestProbe pr(retry);
	assert(pr.run().wanted.rank == 1 && !pr.run().wanted.defeated && !pr.run().upgrades);
	retry.unload();
}

static void testFleet()
{
	GameSettings::gameMode() = MODE_JOURNEY;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	assert(p.fleet().currentAttack().kind == FleetDirector::SCOUT);
	p.travel(Expedition::UNKNOWN);
	if(p.run().panel == Expedition::ENCOUNTER) press(g, SDLK_2);
	float x = p.ship()->x + 47, y = p.ship()->y + 50;
	p.ufo()->x = x + 420 - p.ufo()->w/2;
	p.ufo()->y = y - 230 - p.ufo()->h/2;
	p.fleet().currentAttack().cooldown = 1;
	p.updateUfoBehavior(16);
	assert(p.fleet().currentAttack().kind == FleetDirector::LANCER && p.fleet().currentAttack().warning == 1100);
	float dir = p.fleet().currentAttack().dx, ox = p.ufo()->x;
	snapshot(g, "ariete");
	p.specialAttack(1100, x + 700, y);
	assert(p.fleet().currentAttack().dash && p.ufo()->x == ox && p.fleet().currentAttack().dx == dir);
	p.specialAttack(200, x + 700, y);
	assert(p.ufo()->x < ox - 100 && p.ufo()->y > y - 200);

	p.travel(Expedition::SAFE);
	assert(p.fleet().currentAttack().kind == FleetDirector::HIVE &&
	       p.fleet().allDrones().empty() && !p.fleet().currentAttack().dash);
	p.ufo()->x = x + 300;
	p.ufo()->y = p.ship()->y - 220;
	p.fleet().currentAttack().cooldown = 1;
	p.updateUfoBehavior(16);
	assert(p.fleet().allDrones().size() == 1 && p.fleet().allDrones()[0].gunner);
	auto d = p.fleet().allDrones()[0];
	assert(p.hitDrone(d.x, d.y) && p.fleet().allDrones()[0].hp == 1);
	assert(p.hitDrone(d.x, d.y) && p.fleet().allDrones().empty() && p.score() == 40);
	y = p.ship()->y + 50;
	p.ship()->setShield(1);
	p.ship()->update(16);
	p.launchDrone(x + 90, y, false);
	p.updateDrones(16);
	assert(p.fleet().allDrones()[0].timer > 0 && p.ship()->hp == 100);
	p.updateDrones(950);
	assert(p.fleet().allDrones().empty() && p.ship()->hp == 92);
	for(int n = 0; n < 3; ++n) p.travel(Expedition::DANGER);
	assert(p.fleet().currentAttack().kind == FleetDirector::REGENT && p.fleet().allDrones().empty());
	p.ufo()->x = x + 420;
	p.ufo()->y = p.ship()->y - 260;
	p.fleet().currentAttack().volley = 1;
	p.ufo()->hp = p.ufo()->maxHp / 2;
	p.updateUfoBehavior(16);
	assert(p.projectiles().enemyShotsFired() == 9 && p.fleet().allDrones().size() == 1);
	p.launchDrone(x + 220, p.ship()->y - 70, false);
	p.fleet().allDrones()[1].timer = 650;
	p.updateBullets(440);
	p.updatePanel();
	snapshot(g, "regente");
	g.unload();
}

static void testHangar()
{
	using H = Hangar;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::daily() = false;
	auto &h = PlayStats::hangar();
	assert(h.logs == 7 && h.scrap >= 12);
	assert(!PlayStats::equip(H::LOGS, 1));
	int balance = h.scrap;
	StateMenu menu;
	menu.load();
	auto key = [&](int code) {
		auto &im = InputManager::getInstance();
		im.injectKeyDown(code, true);
		assert(menu.update(16) == STATE);
		im.injectKeyDown(code, false);
	};
	key(SDLK_g);
	assert(menu.isInHangar());
	key(SDLK_DOWN);
	snapshot(menu, "hangar");
	key(SDLK_RETURN);
	assert(h.active(H::HULL) == H::VESPER && h.scrap == balance - 12);
	key(SDLK_UP);
	key(SDLK_RETURN);
	key(SDLK_DOWN);
	key(SDLK_RETURN);
	assert(h.scrap == balance - 12);
	key(SDLK_6);
	snapshot(menu, "diario");
	key(SDLK_ESCAPE);
	assert(!menu.isInHangar());
	menu.unload();
	h = Hangar();
	PlayStats::load();
	assert(h.active(H::HULL) == H::VESPER && h.scrap == balance - 12 && h.logs == 7);
	h.scrap = 0;
	assert(!PlayStats::equip(H::HULL, H::ATLAS) && h.active(H::HULL) == H::VESPER);
	h.scrap = 60;
	for(int i = H::STARTER; i <= H::CONTRACT; ++i) assert(PlayStats::equip(i, 1));
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	p.updateModules(16);
	assert(p.ship()->engineFactor() > 1 && p.collisionCost(10) == 13 && p.effects().paint == 1);
	assert(p.fuel() == 80 && p.run().level[Expedition::MAGNET] == 1);
	assert(std::count(p.run().events.begin(), p.run().events.end(), Expedition::RELAY) == 1);
	p.fleet().setPatrolTimer(1);
	p.updateDrones(16);
	assert(!p.fleet().allDrones().empty());
	p.run().events[0] = Expedition::RELAY;
	p.travel(Expedition::UNKNOWN);
	press(g, SDLK_1);
	assert(p.run().percent() == 50 && p.ship()->hp == 85 && p.run().hull == H::VESPER);
	g.unload();

	for(int i = H::HULL; i <= H::CONTRACT; ++i) assert(PlayStats::equip(i, 2));
	StateGame heavy;
	heavy.load();
	StateGameTestProbe ph(heavy);
	ph.updateModules(16);
	assert(ph.ship()->engineFactor() < 1 && ph.collisionCost(10) == 7);
	assert(ph.run().level[Expedition::WARP] && ph.run().contract == H::VACUUM);
	ph.updateFuel(1000);
	assert(fabsf(ph.fuel() - 78.8f) < .01f);
	ph.ship()->hp = 60;
	ph.run().events[0] = Expedition::SALVAGE;
	ph.travel(Expedition::UNKNOWN);
	press(heavy, SDLK_1);
	assert(ph.ship()->hp == 95 && fabsf(ph.fuel() - 58.8f) < .01f);
	balance = h.scrap;
	ph.endGame(false);
	ph.endGame(false);
	assert(PlayStats::lastScrap() == 4+PlayStats::logbook().bonus && h.scrap == balance+PlayStats::lastScrap());
	heavy.unload();

	GameSettings::daily() = true;
	StateGame daily;
	daily.load();
	StateGameTestProbe pd(daily);
	assert(pd.run().hull == 0 && pd.run().contract == 0 && !pd.run().acquired);
	assert(pd.fuel() == 100 && pd.effects().paint == 2);
	assert(std::count(pd.run().events.begin(), pd.run().events.end(), Expedition::SALVAGE) == 0);
	daily.unload();
	GameSettings::daily() = false;
	GameSettings::gameMode() = MODE_TRAV;
	assert(h.active(H::HULL) == 0 && h.active(H::STARTER) == 0);
	FILE *legacy = fopen(PLAYSTATS_FILE, "w");
	assert(legacy);
	fputs("best0_1=994\nufos=9\n", legacy);
	fclose(legacy);
	PlayStats::load();
	assert(!h.scrap && !h.owned && !h.equipped[0] && PlayStats::bestScore(1) == 994);
	h.equipped = {{-1, 500, 3, 1, 2}};
	h.scrap = -10;
	h.validate();
	for(auto slot : h.equipped) assert(slot == 0);
	assert(h.scrap == 0);
	assert(PlayStats::totalUfos() == 9);
}

static void testRadio()
{
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::daily() = false;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	auto &radio = p.radio();
	auto &score = p.soundtrack();
	assert(p.dashSound()->hasSound() && p.installSound()->hasSound() &&
	       p.jumpSound()->hasSound() && p.reserveSound()->hasSound());
	assert(!p.music() && Mix_Playing(0) && Mix_Playing(1) && Mix_Playing(2));
	assert(p.sfxEngine()->activeChannel() >= 3);
	assert(score.layerVolume(0) > 0 && !score.layerVolume(1) && !score.layerVolume(2));
	assert(p.dangerLevel() == 0);
	p.ship()->hp = 45;
	assert(p.dangerLevel() == 1);
	p.ship()->hp = 15;
	assert(p.dangerLevel() == 2);
	for(int i = 0; i < 100; ++i) score.update(16, p.dangerLevel(), false);
	assert(score.layerVolume(1) > 65 && score.layerVolume(2) > 50);
	for(int i = 0; i < 100; ++i) score.update(16, 0, true);
	assert(score.layerVolume(1) < 30 && score.layerVolume(2) < 30);
	for(int i = 0; i < 900; ++i) score.update(16, 0, false);
	assert(!score.layerVolume(1) && !score.layerVolume(2));
	p.ship()->hp = 100;

	Audio::setSoundVolume(48);
	Audio::setMusicVolume(80);
	assert(Mix_Volume(1, -1) == 80 && Mix_Volume(p.sfxEngine()->activeChannel(), -1) == 48);
	Audio::toggleMute();
	assert(!Mix_Volume(1, -1) && !Mix_Volume(p.sfxEngine()->activeChannel(), -1));
	Audio::setMusicVolume(64);
	assert(!Audio::isMuted() && Mix_Volume(p.sfxEngine()->activeChannel(), -1) == 48);
	Audio::setSoundVolume(MIX_MAX_VOLUME);
	Audio::setMusicVolume(MIX_MAX_VOLUME);

	assert(PlayStats::radioOn());
	radio.update(4199, Expedition::NONE);
	assert(!radio.visible());
	radio.update(1, Expedition::NONE);
	assert(radio.visible() && radio.currentVoice() == FlightRadio::BIA);
	snapshot(g, "bia");
	int remaining = radio.remainingMs();
	press(g, SDLK_ESCAPE);
	g.update(500);
	assert(p.paused() && radio.remainingMs() == remaining);
	press(g, SDLK_b);
	assert(!radio.visible() && !PlayStats::radioOn());
	PlayStats::radioOn() = true;
	PlayStats::load();
	assert(!PlayStats::radioOn());
	press(g, SDLK_b);
	press(g, SDLK_ESCAPE);

	for(int n = 1; n <= 6; ++n)
	{
		radio.enter(n);
		for(int i = 0; i < 2; ++i)
		{
			radio.update(i ? 21000 : 4200, Expedition::NONE);
			assert(radio.visible() && radio.messageWidth() < 1010);
		}
	}
	for(int e = 0; e < Expedition::NONE; ++e)
	{
		radio.enter(3);
		auto event = static_cast<Expedition::Event>(e);
		for(int ms : {4200, 21000, 15000}) radio.update(ms, event);
		assert(radio.currentChapter() == 3 && radio.messageWidth() < 1010);
	}
	unsigned seed = PlayStats::runSeed();
	for(unsigned sample : {0u, 255u})
	{
		PlayStats::runSeed() = sample;
		radio.resetHeard();
		for(int i = 0; i < FlightRadio::COUNT; ++i)
		{
			radio.clear();
			auto cue = static_cast<FlightRadio::Cue>(i);
			radio.react(cue);
			radio.update(16, Expedition::NONE);
			assert(radio.visible() && radio.messageWidth() < 1010);
			radio.clear();
			radio.react(cue);
			assert(radio.pendingCue() == FlightRadio::COUNT);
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
	PlayStats::clearCachedMaps();
	PlayStats::load();
	GameSettings::difficulty() = DIF_NORMAL;
	assert(PlayStats::dailyBestToday() == 456 && PlayStats::bestTime(42) == 5234);
	GameSettings::gameMode() = MODE_TRAV;
	assert(PlayStats::dailyBestToday() == 123);
	unsigned map = PlayStats::runSeed();
	int normalBest = PlayStats::bestScore(DIF_NORMAL);
	PlayStats::lastTimeMs() = 4567;
	PlayStats::saveRun(200000,0,0,true);
	assert(PlayStats::dailyTimeToday() == 4567 && PlayStats::bestTime(map) == 4567);
	assert(PlayStats::bestScore(DIF_NORMAL) == normalBest && !PlayStats::beatRecord());
	GameSettings::daily() = false;
	assert(PlayStats::bestTime(map) == -1);
}

static void testCinema()
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = 42;
	GameSettings::reduceFlash() = false;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	p.travel(E::SAFE);
	auto &s = *p.ship();
	auto &fx = p.effects();
	p.planets().clear();
	p.asteroids().resize(1);
	auto &a = *p.asteroids()[0];
	float x = s.x+s.w/2, y = s.y+s.h/2;
	a.x = s.x-a.w-2;
	a.y = s.y-a.h-9;
	p.checkNearMiss(x-5,y,16);
	assert(!p.cinema().slowMs); // escudo
	s.setShield(0);
	p.checkNearMiss(x-3,y,16);
	assert(!p.cinema().slowMs); // deriva lenta
	p.checkNearMiss(x-5,y,16);
	assert(p.cinema().slowMs == 320);
	a.vx = a.vy = 0;
	press(g,SDLK_ESCAPE);
	g.update(100);
	assert(p.cinema().slowMs == 320 && !p.run().elapsed);
	press(g,SDLK_ESCAPE);
	g.update(304);
	assert(!p.cinema().slowMs && p.run().elapsed == 128 && p.gameTimeMs() == 128);
	p.checkNearMiss(x-5,y,16);
	assert(!p.cinema().slowMs && p.cinema().cooldown == 5180 && !p.tookDamage());

	fx.debris(x,y,100);
	assert(fx.shardCount() == 72);
	s.setVelocity(.5f,0);
	fx.update(1500,s);
	assert(fx.shardCount() == 72 && fx.trailCount() == 2);
	s.stop();
	fx.update(6000,s);
	assert(!fx.shardCount() && !fx.trailCount());
	s.hp = 30;
	p.ufo()->x = s.x+180;
	p.ufo()->y = s.y-130;
	p.ufo()->hp = 1;
	p.updatePanel();
	snapshot(g,"avarias");
	p.killUfo();
	snapshot(g,"impacto");
	press(g,SDLK_1);
	assert(p.cinema().impactMs == 94 && p.run().panel == E::TECHNOLOGY);
	press(g,SDLK_f);
	assert(GameSettings::reduceFlash() && !p.cinema().impactMs);
	press(g,SDLK_1);
	p.run().panel = E::ROUTE;
	p.openChoice();
	press(g,SDLK_1);
	assert(!p.cinema().jumpMs);
	p.run().wanted.provoke(22);
	p.updatePursuit(2400);
	assert(p.run().wanted.motherHP && !p.cinema().introMs);
	p.killUfo();
	assert(!p.cinema().impactMs && !fx.shardCount());
	p.ship()->setVelocity(.5f,0);
	fx.update(16,*p.ship());
	assert(!fx.trailCount());
	g.unload();
	GameSettings::reduceFlash() = false;
}

static void testMeetings(Uint8 *keys)
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::daily() = false;
	bool seen[E::NONE] = {};
	for(int seed = 1; seed <= 100; ++seed)
	{
		E a,b;
		a.begin(seed);
		b.begin(seed);
		assert(a.events == b.events);
		int friends[3] = {};
		for(auto event : a.events)
		{
			assert(event < E::NONE && std::count(a.events.begin(),a.events.end(),event) == 1);
			seen[event] = true;
			a.event = event;
			if(a.hasContact()) ++friends[a.contact()];
		}
		assert(friends[0]+friends[1]+friends[2] == 3);
		assert(friends[0] == 2 || friends[1] == 2 || friends[2] == 2);
	}
	for(int i = E::BLITZ; i < E::NONE; ++i) assert(seen[i]);

	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	auto &r = p.run();
	auto meet = [&](E::Event event) {
		r.event = event;
		r.panel = E::ENCOUNTER;
		p.openChoice();
	};
	r.events[0] = E::BLITZ;
	p.travel(E::UNKNOWN);
	snapshot(g,"blitz");
	p.ship()->hp = 60;
	p.fuel() = 50;
	press(g,SDLK_1);
	assert(p.ship()->hp == 80 && p.fuel() == 35);
	meet(E::TOLL);
	assert(r.greeting().find("renovou") != std::string::npos);
	snapshot(g,"pedagio");
	press(g,SDLK_1);
	assert(p.ship()->getShieldTime() == 12000 && p.fuel() == 20);
	meet(E::TOLL);
	press(g,SDLK_2);
	assert(p.ship()->hp == 70 && r.percent() == 25);
	p.fuel() = 0;
	meet(E::TOLL);
	press(g,SDLK_1);
	assert(r.panel == E::ENCOUNTER && p.choices().selectedIndex() == 2 && r.contacts[0] == 4);
	press(g,SDLK_RETURN);
	assert(r.wanted.alert == 4 && r.contacts[0] == 5 && r.event == E::NONE);
	meet(E::BLITZ);
	press(g,SDLK_2);
	assert(r.wanted.alert == 8 && r.contacts[0] == 2);
	p.fuel() = 60;
	meet(E::CRISIS);
	snapshot(g,"pluteco");
	press(g,SDLK_1);
	assert(r.moonBlocks == 3 && p.fuel() == 50);
	p.ship()->setShield(0);
	auto &shots = p.projectiles().allBullets();
	float x = p.ship()->x+47, y = p.ship()->y+50;
	for(int i = 0; i < 3; ++i) shots.emplace_back(x,y,0,0,500,6,0,true);
	p.checkCollision(0);
	assert(shots.empty() && p.ship()->hp == 70 && !r.moonBlocks);
	meet(E::POCKET);
	assert(r.greeting().find("sua lua") != std::string::npos);
	snapshot(g,"bolso");
	p.ship()->hp = 5;
	press(g,SDLK_1);
	assert(r.panel == E::ENCOUNTER && !r.vortexMs);
	p.ship()->hp = 70;
	press(g,SDLK_1);
	assert(p.ship()->hp == 65 && r.vortexMs == 8000);
	shots.emplace_back(x+105,y,0,0,500,6,0,true);
	shots.emplace_back(x+105,y,0,0,500,6,0,false);
	shots.emplace_back(x+130,y,0,0,500,6,0,true);
	p.checkCollision(0);
	assert(shots.size() == 2 && !shots.front().enemy && shots.back().enemy);
	shots.clear();
	p.travel(E::SAFE);
	assert(!r.vortexMs);
	meet(E::BAZAAR);
	snapshot(g,"mercado");
	press(g,SDLK_1);
	assert(r.warrantyMs == 15000);
	keys[SDLK_SPACE] = 1;
	g.update(16);
	keys[SDLK_SPACE] = 0;
	assert(p.shotCooldown() == 110);
	p.updateJourney(14983);
	assert(r.warrantyMs == 1);
	p.updateJourney(1);
	assert(!r.warrantyMs);
	meet(E::PIX);
	assert(r.greeting().find("quinze segundos") != std::string::npos);
	snapshot(g,"pix");
	int balance = PlayStats::hangar().scrap;
	press(g,SDLK_1);
	int trade = r.scrapTrade;
	assert((trade == 1 || trade == -1) && balance == PlayStats::hangar().scrap);
	meet(E::PIX);
	press(g,SDLK_1);
	assert(trade == r.scrapTrade);
	auto contacts = r.contacts;
	p.endGame(false);
	assert(PlayStats::hangar().scrap == balance+5+trade+PlayStats::logbook().bonus);
	g.unload();
	PlayStats::hangar().contacts.fill(0);
	PlayStats::load();
	assert(PlayStats::hangar().contacts == contacts);
	E next;
	next.begin(43);
	assert(next.contacts == contacts);
	GameSettings::daily() = true;
	g.load();
	assert(!r.contacts[0] && !r.contacts[1] && !r.contacts[2]);
	meet(E::PIX);
	press(g,SDLK_2);
	assert(r.contacts[1] == 2 && !r.scrapTrade);
	p.endGame(false);
	g.unload();
	PlayStats::load();
	assert(PlayStats::hangar().contacts == contacts);
	GameSettings::daily() = false;
}

static void testLogbook(Uint8 *keys)
{
	using E = Expedition;
	GameSettings::gameMode() = MODE_TRAV;
	GameSettings::difficulty() = DIF_NORMAL;
	GameSettings::daily() = false;
	FlightCode code;
	assert(code.parse("L120-42-89") && code.apply());
	code.setGoal(5200);
	assert(code.goalLabel() == "Bata o tempo de 5,200 s");
	assert(FlightCode::current(41).goal() == 0);
	assert(GameSettings::seed() == 42 && code.mode == MODE_TRAV && code.difficulty == DIF_NORMAL);
	assert(!code.parse("L120-42-88") && !code.parse("L320-42-89") && !code.parse("L120-042-89"));
	assert(!code.parse("L120-0-00") && !code.parse("L120-9999999999999-00"));
	assert(code.parse(FlightCode::current(4294967295u).str()) && code.seed == 4294967295u);
	code.daily = true;
	assert(!code.apply());
	Ghost g;
	float x,y,a;
	g.sample(0,100,80,179);
	g.sample(50,110,110,-179);
	assert(g.position(25,x,y,a) && x == 105 && y == 95 && fabsf(a) == 180);
	assert(!g.position(51,x,y,a));
	for(int i=2;i<=8000;++i) g.sample(i*50,100,80,0);
	g.sample(400001,200,180,40,true);
	assert(g.path.size() <= 1024 && g.path[0].ms == 0 && g.path.back().ms == 400001);
	assert(FlightLog::weekKey(4*86400+10800-1)+1 == FlightLog::weekKey(4*86400+10800));

	FlightLog journal;
	FlightRecord flight;
	flight.code = FlightCode::current(42);
	flight.code.mode = MODE_JOURNEY;
	flight.sector = 5;
	flight.levels[E::MAGNET] = flight.levels[E::WELL] = 3;
	flight.foes = (1<<FlightLog::SCOUT) | (1<<FlightLog::HUNTER);
	flight.ufos = 3;
	flight.dashes = 12;
	flight.captures = 8;
	flight.shots = 87;
	flight.ms = 98000;
	flight.damage = 37;
	flight.combo = 5;
	flight.kills = 23;
	int w = FlightLog::weekKey();
	int bonuses = 0;
	for(int i=0;i<12;++i)
	{
		flight.won = i%2==0;
		flight.sector = flight.won ? 6 : 5;
		flight.points = 3000+i*250;
		flight.levels[5+i/2] = 2;
		journal.finish(flight,w);
		bonuses += journal.bonus;
	}
	assert(journal.recent.size() == 10 && journal.builds.size() == 5);
	assert(journal.builds[0].points == 5750 && journal.builds[1].points == 5250);
	assert(journal.flights == 12 && journal.wins == 6 && journal.evolutions == 1);
	assert(journal.aliens == flight.foes && (journal.known & 1));
	assert(bonuses == 8 && journal.progress == FlightLog::target(w));
	FlightLog future = journal;
	future.finish(FlightRecord(),w+1);
	assert(future.week == w+1 && !future.progress && !future.bonus);
	PlayStats::logbook() = journal;
	PlayStats::toggleGhost();
	PlayStats::logbook() = FlightLog();
	PlayStats::load();
	auto &loaded = PlayStats::logbook();
	assert(loaded.recent.size() == 10 && loaded.builds.size() == 5 && loaded.known == journal.known);
	assert(loaded.recent[0].levels == flight.levels && loaded.recent[0].damage == 37);
	assert(!loaded.showGhost && loaded.progress == journal.progress && loaded.aliens == journal.aliens);
	PlayStats::toggleGhost();
	StateMenu menu;
	menu.load();
	auto key = [&](int keycode) {
		auto &im = InputManager::getInstance();
		im.injectKeyDown(keycode,true);
		int next = menu.update(16);
		im.injectKeyDown(keycode,false);
		return next;
	};
	key(SDLK_p);
	snapshot(menu,"historico");
	key(SDLK_2);
	snapshot(menu,"montagens");
	key(SDLK_3);
	snapshot(menu,"colecao");
	key(SDLK_4);
	snapshot(menu,"aliens");
	key(SDLK_5);
	snapshot(menu,"semanal");
	key(SDLK_6);
	assert(menu.typing());
	for(char c : std::string("1204288")) key(SDLK_0+c-'0');
	assert(key(SDLK_RETURN) == STATE && menu.typing());
	key(SDLK_BACKSPACE);
	key(SDLK_9);
	snapshot(menu,"convite");
	assert(key(SDLK_RETURN) == STATE_GAME && !menu.typing() && GameSettings::seed() == 42);
	menu.unload();

	GameSettings::daily() = true;
	for(int modifier=1;modifier<=3;++modifier)
	{
		StateGame game;
		game.load();
		StateGameTestProbe p(game);
		p.record().code.seed = 300+modifier-1;
		keys[SDLK_SPACE] = 1;
		press(game,SDLK_LSHIFT);
		keys[SDLK_SPACE] = 0;
		assert(p.record().shots == 1 && p.record().dashes == 1);
		assert(p.ship()->engineFactor() == (modifier == 1 ? 1.15f : 1.f));
		assert(p.ship()->dashCooldown() == DASH_RECHARGE-(modifier == 2 ? 700 : 0));
		assert(p.shotCooldown() == (modifier == 3 ? 165 : 220));
		game.unload();
	}
	assert(loaded.flights == 12); // abandonar pelo menu não fecha uma tentativa
	GameSettings::daily() = false;
}

static void testSafetyRegressions()
{
	// Save com linha ach= curta/antiga nao deve ler alem do terminador.
	for(int i = 0; i < ACH_COUNT; ++i) PlayStats::achFlags()[i] = false;
	FILE *f = fopen(PLAYSTATS_FILE, "w");
	assert(f);
	fputs("ach=1,0,1\nlog stats -7 8 0 0 0 -7 -1 1\nlog run bad 0 -1\nlog ghost xyz\nlog p 0 1 1 0\n", f);
	fclose(f);
	PlayStats::load();
	assert(PlayStats::ach(0) && !PlayStats::ach(1) && PlayStats::ach(2) && !PlayStats::ach(3));
	assert(PlayStats::raceTime(-50) == "00:00,00");
	assert(!PlayStats::logbook().flights && !PlayStats::logbook().week && PlayStats::logbook().ghosts.empty());

	// Animacao rotacionada deve atualizar quadros e ignorar frameTime <= 0.
	Animation anim("img/BoomSheet.png", 100, 8);
	anim.rotoZoom(35.0f);
	anim.setFrameTime(0);
	assert(anim.getFrameTime() == 100);
	int x0 = anim.getClip()->x;
	anim.update(100);
	assert(anim.getClip()->x > x0);
	anim.restart();
	assert(anim.getClip()->x == 0);

	// Tipo de audio invalido nao deixa ponteiros nao inicializados.
	Audio invalid("sfx/boom.wav", 99);
	assert(!invalid.hasSound());

	// Moon com center nulo e TileMap vazio nao causam crash.
	Sprite moonSpr("img/Lua.png");
	Moon orphanMoon(&moonSpr, 1, NULL);
	orphanMoon.update(16);
	TileMap emptyMap(0, 0, 0);
	assert(!emptyMap.solidAt(10, 10));

	// Bounds checks em Hangar, Expedition e GameSettings.
	assert(Hangar::cost(-1, 1) == 0 && Hangar::cost(99, 1) == 0);
	assert(std::string(Expedition::sectorName(99)).empty());
	assert(std::string(Expedition::techName(-1)).empty());

	// Parada do loop de projeteis ao abrir escolha de tecnologia via killUfo.
	GameSettings::gameMode() = MODE_PTS;
	GameSettings::daily() = false;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	p.ufo()->hp = 1;
	ProjectileSystem::Bullet b1 = {p.ufo()->x + p.ufo()->w/2, p.ufo()->y + p.ufo()->h/2, 0, 0, 500, 1, 0, false};
	ProjectileSystem::Bullet b2 = {10, 10, 1.0f, 0, 500, 1, 0, false};
	p.projectiles().allBullets().push_back(b1);
	p.projectiles().allBullets().push_back(b2);
	p.updateBullets(16);
	assert(p.run().panel == Expedition::TECHNOLOGY);
	// b2 nao deve ter avancado apos b1 abrir o painel de tecnologia.
	assert(p.projectiles().allBullets().size() == 1 && p.projectiles().allBullets()[0].x == 10.0f);
	g.unload();
}

int main()
{
	SDLBase::loadSDL();
	SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
	InputManager &im = InputManager::getInstance();
	im.update();
	Uint8 keys[N_KEYS] = {};
	im.setKeyboardBuffer(keys);
	testFlight(keys);
	testBorders(keys);
	testRace();
	testArcade();
	testBeam(keys);
	testJourney();
	testModules();
	testEvolutions(keys);
	testPursuit();
	testFleet();
	testCinema();
	testMeetings(keys);
	testRadio();
	testDaily();
	testHangar();
	testLogbook(keys);
	testSafetyRegressions();
	SDLBase::unloadSDL();
	puts("OK: caderneta, colecoes, contratos, modificadores, fantasmas, convites, encontros, memoria, impacto, salto, camera lenta, destrocos, 24 tecnologias, fusoes, procurado, nave-mae, feixe, missoes, radio, trilha, volume, frota, chefes, hangar, sucata, diario, jornada, setores, rotas, eventos, tecnologias, voo, deriva, impulso, pausa, zoom, efeitos, bordas, portais, reinicio, medalhas, combo, combustivel, ondas, conquistas, recordes e regressoes.");
}
