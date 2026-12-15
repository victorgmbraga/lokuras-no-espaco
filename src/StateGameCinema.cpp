#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

void StateGame::bossImpact(float x, float y)
{
	effects.burst(x,y,60,0xFF924E);
	if(GameSettings::reduceFlash()) return;
	cinema.x = x;
	cinema.y = y;
	cinema.impactMs = 110;
	InputManager::getInstance().rumble(90,170);
}

// Os tempos de apresentação usam o relógio real. Toda a simulação, inclusive
// a autonomia e os prazos das missões, recebe o mesmo passo de tempo.
bool StateGame::advanceCinema(int &dt)
{
	if(GameSettings::reduceFlash()) return false;
	if(cinema.impactMs)
	{
		cinema.impactMs = (std::max)(0,cinema.impactMs-dt);
		return true;
	}
	if(cinema.jumpMs)
	{
		auto &im = InputManager::getInstance();
		cinema.jumpMs = (std::max)(0,cinema.jumpMs-dt);
		if(im.isKeyDown(SDLK_SPACE) || im.isKeyDown(SDLK_RETURN) || im.isJoyDown(0) || im.isMouseDown(1))
			cinema.jumpMs = 0;
		return true;
	}
	if(run.panel != Expedition::FLIGHT) return false;
	cinema.cooldown = (std::max)(0,cinema.cooldown-dt);
	cinema.introMs = (std::max)(0,cinema.introMs-dt);
	if(cinema.slowMs)
	{
		int slowed = (std::min)(dt,cinema.slowMs);
		cinema.slowMs -= slowed;
		int scaled = 2*slowed+cinema.remainder;
		dt += scaled/5-slowed;
		cinema.remainder = scaled%5;
	}
	return false;
}

void StateGame::checkNearMiss(float oldX, float oldY, int dt)
{
	if(!run.sector || GameSettings::reduceFlash() || cinema.cooldown || cinema.introMs ||
	   invulnTime > 0 || ship->getShieldTime() > 0 || dt <= 0) return;

	float x = ship->x+ship->w/2, y = ship->y+ship->h/2;
	if(hypotf(x-oldX,y-oldY) < dt*.28f) return;
	// O último canto da nave acabou de sair pela lateral da caixa do
	// obstáculo e havia uma fresta no outro eixo nos dois quadros.
	auto passed = [&](const GameObject &body) {
		float bx = body.x+body.w/2, by = body.y+body.h/2;
		float w = (ship->w+body.w)/2, h = (ship->h+body.h)/2;
		float gx = fabsf(x-bx)-w, gy = fabsf(y-by)-h;
		float prevX = fabsf(oldX-bx)-w, prevY = fabsf(oldY-by)-h;
		return (gx > 0 && prevX <= 0 && gy > 0 && gy <= 14 && prevY > 0) ||
		       (gy > 0 && prevY <= 0 && gx > 0 && gx <= 14 && prevX > 0);
	};
	bool escaped = false;
	for(const auto &a : asteroidArray) if(passed(*a)) { escaped = true; break; }
	for(const auto &p : planetArray) if(passed(*p)) { escaped = true; break; }
	if(!escaped) return;
	cinema.slowMs = 320;
	cinema.cooldown = 5500;
	floaters.add("POR UM TRIZ!",x,y-70,{121,255,232,255},false,670);
}

void StateGame::updateCamera(int dt)
{
	auto &w = run.wanted;
	float weight = w.motherHP ? sinf(PI*cinema.introMs/1500.f) : 0;
	Camera::getInstance().update(dt,w.x,w.y,weight);
}

void StateGame::renderJump()
{
	float t = 1-cinema.jumpMs/760.f;
	const int x = SCREEN_W/2, y = SCREEN_H/2;
	SpaceArt::background(0,600*t,run.sector);
	SDLBase::drawOverlay(110);
	for(int i = 0; i < 104; ++i)
	{
		float a = i*2.39996f, dx = cosf(a)*1.65f, dy = sinf(a);
		float r = 52+fmodf(i*47+600*t*t,470);
		float length = 10+85*sinf(PI*t);
		SDLBase::drawLine(x+r*dx,y+r*dy,x+(r+length)*dx,y+(r+length)*dy,
		                  i%7 ? 0x385D92 : 0x92E9FF,1);
	}
	int py = y+int(175*powf(1-t,3)-170*t*t*t);
	for(int side : {-1,1})
	{
		int px = x+side*9;
		SDLBase::drawRect(px-3,py+29,6,120,0x2555A7);
		SDLBase::drawRect(px-1,py+29,3,80,0x72F5FE);
	}
	SpaceArt::glow(x,py+32,SpaceArt::CYAN);
	ship->render(ship->x+ship->w/2-x,ship->y+ship->h/2-py);
	SDLBase::drawRect(0,0,SCREEN_W,64,0x040915);
	SDLBase::drawRect(0,SCREEN_H-116,SCREEN_W,116,0x040915);
	SpaceArt::journeyPath(run.sector,SCREEN_H-85);
	cinema.title->setPos(x-int(cinema.title->getWidth()/2),SCREEN_H-60);
	cinema.title->render();
}

void StateGame::renderCues(float cameraX, float cameraY)
{
	if(cinema.impactMs)
	{
		auto &cam = Camera::getInstance();
		int x = int((cinema.x-cameraX)*cam.scale()), y = int((cinema.y-cameraY)*cam.scale());
		SpaceArt::glow(x,y,SpaceArt::AMBER);
		for(int i = 0; i < 18; ++i)
		{
			float a = i*PI/9, dx = cosf(a), dy = sinf(a);
			int r = i%3 ? 48 : 82;
			SDLBase::drawLine(x+dx*18,y+dy*18,x+dx*r,y+dy*r,0xFFE2A4,1);
		}
	}
	if(cinema.introMs || cinema.slowMs)
	{
		int height = cinema.introMs ? int(22*sinf(PI*cinema.introMs/1500.f)) : 4;
		if(height <= 0) return;
		int color = cinema.introMs ? 0x080B1D : 0x4AAFAA;
		SDLBase::drawRect(0,0,SCREEN_W,height,color);
		SDLBase::drawRect(0,SCREEN_H-height,SCREEN_W,height,color);
	}
}
