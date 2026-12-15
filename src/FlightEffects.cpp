#include "FlightEffects.h"
#include "GameSettings.h"
#include <algorithm>
#include <cmath>

void FlightEffects::debris(float x, float y, int count)
{
	if(GameSettings::reduceFlash()) return;
	for(int i = 0; i < count && shards.size() < 72; ++i)
	{
		float a = random()%6283*.001f, speed = .10f+random()%170*.001f;
		float spin = (int(random()%17)-8)*.0007f;
		shards.push_back({x,y,cosf(a)*speed,sinf(a)*speed,a,spin,4200+int(random()%2600)});
	}
}

void FlightEffects::scars(int x, int y, int hp, int maxHp, float rotation, float scale)
{
	if(hp*3 > maxHp*2) return;
	float a = rotation*PI/180, c = cosf(a)*scale, s = sinf(a)*scale;
	const int cracks[][2] = {{-20,10},{-12,13},{-14,6},{-7,9},{-6,2}};
	for(int side : {-1,1})
	{
		if(side == 1 && hp*3 > maxHp) break;
		for(int i = 0; i < 4; ++i)
		{
			float u = cracks[i][0]*side, v = cracks[i][1];
			float du = cracks[i+1][0]*side, dv = cracks[i+1][1];
			int px = int(x+c*u+s*v), py = int(y-s*u+c*v);
			int qx = int(x+c*du+s*dv), qy = int(y-s*du+c*dv);
			SDLBase::drawLine(px,py+1,qx,qy+1,0x1F0E25,1);
			SDLBase::drawLine(px,py,qx,qy,0xFF743F,1);
			if(i == 1) SDLBase::drawRect(px-2,py-2,4,4,0xFFDF7A);
		}
	}
}

void FlightEffects::emit(float x, float y, float vx, float vy, int life, int size, int color)
{
	if(particles.size() < 320)
		particles.push_back({x, y, vx, vy, life, life, size, color});
}

void FlightEffects::burst(float x, float y, int count, int color)
{
	bool explosion = count >= 24 && color == 0xFF924E;
	if(explosion) debris(x,y,count/6);
	if(GameSettings::reduceFlash()) count /= 3;
	for(int i = 0; i < count; ++i)
	{
		float a = random()%6283 * .001f;
		float speed = (70 + random()%250)*.001f;
		bool chunk = explosion && i%4 == 0;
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

	if(GameSettings::reduceFlash())
	{
		shards.clear();
		trails.clear();
	}
	for(auto &s : shards)
	{
		s.life -= dt;
		s.x += s.vx*dt;
		s.y += s.vy*dt;
		s.angle += s.spin*dt;
		float drag = expf(-dt*.0018f);
		s.vx *= drag;
		s.vy *= drag;
	}
	shards.erase(std::remove_if(shards.begin(),shards.end(),[](const Shard &s){ return s.life <= 0; }),shards.end());
	for(auto &t : trails) t.life -= dt;
	trails.erase(std::remove_if(trails.begin(),trails.end(),[](const Trail &t){ return t.life <= 0; }),trails.end());
	float vx = ship.getVelX(), vy = ship.getVelY(), speed = hypotf(vx,vy);
	if(!GameSettings::reduceFlash() && (ship.dashing() || ship.slingshot() || speed > .415f) && speed > .01f && trails.size() < 96)
	{
		for(int side : {-1,1})
			trails.push_back({ship.x+ship.w/2+side*vy/speed*21,ship.y+ship.h/2-side*vx/speed*21,
			                  vx*dt,vy*dt,285});
	}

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
	if(!GameSettings::reduceFlash())
	{
		for(const auto &t : trails)
		{
			int x = int(t.x-cameraX), y = int(t.y-cameraY);
			int color = t.life < 95 ? 0x325180 : t.life < 190 ? 0x5195D9 : 0xB4EDFF;
			SDLBase::drawLine(x,y,int(x-t.dx),int(y-t.dy),color,1);
		}
		for(const auto &s : shards)
		{
			int x = int(s.x-cameraX), y = int(s.y-cameraY);
			int dx = int(5*cosf(s.angle)), dy = int(5*sinf(s.angle));
			int color = s.life > 1100 ? 0x9092A9 : 0x434A64;
			SDLBase::drawLine(x-dx,y-dy,x+dx,y+dy,color,1);
			SDLBase::drawLine(x-dx,y-dy,x-dy,y+dx,0x525370,1);
			if(s.life > 4200) SDLBase::drawRect(x-1,y-1,3,3,0xFF9D65);
		}
	}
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
