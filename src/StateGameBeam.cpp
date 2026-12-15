#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

namespace
{
bool vulnerable(const FollowerObject *ufo)
{
	return ufo && ufo->hp * 4 <= ufo->maxHp;
}
}

void StateGame::updateBeam(int dt)
{
	auto &im = InputManager::getInstance();
	bool held = im.isKeyPressed(SDLK_e) || im.isKeyDown(SDLK_e) ||
	            im.isMouseHeld(3) || im.isMouseDown(3) || im.isJoyHeld(2) || im.isJoyDown(2);
	float x = ship->x + ship->w/2, y = ship->y + ship->h/2;
	auto inRange = [this,x,y](float px, float py) { return hypotf(px-x,py-y) <= beamRange(); };
	beam.cooldown = (std::max)(0,beam.cooldown-dt);
	beam.linkMs = (std::max)(0,beam.linkMs-dt);
	for(auto &piece : beam.scrap) piece.life -= dt;
	beam.scrap.erase(std::remove_if(beam.scrap.begin(),beam.scrap.end(),
		[](const TractorBeam::Scrap &s){ return s.life <= 0; }),beam.scrap.end());

	if(beam.ally > 0)
	{
		beam.ally = (std::max)(0,beam.ally-dt);
		beam.shot -= dt;
		if(beam.shot <= 0 && beam.ally && (ufo || !fleet.allDrones().empty()))
		{
			float tx = ufo ? ufo->x+ufo->w/2 : fleet.allDrones().front().x;
			float ty = ufo ? ufo->y+ufo->h/2 : fleet.allDrones().front().y;
			float a = atan2f(ty-y+48,tx-x-58);
			projectiles.allBullets().push_back({x+58,y-48,.86f*cosf(a),.86f*sinf(a),1250,1,60,false});
			beam.shot = 800;
		}
	}

	if(!held && beam.active && beam.rocks)
	{
		const float a = ship->getRotation()*PI/180;
		for(int i = 0; i < beam.rocks; ++i)
		{
			float offset = beam.rocks == 1 ? 0 : (i ? 16.f : -16.f);
			float dx = -sinf(a), dy = -cosf(a);
			projectiles.allBullets().push_back({x+50*dx+offset*dy,y+50*dy-offset*dx,
			                                    .84f*dx,.84f*dy,1550,4+2*run.level[Expedition::MASS],80,false,true});
		}
		beam.rocks = 0;
		effects.burst(x,y,12,0xFFCC72);
	}
	beam.active = held && !beam.overheated;
	if(!beam.active)
	{
		beam.heat = (std::max)(0,beam.heat-dt*(4+2*run.level[Expedition::COOLER]));
		if(!beam.heat) beam.overheated = false;
		return;
	}

	beam.heat += dt*(1+2*beam.rocks);
	if(beam.heat >= TractorBeam::HEAT_LIMIT)
	{
		beam.heat = TractorBeam::HEAT_LIMIT;
		beam.overheated = true;
		beam.active = false;
		beam.rocks = 0;
		effects.burst(x,y,20,0xFF8957);
		floaters.toast("Feixe superaquecido! Resfriando...");
		return;
	}

	// O resgate de um UFO tem prioridade mesmo durante o intervalo entre capturas.
	if(vulnerable(ufo.get()) && inRange(ufo->x+ufo->w/2,ufo->y+ufo->h/2))
	{
		++record.captures;
		beam.link(ufo->x+ufo->w/2,ufo->y+ufo->h/2);
		bool full = run.phaseCores == 3;
		if(full) score += 300;
		else ++run.phaseCores;
		provoke(2);
		killUfo();
		floaters.toast(full ? "Núcleo de fase máximo! +300 pontos" : "Núcleo de fase roubado! Impulso ativa escudo.");
		return;
	}
	if(beam.cooldown) return;
	auto capture = [&](float px, float py, const char *msg) {
		++record.captures;
		beam.link(px,py);
		beam.cooldown = 280;
		effects.burst(px,py,14,0x75FFEA);
		floaters.add(msg,x,y-80,{121,255,219,255},false,950);
		sfxPickup->play(0);
	};
	auto &drones = fleet.allDrones();
	for(auto it = drones.begin(); it != drones.end(); ++it)
		if(inRange(it->x,it->y))
		{
			capture(it->x,it->y,"ALIADO 12s");
			drones.erase(it);
			beam.ally = 12000;
			provoke(2);
			if(run.sector == 5 && !run.ready) run.mission.bonus = true;
			return;
		}
	for(auto it = beam.scrap.begin(); it != beam.scrap.end(); ++it)
		if(fuel < 100 && inRange(it->x,it->y))
		{
			capture(it->x,it->y,"COMBUSTÍVEL");
			fuel = fminf(100,fuel+12);
			beam.scrap.erase(it);
			return;
		}
	if(beam.rocks >= 2) return;
	for(auto it = asteroidArray.begin(); it != asteroidArray.end(); ++it)
	{
		float ax = (*it)->x+(*it)->w/2, ay = (*it)->y+(*it)->h/2;
		if(!inRange(ax,ay)) continue;
		capture(ax,ay,"SOLTE PARA LANÇAR");
		++beam.rocks;
		asteroidArray.erase(it);
		return;
	}
}

