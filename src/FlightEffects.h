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
	std::vector<Particle> particles;
	std::minstd_rand random{711};
	int exhaustMs = 0;
	void emit(float x, float y, float vx, float vy, int life, int size, int color);
	public:
		int paint = 0;
		int scatter() { return int(random()%90)-45; }
		size_t particleCount() const { return particles.size(); }
		void update(int dt, const AccObject &ship);
		void burst(float x, float y, int count, int color);
		void render(float cameraX, float cameraY) const;
};
#endif
