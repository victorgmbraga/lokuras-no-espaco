// Cenarios reproduziveis da analise em docs/game-design.md.
// Execute com tools/simulate-design.sh para isolar o arquivo de recordes.
#include "StateGameTestProbe.h"
#include <cmath>
#include <cstdio>

enum Pilot { REVERSE, FORWARD, DIAGONAL, THRUST, IDLE, SHORTCUT, SHIELD };
static const int STEP_MS = 16;

static void simulate(Pilot pilot, int difficulty, int seed, Uint8 *keys)
{
	const char *names[] = {"re", "frente", "diagonal", "impulso", "parado", "atalho", "escudo"};
	bool guided = pilot == SHORTCUT || pilot == SHIELD;
	bool crossing = guided || pilot == REVERSE || pilot == FORWARD || pilot == DIAGONAL;
	GameSettings::gameMode() = crossing ? MODE_TRAV : MODE_PTS;
	GameSettings::difficulty() = difficulty;
	GameSettings::seed() = seed;
	StateGame game;
	game.load();
	StateGameTestProbe p(game);

	int turnSteps = 0;
	if(crossing)
	{
		float dx = p.earth()->x + p.earth()->w/2 - (p.ship()->x + p.ship()->w/2);
		float dy = p.earth()->y + p.earth()->h/2 - (p.ship()->y + p.ship()->h/2);
		float angle = pilot == DIAGONAL ? 45.0f : atan2f(dx, dy) * 180 / PI;
		if(pilot == FORWARD)
			angle = 180.0f - angle;
		turnSteps = static_cast<int>(roundf(angle / (ROTATION_SPEED * STEP_MS)));
	}

	int outsideMs = -1;
	int limit = guided ? 20000 : (crossing ? 8000 : SURVIVAL_MS);
	for(int step = 0; step * STEP_MS < limit; ++step)
	{
		bool turning = step < turnSteps;
		keys[SDLK_a] = turning && pilot != FORWARD;
		keys[SDLK_d] = turning && pilot == FORWARD;
		keys[SDLK_w] = pilot == THRUST || (!turning && pilot == FORWARD);
		keys[SDLK_s] = !turning && (pilot == REVERSE || pilot == DIAGONAL);
		if(guided)
		{
			int gateIdx = pilot == SHIELD ? 1 : 0;
			float tx = p.gatePassed() ? p.earth()->x + p.earth()->w/2 : p.gateX(gateIdx);
			float ty = p.gatePassed() ? p.earth()->y + p.earth()->h/2 : p.gateY(gateIdx);
			float dx = tx - p.ship()->x - p.ship()->w/2;
			float dy = ty - p.ship()->y - p.ship()->h/2;
			float error = remainderf(atan2f(-dx, -dy)*180/PI - p.ship()->getRotation(), 360);
			keys[SDLK_a] = error > ROTATION_SPEED * STEP_MS/2;
			keys[SDLK_d] = error < -ROTATION_SPEED * STEP_MS/2;
			keys[SDLK_w] = fabsf(error) < 50;
		}
		if(game.update(STEP_MS) != STATE)
			break;

		const AccObject &ship = *p.ship();
		if(outsideMs < 0 && (ship.y + ship.h < 0 || ship.x + ship.w < 0 ||
		                     ship.y >= p.worldHeight() || ship.x >= p.worldWidth()))
			outsideMs = p.gameTimeMs();
	}

	bool finished = p.returnState() == STATE_WINLOSE;
	const char *result = !finished ? "limite" : (p.returnStack() ? "vitoria" : "derrota");
	printf("%s,%s,%d,%s,%d,%d,%d,%d\n", names[pilot], GameSettings::difficultyName(difficulty),
	       seed, result, p.gameTimeMs(), p.tookDamage(), outsideMs,
	       finished ? PlayStats::lastScore() : p.score());
	game.unload();
}

