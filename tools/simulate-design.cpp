// Cenarios reproduziveis da analise em docs/game-design.md.
// Execute com tools/simulate-design.sh para isolar o arquivo de recordes.
#include "StateGame.h"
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

	// Um giro inicial seguido de voo reto. Na diagonal, o angulo e fixo
	// mesmo quando a Terra esta fora dessa rota.
	int turnSteps = 0;
	if(crossing)
	{
		float dx = game.earth->x + game.earth->w/2 - (game.ship->x + game.ship->w/2);
		float dy = game.earth->y + game.earth->h/2 - (game.ship->y + game.ship->h/2);
		float angle = pilot == DIAGONAL ? 45.0f : atan2f(dx, dy) * 180 / PI;
		if(pilot == FORWARD)
			angle = 180.0f - angle;
		turnSteps = (int)roundf(angle / (ROTATION_SPEED * STEP_MS));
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
			// Piloto com informacao perfeita. Segue o portal escolhido e,
			// assim que o cruza, corrige o curso para a Terra.
			const auto &gate = game.gates[pilot == SHIELD ? 1 : 0];
			float tx = game.gatePassed ? game.earth->x + game.earth->w/2 : gate.x;
			float ty = game.gatePassed ? game.earth->y + game.earth->h/2 : gate.y;
			float dx = tx - game.ship->x - game.ship->w/2;
			float dy = ty - game.ship->y - game.ship->h/2;
			float error = remainderf(atan2f(-dx, -dy)*180/PI - game.ship->getRotation(), 360);
			keys[SDLK_a] = error > ROTATION_SPEED * STEP_MS/2;
			keys[SDLK_d] = error < -ROTATION_SPEED * STEP_MS/2;
			keys[SDLK_w] = fabsf(error) < 50;
		}
		if(game.update(STEP_MS) != STATE)
			break;

		const AccObject &ship = *game.ship;
		if(outsideMs < 0 && (ship.y + ship.h < 0 || ship.x + ship.w < 0 ||
		                     ship.y >= game.worldHeight || ship.x >= game.worldWidth))
			outsideMs = game.gameTimeMs;
	}

	bool finished = game.returnState == STATE_WINLOSE;
	const char *result = !finished ? "limite" : (game.returnStack ? "vitoria" : "derrota");
	printf("%s,%s,%d,%s,%d,%d,%d,%d\n", names[pilot], GameSettings::difficultyName(difficulty),
	       seed, result, game.gameTimeMs, game.tookDamage, outsideMs,
	       finished ? PlayStats::lastScore() : game.score);
	game.unload();
}

// Piloto simples da Jornada. Segue a baliza mais proxima, desvia para o
// combustivel na reserva e usa o impulso em reta. Nao enxerga perigos.
static void journey(int seed, int route, Uint8 *keys)
{
	GameSettings::gameMode() = MODE_JOURNEY;
	GameSettings::seed() = seed;
	GameSettings::difficulty() = DIF_NORMAL;
	StateGame g;
	g.load();
	InputManager &im = InputManager::getInstance();
	for(int step = 0; step < 90000; ++step)
	{
		float tx = g.run.targetX, ty = g.run.targetY;
		if(g.run.ready && g.earth)
		{
			tx = g.earth->x + g.earth->w/2;
			ty = g.earth->y + g.earth->h/2;
		}
		else if(g.fuel < 22 && g.nearestFuel())
		{
			auto *f = g.nearestFuel();
			tx = f->x+f->w/2;
			ty = f->y+f->h/2;
		}
		float dx = tx-g.ship->x-g.ship->w/2;
		float dy = ty-g.ship->y-g.ship->h/2;
		float error = remainderf(atan2f(-dx,-dy)*180/PI-g.ship->getRotation(),360);
		keys[SDLK_a] = error > ROTATION_SPEED * STEP_MS/2;
		keys[SDLK_d] = error < -ROTATION_SPEED * STEP_MS/2;
		keys[SDLK_w] = fabsf(error) < 50;
		keys[SDLK_SPACE] = 1;
		im.keyDown[SDLK_LSHIFT] = fabsf(error) < 7 && hypotf(dx,dy) > 350 && !g.ship->dashCooldown();
		int key = SDLK_1 + (g.run.panel == Expedition::ROUTE ? route : 0);
		if(g.run.panel == Expedition::ENCOUNTER && g.choices.selected == 1) key = SDLK_2;
		im.keyDown[key] = 1;
		int result = g.update(STEP_MS);
		im.keyDown[key] = im.keyDown[SDLK_LSHIFT] = 0;
		if(result != STATE) break;
	}
	printf("%d,%s,%d,%d,%d,%d,%d,%s\n", seed, Expedition::routeName(static_cast<Expedition::Route>(route)),
	       g.gameTimeMs, g.run.sector, g.returnStack == 1, g.ufosKilledThisRun, g.run.acquired,
	       PlayStats::lastResult().c_str());
	g.unload();
}

int main(int argc, char **)
{
	SDLBase::loadSDL();
	// Um controle fisico conectado nao deve mudar a rota simulada.
	SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
	InputManager &input = InputManager::getInstance();
	input.update();
	Uint8 keys[N_KEYS] = {};
	input.keyboard = keys;

	if(argc > 1)
	{
		puts("semente,rota,tempo_ms,setor,venceu,ufos,melhorias,resultado");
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
