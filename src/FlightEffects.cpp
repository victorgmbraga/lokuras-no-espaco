#include "FlightEffects.h"
#include "GameSettings.h"
#include <algorithm>
#include <cmath>

void FlightEffects::emit(float x, float y, float vx, float vy, int life, int size, int color)
{
	if(particles.size() < 320)
		particles.push_back({x, y, vx, vy, life, life, size, color});
}

void FlightEffects::burst(float x, float y, int count, int color)
{
	bool debris = count >= 24 && color == 0xFF924E;
	if(GameSettings::reduceFlash()) count /= 3;
	for(int i = 0; i < count; ++i)
	{
		float a = random()%6283 * .001f;
		float speed = (70 + random()%250)*.001f;
		bool chunk = debris && i%4 == 0;
		emit(x, y, cosf(a)*speed, sinf(a)*speed,
		     (chunk ? 470 : 170) + random()%310, chunk ? 10 : 3+random()%5,
		     chunk ? 0x7485AC : (i%3 ? color : 0xF9EDBF));
	}
}

void FlightEffects::update(int dt, const AccObject &ship)
{
	for(auto &p : particles)
	{
		p.x += p.vx*dt;
		p.y += p.vy*dt;
		p.life -= dt;
	}
	particles.erase(std::remove_if(particles.begin(), particles.end(),
		[](const Particle &p){ return p.life <= 0; }), particles.end());

	float power = ship.dashing() ? 1.8f : (ship.slingshot() ? 1.25f : fabsf(ship.thrust()));
	if(!power)
	{
		exhaustMs = 0;
		return;
	}
	float angle = ship.getRotation()*PI/180;
	float dx = sinf(angle), dy = cosf(angle);
	float direction = ship.thrust() < 0 && !ship.dashing() ? -1 : 1;
	int color = (ship.dashing() || ship.slingshot()) ? 0xC3A1FF : (ship.boosted() ? 0xFFAD48 : 0x38D9FF);
	if(paint == 1) color = ship.dashing() ? 0xFFF064 : 0xFF7952;
	if(paint == 2) color = ship.dashing() ? 0xFF85E8 : 0x6DFFBC;
	int interval = GameSettings::reduceFlash() ? 26 : 10;
	exhaustMs += dt;
	// Distribui a emissao entre os bocais ao longo do frame, inclusive em
	// maquinas lentas. Em re os jatos saem dos estabilizadores laterais.
	while(exhaustMs >= interval)
	{
		exhaustMs -= interval;
		for(int side : {-1,1})
		{
			float span = (direction > 0 ? 8 : 25) * side;
			float tail = direction > 0 ? 38 : -5;
			float x = ship.x + ship.w/2 + dx*tail + dy*span - ship.getVelX()*exhaustMs;
			float y = ship.y + ship.h/2 + dy*tail - dx*span - ship.getVelY()*exhaustMs;
			float speed = direction * power * (.10f + (random()%13)*.01f);
			float jitter = (int(random()%41)-20)*.001f;
			emit(x, y, dx*speed+dy*jitter, dy*speed-dx*jitter,
			     65+int(92*power), 5 + random()%5, color);
		}
	}
}

void FlightEffects::render(float cameraX, float cameraY) const
{
	for(const auto &p : particles)
	{
		float fraction = (float)p.life/p.duration;
		int size = 1 + (int)(p.size*fraction);
		int x = (int)(p.x-cameraX), y = (int)(p.y-cameraY);
		int color = p.color;
		if(fraction < .33f) color = (color & 0xFEFEFE) >> 1;
		SDLBase::drawRect(x-size/2, y-size/2, size, size, color);
		if(fraction > .73f && p.color != 0x7485AC && !GameSettings::reduceFlash())
			SDLBase::drawRect(x-1, y-1, 3, 3, 0xE1FFFF);
	}
}
