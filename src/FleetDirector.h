#ifndef FLEET_DIRECTOR_H
#define FLEET_DIRECTOR_H

#include "Expedition.h"
#include "FlightEffects.h"
#include "FollowerObject.h"
#include "ProjectileSystem.h"
#include "TileMap.h"
#include <functional>
#include <vector>

class FleetDirector
{
	public:
		enum Boss { SCOUT, LANCER, HIVE, REGENT };
		struct Attack
		{
			Boss kind = SCOUT;
			int cooldown = 4200, warning = 0, dash = 0, volley = 3200;
			float dx = 0, dy = 0;
		};
		enum Role { PATROL, INTERCEPTOR, HUNTER, ELITE };
		struct Drone
		{
			float x, y;
			bool gunner;
			int hp, timer, life;
			Role role;
		};

	private:
		Attack attack;
		std::vector<Drone> drones;
		int patrolTimer = 7500;
		int patrolIndex = 0;

	public:
		void resetSector();
		void prepareBoss(Expedition &run);
		const char *bossName(int sector) const;
		int bossHP(int sector, int wave) const;

		// Retorna true quando a manobra assume o movimento e suspende o tiro comum.
		bool specialAttack(int dt, float tx, float ty, FollowerObject &ufo,
		                   const Expedition &run, int worldWidth, int worldHeight,
		                   ProjectileSystem &projectiles, FlightEffects &effects);

		void launchDrone(float x, float y, bool gunner, Expedition::Route route,
		                 int worldWidth, int worldHeight, FlightEffects &effects);

		void deployResponse(int rank, float sx, float sy, int width, int height, FlightEffects &effects);
		void updateDrones(int dt, float sx, float sy, bool decoy, float echoX, float echoY,
		                  const Expedition &run, int worldWidth, int worldHeight,
		                  const TileMap *tileMap, ProjectileSystem &projectiles,
		                  FlightEffects &effects,
		                  const std::function<void(float, float)> &onBlast);

		bool hitDrone(float x, float y, FlightEffects &effects,
		              const std::function<void(bool gunner, float dx, float dy)> &onKill, int damage = 1);

		void pullDrones(float targetX, float targetY, float range, float step);
		bool hasArmedDroneNear(float sx, float sy, float radius) const;
		bool isSpecialThreatActive() const { return attack.warning > 0 || attack.dash > 0; }
		void render(float cx, float cy, const FollowerObject *ufo, int elapsed) const;

		Attack& currentAttack() { return attack; }
		const Attack& currentAttack() const { return attack; }
		std::vector<Drone>& allDrones() { return drones; }
		const std::vector<Drone>& allDrones() const { return drones; }
		void setPatrolTimer(int ms) { patrolTimer = ms; }
};

#endif /* FLEET_DIRECTOR_H */
