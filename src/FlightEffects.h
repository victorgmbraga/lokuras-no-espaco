#ifndef FLIGHT_EFFECTS_H
#define FLIGHT_EFFECTS_H

#include "AccObject.h"
#include <random>
#include <vector>

class FlightEffects
{
	struct Particle
	{
		float x, y, vx, vy;
		int life, duration, size, color;
	};
	struct Shard { float x, y, vx, vy, angle, spin; int life; };
	struct Trail { float x, y, dx, dy; int life; };
	std::vector<Shard> shards;
	std::vector<Trail> trails;
	std::vector<Particle> particles;
	std::minstd_rand random{711};
	int exhaustMs = 0;
	void emit(float x, float y, float vx, float vy, int life, int size, int color);
	public:
		int paint = 0;
		size_t shardCount() const { return shards.size(); }
		size_t trailCount() const { return trails.size(); }
		void debris(float x, float y, int count);
		static void scars(int x, int y, int hp, int maxHp, float rotation = 0, float scale = 1);
		int scatter() { return int(random()%90)-45; }
		size_t particleCount() const { return particles.size(); }
		void update(int dt, const AccObject &ship);
		void burst(float x, float y, int count, int color);
		void render(float cameraX, float cameraY) const;
};
#endif
