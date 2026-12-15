#ifndef STATE_GAME_TEST_PROBE_H
#define STATE_GAME_TEST_PROBE_H

#include "StateGame.h"

// Acesso controlado ao estado interno de StateGame apenas para os testes e
// simulacoes em tools/, dispensando o flag nao-portavel -fno-access-control.
struct StateGameTestProbe
{
	StateGame &g;
	explicit StateGameTestProbe(StateGame &game) : g(game) {}

	AccObject *ship() { return g.ship.get(); }
	Earth *earth() { return g.earth.get(); }
	Moon *moon() { return g.moon.get(); }
	FollowerObject *ufo() { return g.ufo.get(); }
	TileMap *tileMap() { return g.tileMap.get(); }
	HUD *hud() { return g.hud.get(); }
	Expedition &run() { return g.run; }
	StateGame::TractorBeam &beam() { return g.beam; }
	void updateBeam(int dt) { g.updateBeam(dt); }
	int beamRange() const { return g.beamRange(); }
	void updatePursuit(int dt) { g.updatePursuit(dt); }
	void dashModules(float x, float y) { g.dashModules(x,y); }
	void openChoice() { g.openChoice(); }
	int shotCooldown() const { return g.shootCooldown; }
	void updateJourney(int dt) { g.updateJourney(dt); }
	ChoicePanel &choices() { return g.choices; }
	const StateGame::Cinema &cinema() { return g.cinema; }
	void checkNearMiss(float x, float y, int dt) { g.checkNearMiss(x,y,dt); }
	void updateCamera(int dt) { g.updateCamera(dt); }
	const Ghost *ghost() const { return g.ghost; }
	FlightRecord &record() { return g.record; }
	FlightEffects &effects() { return g.effects; }
	FlightRadio &radio() { return g.radio; }
	FlightScore &soundtrack() { return g.soundtrack; }
	FleetDirector &fleet() { return g.fleet; }
	ProjectileSystem &projectiles() { return g.projectiles; }

	int worldWidth() const { return g.worldWidth; }
	int worldHeight() const { return g.worldHeight; }
	float gateX(int i) const { return g.gates[i].x; }
	float gateY(int i) const { return g.gates[i].y; }
	bool gatePassed() const { return g.gatePassed; }
	bool paused() const { return g.paused; }
	bool tookDamage() const { return g.tookDamage; }
	int &gameTimeMs() { return g.gameTimeMs; }
	int &score() { return g.score; }
	int &wave() { return g.wave; }
	float &fuel() { return g.fuel; }
	int &fuelDamageTimer() { return g.fuelDamageTimer; }
	bool fuelAnnounced() const { return g.fuelAnnounced; }
	float comboMult() const { return g.comboMult; }
	int ufoRespawnTimer() const { return g.ufoRespawnTimer; }
	int &ufoShootTimer() { return g.ufoShootTimer; }
	int ufosKilledThisRun() const { return g.ufosKilledThisRun; }
	int chainTimer() const { return g.chainTimer; }
	int returnState() const { return g.returnState; }
	int returnStack() const { return g.returnStack; }

	const GameObject *echoAnchor() const { return &g.echo; }
	float echoX() const { return g.echo.x; }
	float echoY() const { return g.echo.y; }
	float wellX(int i) const { return g.wells[i].x; }
	float wellY(int i) const { return g.wells[i].y; }
	float pursuerX() const { return g.pursuer.x; }

	std::vector<std::unique_ptr<PowerUp>> &powerUps() { return g.powerUpArray; }
	Sprite *powerUpSprite(int kind) { return g.powerUpSprites[kind].get(); }
	std::vector<std::unique_ptr<Asteroid>> &asteroids() { return g.asteroidArray; }
	std::vector<std::unique_ptr<Mine>> &mines() { return g.mineArray; }
	std::vector<std::unique_ptr<PlanetRed>> &planets() { return g.planetArray; }

	const Text *moduleLine(int i) const { return g.modules[i].get(); }
	const Audio *music() const { return g.music.get(); }
	const Audio *dashSound() const { return g.dashSound.get(); }
	const Audio *installSound() const { return g.installSound.get(); }
	const Audio *jumpSound() const { return g.jumpSound.get(); }
	const Audio *reserveSound() const { return g.reserveSound.get(); }
	const Audio *sfxEngine() const { return g.sfxEngine.get(); }

	void keepShipInBounds() { g.keepShipInBounds(); }
	void checkGates() { g.checkGates(); }
	void checkCollision(int dt) { g.checkCollision(dt); }
	void addKillScore(int base, float x, float y) { g.addKillScore(base, x, y); }
	void checkAchievements() { g.checkAchievements(); }
	void updateFuel(int dt) { g.updateFuel(dt); }
	PowerUp *nearestFuel() const { return g.nearestFuel(); }
	void killUfo() { g.killUfo(); }
	void endGame(bool win) { g.endGame(win); }
	void travel(Expedition::Route route) { g.travel(route); }
	void updateModules(int dt) { g.updateModules(dt); }
	void updateUfoBehavior(int dt) { g.updateUfoBehavior(dt); }
	void updateBullets(int dt) { g.updateBullets(dt); }
	void updatePanel() { g.updatePanel(); }
	int collisionCost(int dmg) { return g.collisionCost(dmg); }
	int dangerLevel() const { return g.dangerLevel(); }

	bool specialAttack(int dt, float tx, float ty)
	{
		return g.ufo && g.fleet.specialAttack(dt, tx, ty, *g.ufo, g.run,
		                                      g.worldWidth, g.worldHeight,
		                                      g.projectiles, g.effects);
	}

	void launchDrone(float x, float y, bool gunner)
	{
		g.fleet.launchDrone(x, y, gunner, g.run.route, g.worldWidth, g.worldHeight, g.effects);
	}

	bool hitDrone(float x, float y)
	{
		return g.fleet.hitDrone(x, y, g.effects,
			[this](bool gunner, float dx, float dy) {
				g.addKillScore(gunner ? 40 : 20, dx, dy);
				g.spawnDrop(dx, dy, 35);
				++g.destroyedCount;
			});
	}

	void updateDrones(int dt)
	{
		if(!g.ship) return;
		float sx = g.ship->x + g.ship->w/2, sy = g.ship->y + g.ship->h/2;
		bool decoy = g.run.echoMs > 0 && g.run.level[Expedition::CLONE];
		g.fleet.updateDrones(dt, sx, sy, decoy, g.echo.x, g.echo.y, g.run,
		                     g.worldWidth, g.worldHeight, g.tileMap.get(),
		                     g.projectiles, g.effects,
		                     [this, sx, sy](float dx, float dy) {
			                     g.sfx->play(0);
			                     if(hypotf(sx - dx, sy - dy) <= 138 && g.invulnTime <= 0 && g.ship->getShieldTime() <= 0)
			                     {
				                     int damage = GameSettings::enemyShotDamage();
				                     g.damageShip(damage, "Drone de ruptura");
				                     g.invulnTime = 800;
				                     g.shakeTime = 160;
			                     }
		                     });
	}
};

#endif /* STATE_GAME_TEST_PROBE_H */
