#ifndef PROJECTILE_SYSTEM_H
#define PROJECTILE_SYSTEM_H

#include "AccObject.h"
#include "FlightEffects.h"
#include "TileMap.h"
#include <vector>

class ProjectileSystem
{
	public:
		struct Bullet
		{
			float x, y;
			float vx, vy;
			int life;    // ms restantes
			int damage;  // dano ao jogador (so para tiros inimigos)
			int grace;   // ms em que o tile solido da origem nao "engole" o tiro
			bool enemy;
		};

		struct Impact
		{
			int x, y, w, h, life;
		};

	private:
		std::vector<Bullet> bullets;
		std::vector<Impact> impacts;
		int enemyShots = 0;

	public:
		void clearSector();
		void resetStats();

		void addPlayerShot(const AccObject &ship);
		void addEnemyShot(float fromX, float fromY, float targetX, float targetY,
		                  float speed, int damage, int spreadDeg);

		static bool hitTest(const Bullet &bullet, const GameObject &object);
		static bool lineIsClear(const TileMap *tileMap, float x0, float y0, float x1, float y1);

		void updateImpacts(int dt);
		bool advanceAndCheckWall(Bullet &b, int dt, const TileMap *tileMap, FlightEffects &effects);
		void pullEnemyShots(float targetX, float targetY, float range, float step);
		bool hasEnemyThreatNear(float x, float y, float radius) const;

		void renderImpacts(float cameraX, float cameraY) const;
		void renderBullets(float cameraX, float cameraY) const;

		std::vector<Bullet>& allBullets() { return bullets; }
		const std::vector<Bullet>& allBullets() const { return bullets; }
		int enemyShotsFired() const { return enemyShots; }
		bool empty() const { return bullets.empty(); }
};

#endif /* PROJECTILE_SYSTEM_H */