static void journey(int seed, int route, Uint8 *keys)
{
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = seed;
	GameSettings::difficulty() = DIF_NORMAL;
	StateGame g;
	g.load();
	StateGameTestProbe p(g);
	InputManager &im = InputManager::getInstance();
	for(int step = 0; step < 90000; ++step)
	{
		float tx = p.run().targetX, ty = p.run().targetY;
		if(p.run().ready && p.earth())
		{
			tx = p.earth()->x + p.earth()->w/2;
			ty = p.earth()->y + p.earth()->h/2;
		}
		else if(p.fuel() < 22 && p.nearestFuel())
		{
			auto *f = p.nearestFuel();
			tx = f->x + f->w/2;
			ty = f->y + f->h/2;
		}
		float dx = tx - p.ship()->x - p.ship()->w/2;
		float dy = ty - p.ship()->y - p.ship()->h/2;
		float error = remainderf(atan2f(-dx, -dy)*180/PI - p.ship()->getRotation(), 360);
		keys[SDLK_a] = error > ROTATION_SPEED * STEP_MS/2;
		keys[SDLK_d] = error < -ROTATION_SPEED * STEP_MS/2;
		float distance = hypotf(dx,dy);
		int sector = p.run().sector;
		bool dwell = !p.run().ready && (sector == 2 || sector == 3 || sector == 5);
		keys[SDLK_w] = fabsf(error) < 50 && (!dwell || distance > 75);
		keys[SDLK_e] = !p.run().ready && distance < 240 && (sector == 1 || sector == 5 || sector == 6);
		keys[SDLK_SPACE] = 1;
		im.injectKeyDown(SDLK_LSHIFT, fabsf(error) < 7 && hypotf(dx, dy) > 350 && !p.ship()->dashCooldown());
		int key = SDLK_1 + (p.run().panel == Expedition::ROUTE ? route : 0);
		if(p.run().panel == Expedition::ENCOUNTER && p.choices().selectedIndex() == 1) key = SDLK_2;
		im.injectKeyDown(key, true);
		int result = g.update(STEP_MS);
		im.injectKeyDown(key, false);
		im.injectKeyDown(SDLK_LSHIFT, false);
		if(result != STATE) break;
	}
	int fusions = 0;
	for(int id = 0; id < Expedition::EVOLUTION_COUNT; ++id)
		if(p.run().evolved(static_cast<Expedition::Evolution>(id))) ++fusions;
	printf("%d,%s,%d,%d,%d,%d,%d,%d,%d,%s,%s\n", seed, Expedition::routeName(static_cast<Expedition::Route>(route)),
	       p.gameTimeMs(), p.run().sector, p.returnStack() == 1, p.ufosKilledThisRun(), p.run().acquired, fusions, p.run().wanted.rank,
	       p.run().wanted.defeated ? "abatida" : p.run().wanted.motherHP ? "ativa" : "ausente",
	       PlayStats::lastResult().c_str());
	g.unload();
}

int main(int argc, char **)
{
	SDLBase::loadSDL();
	SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
	InputManager &input = InputManager::getInstance();
	input.update();
	Uint8 keys[N_KEYS] = {};
	input.setKeyboardBuffer(keys);

	if(argc > 1)
	{
		puts("semente,rota,tempo_ms,setor,venceu,ufos,melhorias,fusoes,procurado,nave_mae,resultado");
		for(int route = 0; route < 3; ++route)
			for(int seed = 1; seed <= 5; ++seed)
				journey(seed, route, keys);
		SDLBase::unloadSDL();
		return 0;
	}
	puts("piloto,dificuldade,semente,resultado,tempo_ms,sofreu_dano,fora_ms,pontos");
	for(Pilot pilot : {REVERSE, FORWARD, DIAGONAL, SHORTCUT, SHIELD})
		for(int seed = 1; seed <= 30; ++seed)
			simulate(pilot, DIF_NORMAL, seed, keys);
	for(int diff = DIF_FACIL; diff <= DIF_DIFICIL; ++diff)
	{
		for(int seed = 1; seed <= 3; ++seed)
			simulate(THRUST, diff, seed, keys);
		for(int seed = 1; seed <= 5; ++seed)
			simulate(IDLE, diff, seed, keys);
	}
	SDLBase::unloadSDL();
}
