/*
 * StateGame.h
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#ifndef GAMEMANAGER_H_
#define GAMEMANAGER_H_

#include "AccObject.h"
#include "Animation.h"
#include "Asteroid.h"
#include "Audio.h"
#include "Camera.h"
#include "Earth.h"
#include "Expedition.h"
#include "FleetDirector.h"
#include "FlightEffects.h"
#include "FlightRadio.h"
#include "FloatingTextPool.h"
#include "FollowerObject.h"
#include "GameSettings.h"
#include "HUD.h"
#include "InputManager.h"
#include "Mine.h"
#include "Moon.h"
#include "PlanetRed.h"
#include "PlayStats.h"
#include "PowerUp.h"
#include "ProjectileSystem.h"
#include "Sprite.h"
#include "State.h"
#include "Text.h"
#include "TileMap.h"
#include "TileSet.h"
#include "Turret.h"
#include <array>
#include <memory>
#include <string>
#include <vector>

struct StateGameTestProbe;

class StateGame: public State
{
	private:
		friend struct StateGameTestProbe;

		// Mapa e limites do mundo
		std::unique_ptr<TileSet> tileSet;
		std::unique_ptr<TileMap> tileMap;
		int worldWidth = 0, worldHeight = 0;

		// Entidades de perigo e sprites compartilhadas
		std::unique_ptr<Sprite> redPlanetSprite;
		std::unique_ptr<Sprite> purplePlanetSprite;
		std::vector<std::unique_ptr<PlanetRed>> planetArray;
		int redPlanetCooldown = 0;

		std::unique_ptr<Sprite> mineSprite;
		std::vector<std::unique_ptr<Mine>> mineArray;

		std::unique_ptr<Sprite> asteroidSprite;
		std::vector<std::unique_ptr<Asteroid>> asteroidArray;

		std::unique_ptr<Sprite> earthSprite;
		std::unique_ptr<Earth> earth;

		struct Gate
		{
			float x = 0.0f, y = 0.0f;
			std::unique_ptr<Text> label;
		};
		Gate gates[2];
		bool gatePassed = false, earthWarning = false;
		void buildGates();
		void checkGates();
		void keepShipInBounds();

		std::unique_ptr<Sprite> moonSprite;
		std::unique_ptr<Moon> moon;

		// Chefe e frota inimiga
		std::unique_ptr<Sprite> ufoSprite;
		std::unique_ptr<FollowerObject> ufo;
		FleetDirector fleet;
		int wave = 1;
		int ufoRespawnTimer = 0;
		int ufoShootTimer = 0;
		int ufoSummonTimer = 0;
		int ufosKilledThisRun = 0;
		int chainTimer = 0, chainTick = 0;
		float chainX = 0.0f, chainY = 0.0f;

		std::vector<std::unique_ptr<Turret>> turretArray;

		// Nave, efeitos e jornada
		std::unique_ptr<Sprite> shipSprite;
		std::unique_ptr<AccObject> ship;
		FlightEffects effects;
		struct Cinema
		{
			int impactMs = 0, introMs = 0, jumpMs = 0, slowMs = 0, cooldown = 0, remainder = 0;
			float x = 0, y = 0;
			std::unique_ptr<Text> title;
		} cinema;
		void bossImpact(float x, float y);
		void checkNearMiss(float oldX, float oldY, int dt);
		bool advanceCinema(int &dt);
		void updateCamera(int dt);
		void renderJump();
		void renderCues(float cameraX, float cameraY);
		Expedition run;
		FlightRecord record;
		Ghost recording;
		const Ghost *ghost = nullptr;
		void finishLog(bool won, int points);
		void observeFleet();
		ChoicePanel choices;
		struct Anchor : GameObject
		{
			Anchor() : GameObject(0, 0, 0, 0) {}
			void render(float, float) override {}
			void update(int) override {}
		} echo, wells[2], pursuer;
		std::unique_ptr<Text> targetLabel, sectorTip, loadout;
		std::array<std::unique_ptr<Text>, 8> modules;
		std::array<std::unique_ptr<Text>, Expedition::EVOLUTION_COUNT> evolutions;
		std::unique_ptr<Text> wantedLabel, wantedTitle, pursuitTip;
		int pauseBottom = 532;
		int droneTimer = 0, cloneTimer = 0;
		int beamRange() const { return TractorBeam::RANGE + 40*run.level[Expedition::ABDUCTION]; }
		void updateCompanions(int dt);
		void renderCompanions(float cx, float cy);
		void updatePursuit(int dt);
		void renderPursuit(float cx, float cy);
		void renderWanted();
		void provoke(int amount);
		bool hitMother(const ProjectileSystem::Bullet &b);

		void createSector(int health);
		void clearSector();
		void newBeacon();
		void nextObjective();
		void updateMission(int dt, float x, float y);
		void renderMission(float cameraX, float cameraY);
		std::string missionStatus() const;
		void missionPulse(int damage);

		struct TractorBeam
		{
			static constexpr int RANGE = 245, HEAT_LIMIT = 10000;
			struct Scrap { float x, y; int life; };
			std::vector<Scrap> scrap;
			int heat = 0, rocks = 0, cooldown = 0, ally = 0, shot = 0;
			bool active = false, overheated = false;
			float linkX = 0, linkY = 0;
			int linkMs = 0;
			void link(float x, float y) { linkX = x; linkY = y; linkMs = 240; }
		} beam;
		void updateBeam(int dt);
		void renderBeam(float cameraX, float cameraY);
		void updateBeamPanel();
		std::unique_ptr<Text> beamLabel, bonusLabel;
		void openChoice();
		void choose(int slot);
		bool resolveMeeting(int slot);
		void renderGift(float cx, float cy);
		void travel(Expedition::Route route);
		void updateJourney(int dt);
		void updateModules(int dt);
		void dashModules(float x, float y);
		void renderFields(float cameraX, float cameraY);
		void renderModules(float cameraX, float cameraY);
		void updatePanel();
		void updatePause();
		int collisionCost(int damage);

		// Projeteis, impactos e textos flutuantes
		ProjectileSystem projectiles;
		int shootCooldown = 0;
		FloatingTextPool floaters;

		// Pontuacao e combo
		int score = 0;
		int comboStreak = 0;
		int comboTimer = 0;
		float comboMult = 1.0f;
		int bestStreak = 0;
		int survivalTimer = 0;

		// Combustivel
		float fuel = 100.0f;
		int fuelDamageTimer = 0;
		bool fuelAnnounced = false;
		bool fuelLowAnnounced = false;

		// Conquistas e tutorial
		bool tookDamage = false;
		bool survWarnShown = false;
		bool tutThrustDone = false, tutTurnDone = false, tutShotDone = false;
		bool tutThrustShown = false, tutTurnShown = false, tutShotShown = false;
		void explode();
		void damageShip(int amount, const char *cause);
		void updateTutorial();

		int debugMs = 0;

		// Audio e radio
		std::unique_ptr<Audio> music;
		FlightScore soundtrack;
		FlightRadio radio;
		int dangerLevel() const;
		std::unique_ptr<Audio> dashSound, installSound, jumpSound, reserveSound;
		std::unique_ptr<Audio> sfx;
		std::unique_ptr<Audio> sfxPickup;
		std::unique_ptr<Audio> sfxEngine;

		// HUD e explosao
		std::unique_ptr<HUD> hud;
		std::unique_ptr<Animation> boom;
		float boomX = 0.0f, boomY = 0.0f;
		bool boomActive = false;

		// Power-ups
		std::vector<std::unique_ptr<PowerUp>> powerUpArray;
		std::array<std::unique_ptr<Sprite>, 4> powerUpSprites;
		int powerUpCooldown = 0;

		// Estado da partida
		int gameTimeMs = 0;
		int destroyedCount = 0;
		int invulnTime = 0;
		int shakeTime = 0;
		bool paused = false;

		int returnState = 0;
		int returnStack = 0;

		void updateTurrets(int dt);
		void checkCollision(int dt);
		void updateBullets(int dt);
		void addPlanet();
		void spawnMineAt(int px, int py);
		void detonateMine(size_t index);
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
		void tryAch(int id);
		void checkAchievements();
		void endGame(bool win);
		void renderNavigation(float cameraX, float cameraY);

		StateGame(const StateGame&) = delete;
		StateGame& operator=(const StateGame&) = delete;
	public:
		StateGame() {}
		virtual ~StateGame();
		void load(int stack = 0) override;
		int unload() override;
		int update(int dt) override;
		void render() override;
};

#endif /* GAMEMANAGER_H_ */
