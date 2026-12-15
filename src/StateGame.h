/*
 * GameManager.h
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#ifndef GAMEMANAGER_H_
#define GAMEMANAGER_H_

#include <iostream>
#include <string>
#include "Animation.h"
#include "AccObject.h"
#include "Sprite.h"
#include "Camera.h"
#include "PlanetRed.h"
#include "Asteroid.h"
#include "Mine.h"
#include "Earth.h"
#include "Moon.h"
#include "TileSet.h"
#include "TileMap.h"
#include "InputManager.h"
#include "FollowerObject.h"
#include "PowerUp.h"
#include "PlayStats.h"
#include "GameSettings.h"
#include "Turret.h"
#include <stdlib.h>
#include <vector>
#include "State.h"
#include "Audio.h"
#include "Text.h"
#include "Timer.h"
#include "HUD.h"
#include "Expedition.h"
#include "FlightEffects.h"
#include "FlightRadio.h"

using namespace std;

class StateGame: public State
{
	private:
		// TileSet e TileMap (mapa aleatorio gerado a cada partida)
		TileSet *tileSet;
		TileMap *tileMap;
		int worldWidth, worldHeight; // limites do mapa atual (px)

		// Planetas perigosos (vermelho e roxo; surgem sozinhos em ritmo crescente)
		Sprite *redPlanetSprite;
		Sprite *purplePlanetSprite;
		std::vector<Planet*> planetArray;
		int redPlanetCooldown;

		// Minas de proximidade (explodem em area e detonam umas as outras)
		Sprite *mineSprite;
		std::vector<Mine*> mineArray;

		// Asteroides pequenos: perigos atravessaveis que ja nascem na partida
		Sprite *asteroidSprite;
		std::vector<Asteroid*> asteroidArray;

		// Terra
		Sprite *earthSprite;
		Earth *earth;

		// A travessia pede uma de duas passagens antes da chegada.
		struct Gate { float x, y; Text *label; };
		Gate gates[2];
		bool gatePassed, earthWarning;
		void buildGates();
		void checkGates();
		void keepShipInBounds();

		// Lua (perigo em orbita)
		Sprite *moonSprite;
		Moon *moon;

		// UFO (perseguidor autonomo, chefe em ondas)
		Sprite *ufoSprite;
		FollowerObject *ufo;
		int wave;                 // onda atual do chefe (1, 2, 3...)
		int ufoRespawnTimer;      // ms ate a proxima onda (0 = sem respawn)
		int ufoShootTimer;        // cadencia de tiros do chefe (fase 2+)
		int ufoSummonTimer;       // invocacao de planetas (fase 3)
		int ufosKilledThisRun;
		enum Boss { SCOUT, LANCER, HIVE, REGENT };
		struct Attack
		{
			Boss kind = SCOUT;
			int cooldown = 4200, warning = 0, dash = 0, volley = 3200;
			float dx = 0, dy = 0;
		} attack;
		struct Drone
		{
			float x, y;
			bool gunner;
			int hp, timer, life;
		};
		std::vector<Drone> drones;
		int patrolTimer, patrolIndex;
		void prepareBoss();
		const char *bossName() const;
		bool specialAttack(int dt, float targetX, float targetY);
		void launchDrone(float x, float y, bool gunner);
		void updateDrones(int dt);
		bool hitDrone(float x, float y);
		void renderFleet(float cameraX, float cameraY);
		// Explosao em cadeia quando o chefe morre (multiplos "booms")
		int chainTimer, chainTick;
		float chainX, chainY;

		// Torres fixas nos paineis solidos do mapa (cada uma com sua sprite,
		// porque o rotoZoom da mira e por sprite).
		std::vector<Turret*> turretArray;

		// Nave
		Sprite *shipSprite;
		AccObject *ship;
		FlightEffects effects;
		Expedition run;
		ChoicePanel choices;
		struct Anchor : GameObject
		{
			Anchor() : GameObject(0,0,0,0) {}
			void render(float, float) override {}
			void update(int) override {}
		} echo, wells[2], pursuer;
		std::unique_ptr<Text> targetLabel, sectorTip, loadout;
		std::array<std::unique_ptr<Text>,2> modules;
		void createSector(int health);
		void clearSector();
		void newBeacon();
		void openChoice();
		void choose(int slot);
		void travel(Expedition::Route route);
		void updateJourney(int dt);
		void updateModules(int dt);
		void dashModules(float x, float y);
		void renderFields(float cameraX, float cameraY);
		void renderModules(float cameraX, float cameraY);
		void updatePanel();
		void updatePause();
		int collisionCost(int damage);
		int bossHP() const;

		// Projeteis: tiros da nave e do chefe/torres (flag "enemy")
		struct Bullet
		{
			float x, y;
			float vx, vy;
			int life;    // ms restantes
			int damage;  // dano ao jogador (so para tiros inimigos)
			int grace;   // ms em que o tile solido da origem nao "engole" o tiro
			bool enemy;
		};
		std::vector<Bullet> bulletArray;
		int shootCooldown;
		struct Impact { int x, y, w, h, life; };
		std::vector<Impact> impacts;

		// Pontuacao e combo
		int score;
		int comboStreak;     // abates emendados sem deixar o timer vencer
		int comboTimer;      // ms restantes da janela de combo
		float comboMult;     // multiplicador atual (exibido no HUD)
		int bestStreak;      // maior sequencia da partida (estatistica final)
		int survivalTimer;   // acumula 10 s de sobrevivencia -> +10 pontos

		// Combustivel
		float fuel;          // 0..100 (%); drena com o tempo de partida
		int fuelDamageTimer; // 1 s sem combustivel = 3 de vida
		bool fuelAnnounced;  // toast de "sem combustivel" so uma vez
		bool fuelLowAnnounced; // aviso de "combustivel baixo" (25%) so uma vez

		// Textos flutuantes (pool de Text pre-alocado)
		struct Floater
		{
			Text *text;
			bool active;
			bool big;
			float x, y;   // posicao no mundo
			int life;     // ms restantes
			int total;    // vida inicial (para a subida ser linear)
		};
		std::vector<Floater> floaters;

		// Flags de partida (conquistas)
		bool tookDamage;
		void explode();
		void damageShip(int amount, const char *cause);
		bool survWarnShown; // aviso de 30 s no modo pontos (uma vez)

		// Tutorial dos primeiros 12 s: so mostra a dica de quem ainda nao
		// fez a acao (acelerar, girar, atirar) e ensina a manobra de re em Pontos.
		bool tutThrustDone, tutTurnDone, tutShotDone;
		bool tutThrustShown, tutTurnShown, tutShotShown;
		void updateTutorial();

		// Contador de disparos inimigos emitidos (torres + chefe) e timer do
		// JSON de diagnostico (publicado em window.__lokuras_debug no web).
		int enemyShotsFired;
		int debugMs;

		// Música e Sons
		Audio *music;
		FlightScore soundtrack;
		FlightRadio radio;
		int dangerLevel() const;
		std::unique_ptr<Audio> dashSound, installSound, jumpSound, reserveSound;
		Audio *sfx;
		Audio *sfxPickup;
		Audio *sfxEngine;

		// HUD
		HUD *hud;

		// Explosão (one-shot)
		Animation *boom;
		float boomX, boomY;
		bool boomActive;

		// Power-ups
		std::vector<PowerUp*> powerUpArray;
		Sprite *powerUpSprites[4];
		int powerUpCooldown;

		// Estado da partida
		Timer *gameTimer;
		int gameTimeMs;
		int destroyedCount;
		int invulnTime;     // ms de i-frames restantes
		int shakeTime;      // ms de tremor de tela restantes
		bool paused;

		// Variáveis de retorno
		int returnState;
		int returnStack;

		void buildRandomMap();
		void placeEarthAndUfo();
		void spawnInitialPlanets();
		void spawnInitialAsteroids();
		void buildTurrets();
		void updateTurrets(int dt);
		bool lineIsClear(float x0, float y0, float x1, float y1);
		void checkCollision(int dt);
		void shoot();
		void addEnemyShot(float fromX, float fromY, float targetX, float targetY,
		                  float speed, int damage, int spreadDeg);
		void updateBullets(int dt);
		bool bulletHit(const Bullet &bullet, GameObject *object);
		void addPlanet();
		void spawnMineAt(int px, int py);
		void detonateMine(std::vector<Mine*>::iterator vitima);
		int nextPlanetInterval();
		void spawnPowerUp();
		void makeRoomForItem();
		PowerUp *nearestFuel() const;
		void supplyReserve();
		void spawnDrop(float x, float y, int chancePercent);
		void addKillScore(int base, float x, float y);
		void killUfo();
		void respawnUfo();
		void updateUfoBehavior(int dt);
		void updateFuel(int dt);
		void updateSurvivalScore(int dt);
		void addFloater(string text, float x, float y, SDL_Color color, bool big, int lifeMs);
		void toast(string text);
		void updateFloaters(int dt);
		void renderFloaters(float cameraX, float cameraY);
		void tryAch(int id);
		void checkAchievements();
		void endGame(bool win);
		void renderNavigation(float cameraX, float cameraY);
	public:
		StateGame() {}
		virtual ~StateGame() {}
		void load(int stack = 0);
		int unload();
		int update(int dt);
		void render();
};

#endif /* GAMEMANAGER_H_ */