void StateGame::updateBeamPanel()
{
	using std::to_string;
	std::string status = beam.overheated ? "RESFRIANDO" : beam.rocks ? "Solte para lançar" :
	                     vulnerable(ufo.get()) ? "E   Capture o UFO" : "E   Feixe";
	status += "   " + to_string(100*beam.heat/TractorBeam::HEAT_LIMIT) + "%";
	if(beam.ally) status += "   Aliado " + to_string((beam.ally+999)/1000) + "s";
	if(run.phaseCores) status += "   Fase " + to_string(run.phaseCores);
	if(run.moonBlocks) status += "   Lua ×"+to_string(run.moonBlocks);
	if(run.warrantyMs) status += "   2× "+to_string((run.warrantyMs+999)/1000)+"s";
	if(run.vortexMs) status += "   Vórtice "+to_string((run.vortexMs+999)/1000)+"s";
	beamLabel->setText(status);
}

void StateGame::renderBeam(float cameraX, float cameraY)
{
	int x = static_cast<int>(ship->x+ship->w/2-cameraX);
	int y = static_cast<int>(ship->y+ship->h/2-cameraY);
	for(const auto &s : beam.scrap)
	{
		int px = static_cast<int>(s.x-cameraX), py = static_cast<int>(s.y-cameraY);
		SDLBase::drawCircle(px,py,13,0x7BB7B1);
		for(int j = -1; j <= 1; ++j)
			SDLBase::drawRect(px-6+j*3,py-2+j*6,11,4,0x88FFBA);
	}
	if(vulnerable(ufo.get()))
		SDLBase::drawCircle(static_cast<int>(ufo->x+ufo->w/2-cameraX),
		                    static_cast<int>(ufo->y+ufo->h/2-cameraY),58,0x68FFCB);
	if(beam.linkMs > 0)
		for(int side : {-1,1})
			SDLBase::drawLine(x+side*10,y,static_cast<int>(beam.linkX-cameraX),
			                  static_cast<int>(beam.linkY-cameraY),0x84FCEA,2);
	if(beam.active)
	{
		int tint = beam.heat > 7500 ? 0xFF9061 : 0x5AE4E8;
		for(int i = 0; i < 80; ++i)
		{
			float a = i*PI/40;
			int r = i%4 || GameSettings::reduceFlash() ? beamRange() : beamRange()-(gameTimeMs/7)%180;
			SDLBase::drawRect(x+static_cast<int>(cosf(a)*r)-2,y+static_cast<int>(sinf(a)*r)-2,4,4,tint);
		}
		for(int i = 0; i < beam.rocks; ++i)
		{
			float a = gameTimeMs*.003f + i*PI;
			int px = x+static_cast<int>(cosf(a)*78), py = y+static_cast<int>(sinf(a)*78);
			SDLBase::drawLine(x,y,px,py,tint,5);
			asteroidSprite->render(px-asteroidSprite->getRenderWidth()/2,py-asteroidSprite->getRenderHeight()/2);
			SDLBase::drawCircle(px,py,26,tint);
		}
	}
	if(beam.ally)
	{
		SpaceArt::glow(x+58,y-48,SpaceArt::CYAN);
		SDLBase::drawRect(x+44,y-51,28,6,0x60C5DD);
		SDLBase::drawRect(x+52,y-55,12,14,0xCAFFF7);
		SDLBase::drawRect(x+54,y-52,8,6,0x23688F);
	}
}
