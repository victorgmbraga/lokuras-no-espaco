#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

using E = Expedition;
using std::string;
using std::to_string;

namespace
{
void pull(float &x, float &y, float dx, float dy, float range, float step)
{
	float d = hypotf(dx, dy);
	if(d < 1 || d >= range) return;
	float factor = fminf(1, step/d);
	x += dx*factor;
	y += dy*factor;
}

void centered(Text &text, const string &value, int y)
{
	text.setText(value);
	text.setPos(static_cast<int>((SCREEN_W-text.getWidth())/2), y);
}
}

void StateGame::openChoice()
{
	if(sfxEngine)
		sfxEngine->setVolume(0);
	choices.open(run, ship ? ship->hp : 0, static_cast<int>(fuel));
}

void StateGame::choose(int slot)
{
	if(run.panel == E::ROUTE)
	{
		travel(static_cast<E::Route>(slot));
		return;
	}
	bool installing = run.panel == E::TECHNOLOGY;
	if(run.panel == E::ENCOUNTER)
	{
		bool accept = slot == 0;
		int cost = run.event == E::WORMHOLE ? 25 : run.event == E::TRADER ? 30 : run.event == E::SALVAGE ? 20 : 0;
		bool lethal = (run.event == E::STATION && ship->hp <= 10) || (run.event == E::RELAY && ship->hp <= 15);
		if(accept && (lethal || fuel < cost))
		{
			choices.insufficient();
			return;
		}
		if(!accept) run.event = E::NONE;
		run.panel = E::FLIGHT;
		fuel -= accept ? cost : 0;
		switch(run.event)
		{
			case E::STATION: damageShip(10, "Posto clandestino"); fuel = 100; break;
			case E::HITCHHIKER: run.passenger = true; break;
			case E::WORMHOLE: run.charge = run.required()*35/100; break;
			case E::TRADER: run.draft(); openChoice(); break;
			case E::RELAY: damageShip(15,"Relé orbital"); run.charge = run.required()/2; break;
			case E::SALVAGE: ship->hp = (std::min)(100,ship->hp+35); break;
			default: break;
		}
		floaters.toast(E::briefing(run.sector));
	}
	else if(run.panel == E::TECHNOLOGY)
	{
		int id = run.offer[slot];
		run.panel = E::FLIGHT;
		if(id < E::TECH_COUNT)
		{
			++run.acquired;
			++run.level[id];
			floaters.toast(string(E::techName(id)) + "   /   Nível " + to_string(run.level[id]));
		}
		else if(id == E::TECH_COUNT) ship->hp = (std::min)(100, ship->hp+30);
		else if(id == E::TECH_COUNT+1) fuel = fminf(100, fuel+40);
		else score += 500;
	}
	if(installing) installSound->play(0);
	else sfxPickup->play(0);
	updatePanel();
}

void StateGame::travel(E::Route route)
{
	int hp = ship ? ship->hp : 100;
	if(route == E::SAFE) hp = (std::min)(100, hp+20);
	Camera::getInstance().unBind();
	clearSector();
	run.next(route);
	radio.enter(run.sector);
	jumpSound->play(0);
	createSector(hp);
	Camera::getInstance().bind(ship.get());
	shipSprite->restore();
	ship->setShield(4000);
	effects = FlightEffects();
	effects.paint = PlayStats::hangar().active(Hangar::PAINT);
	floaters.deactivateAll();
	invulnTime = shakeTime = shootCooldown = comboTimer = comboStreak = 0;
	comboMult = 1;
	boomActive = false;
	powerUpCooldown = route == E::DANGER ? 3500 : route == E::SAFE ? 23000 : 12000;
	targetLabel->setText("BALIZA");
	if(run.panel == E::ENCOUNTER) openChoice();
	else floaters.toast(E::briefing(run.sector));
	updatePanel();
}

void StateGame::newBeacon()
{
	float sx = ship->x+ship->w/2, sy = ship->y+ship->h/2;
	float best = -1;
	for(int attempt = 0; attempt < 80; ++attempt)
	{
		float x = static_cast<float>(160 + run.navigation() % (worldWidth-320));
		float y = static_cast<float>(195 + run.navigation() % (worldHeight-355));
		float d = hypotf(x-sx, y-sy);
		if(tileMap->solidAt(x,y)) d *= .45f;
		if(earth && hypotf(x-earth->x-earth->w/2, y-earth->y-earth->h/2) < 250) d *= .3f;
		if(run.sector == 4)
			for(auto &well : wells)
				if(hypotf(x-well.x,y-well.y) < 200) d *= .3f;
		if(d > best)
		{
			best = d;
			run.targetX = x;
			run.targetY = y;
		}
		if(best > 870) break;
	}
}

void StateGame::updateJourney(int dt)
{
	run.elapsed += dt;
	run.pulseMs = (std::max)(0,run.pulseMs-dt);
	float x = ship->x+ship->w/2, y = ship->y+ship->h/2;
	auto hazard = [&](int damage, const char *name) {
		if(invulnTime > 0 || ship->getShieldTime() > 0) return;
		damageShip(damage, name);
		invulnTime = 950;
		shakeTime = 180;
		floaters.add("-" + to_string(damage), x, y, {255,126,108,255}, false, 900);
	};
	if(run.event == E::STALKER)
	{
		pull(pursuer.x,pursuer.y,x-pursuer.x,y-pursuer.y,4000,.115f*dt);
		if(hypotf(x-pursuer.x,y-pursuer.y) < 67) hazard(6,"Planeta perseguidor");
	}
	if(run.sector == 3)
	{
		run.stormClock += dt;
		if(run.stormClock >= 7000)
		{
			run.stormClock -= 7000;
			run.stormX = static_cast<int>(x);
		}
		if(run.stormX && run.stormClock >= 1800 && run.stormClock < 2400 &&
		   fabsf(x-run.stormX) < 115)
			hazard(9,"Tempestade elétrica");
	}
	if(run.sector == 4)
		for(auto &well : wells)
		{
			ship->attract(well, 380, .00081f, dt);
			if(hypotf(x-well.x,y-well.y) < 66) hazard(8,"Poço de gravidade");
		}
	if(ship->hp <= 0) return;
	bool inside = hypotf(x-run.targetX, y-run.targetY) <= 85;
	if(run.ready)
	{
		if(!earth && inside && run.panel == E::FLIGHT)
		{
			score += 250 + (run.passenger ? 600 : run.event == E::STALKER ? 800 : 0);
			run.panel = E::ROUTE;
			openChoice();
		}
		return;
	}
	run.charge += dt;
	if(inside)
	{
		bool fast = run.sector == 2 && hypotf(ship->getVelX(),ship->getVelY()) >= .32f;
		run.charge += fast ? 6000 : 3000;
		score += fast ? 100 : 50;
		int repair = run.route == E::DANGER ? 3 : 5;
		int protection = run.route == E::DANGER ? 800 : 1250;
		ship->hp = (std::min)(100, ship->hp + repair);
		ship->setShield((std::max)(ship->getShieldTime(), protection));
		if(ufo)
		{
			run.originX = run.targetX;
			run.originY = run.targetY;
			run.impactX = ufo->x + ufo->w/2;
			run.impactY = ufo->y + ufo->h/2;
			run.pulseMs = 340;
			ufo->hp -= 2;
			if(ufo->hp <= 0) killUfo();
			else floaters.add("-2",run.impactX,run.impactY,{95,245,233,255},false,800);
		}
		effects.burst(run.targetX,run.targetY,30,0x57F5CA);
		sfxPickup->play(0);
		floaters.add(fast ? "RÁPIDA +100" : "+50",x,y,{104,255,219,255},false,900);
		if(run.charge < run.required() || (earth && ufo)) newBeacon();
	}
	if(run.charge >= run.required() && !(earth && ufo))
	{
		run.ready = gatePassed = true;
		if(!earth)
		{
			newBeacon();
			targetLabel->setText("SALTO");
		}
		floaters.toast(earth ? "Aproximação liberada! Pouse na Terra." : "Salto pronto! Cruze o portal dourado.");
	}
}

int StateGame::collisionCost(int damage)
{
	if(run.hull == Hangar::VESPER) damage = (damage*13+5)/10;
	if(run.hull == Hangar::ATLAS) damage = (damage*7+5)/10;
	int rank = run.level[E::KINETIC];
	if(!rank) return damage;
	ship->rechargeDash();
	effects.burst(ship->x+ship->w/2,ship->y+ship->h/2,18,0x79EAFF);
	return (std::max)(1, damage*(85-10*rank)/100);
}

void StateGame::dashModules(float x, float y)
{
	dashSound->play(0);
	if(run.level[E::CLONE]) radio.react(FlightRadio::CLONE);
	else if(run.level[E::WARP]) radio.react(FlightRadio::WARP);
	int warp = run.level[E::WARP];
	if(warp)
	{
		float a = ship->getRotation()*PI/180;
		ship->x -= sinf(a)*(60+40*warp);
		ship->y -= cosf(a)*(60+40*warp);
		effects.burst(x,y,25,0xB5A3FF);
	}
	int clone = run.level[E::CLONE], well = run.level[E::WELL];
	if(clone || well)
	{
		echo.x = x;
		echo.y = y;
		run.echoMs = 900 + 250*clone + (well && clone ? 400 : 0);
	}
}

void StateGame::updateModules(int dt)
{
	run.echoMs = (std::max)(0, run.echoMs-dt);
	run.retreatMs = (std::max)(0, run.retreatMs-dt);
	int engine = run.level[E::UNSTABLE];
	float factor = engine ? 1 + (100-ship->hp)*(15+10*engine)*.0001f : 1;
	ship->setEngine(factor * (run.hull == Hangar::VESPER ? 1.18f : run.hull == Hangar::ATLAS ? .86f : 1.f));
	int magnet = run.level[E::MAGNET];
	if(magnet)
		for(const auto &item : powerUpArray)
		{
			float dx = ship->x + ship->w/2 - item->x - item->w/2;
			float dy = ship->y + ship->h/2 - item->y - item->h/2;
			float old = item->y;
			pull(item->x,item->y,dx,dy,static_cast<float>(180+100*magnet),.62f*dt);
			item->baseY += item->y-old;
		}
	int well = run.level[E::WELL];
	if(run.echoMs <= 0 || !well) return;
	float range = static_cast<float>(190 + 70 * well);
	auto attract = [&](GameObject *obj) {
		pull(obj->x,obj->y,echo.x-obj->x-obj->w/2,echo.y-obj->y-obj->h/2,range,.24f*dt);
	};
	for(const auto &p : planetArray) attract(p.get());
	for(const auto &m : mineArray) attract(m.get());
	for(const auto &a : asteroidArray) attract(a.get());
	if(ufo) attract(ufo.get());
	fleet.pullDrones(echo.x, echo.y, range, .29f*dt);
	projectiles.pullEnemyShots(echo.x, echo.y, range, .39f*dt);
}

void StateGame::updatePanel()
{
	if(!hud || !ship) return;
	hud->setLife(ship->hp);
	hud->setFuel(static_cast<int>(ceilf(fuel)));
	hud->setFlight(*ship);
	hud->setBossLife(ufo ? ufo->hp : 0, ufo ? ufo->maxHp : 0, wave, fleet.bossName(run.sector));
	hud->update(gameTimeMs, destroyedCount, score, comboMult, comboStreak, comboTimer, gatePassed);
	if(run.sector)
	{
		const char *objective = E::sectorName(run.sector);
		if(earth && ufo) objective = "Derrote o Regente";
		if(run.ready) objective = earth ? "Pouse na Terra" : "Cruze o portal";
		hud->setSector(run.sector, run.percent(), objective);
	}
}

void StateGame::updatePause()
{
	if(run.sector)
	{
		string route = run.event != E::NONE ? E::eventName(run.event) : E::routeName(run.route);
		centered(*loadout, string(Hangar::shipName(run.hull)) + "    /    " +
		         Hangar::contractName(run.contract) + "    /    " + route, 348);
		centered(*sectorTip, E::briefing(run.sector), 490);
	}
	string rows[2];
	int count = 0;
	for(int i = 0; i < E::TECH_COUNT; ++i)
	{
		if(!run.level[i]) continue;
		size_t rowIdx = static_cast<size_t>((std::min)(1, count / 4));
		++count;
		string &row = rows[rowIdx];
		if(!row.empty()) row += "    /    ";
		row += string(E::techName(i)) + " " + to_string(run.level[i]);
	}
	if(!count) rows[0] = "Derrube um UFO para escolher uma tecnologia";
	centered(*modules[0], rows[0], 426);
	centered(*modules[1], rows[1], 456);
}

void StateGame::renderFields(float cameraX, float cameraY)
{
	if(run.sector == 4)
		for(auto &well : wells)
		{
			int x = static_cast<int>(well.x-cameraX), y = static_cast<int>(well.y-cameraY);
			for(int r = 1; r <= 3; ++r)
				SDLBase::drawCircle(x,y,55+r*11,0x8C78C8);
			for(int j = -54; j <= 54; j+=3)
			{
				int w = static_cast<int>(sqrtf(static_cast<float>(54*54-j*j)));
				SDLBase::drawRect(x-w,y+j,2*w,3,0x040719);
			}
			for(int i = 0; i < 45; ++i)
			{
				float a = 2*PI*i/45 + run.elapsed*.001f;
				int radius = 68 + i%5*13;
				SDLBase::drawRect(x+static_cast<int>(cosf(a)*radius),y+static_cast<int>(sinf(a)*radius),5,4,0xFAC086);
			}
		}
	if(run.event == E::STALKER)
	{
		int x = static_cast<int>(pursuer.x-cameraX), y = static_cast<int>(pursuer.y-cameraY);
		SpaceArt::glow(x,y,SpaceArt::AMBER);
		redPlanetSprite->render(x-redPlanetSprite->getWidth()/2,y-redPlanetSprite->getHeight()/2);
		SDLBase::drawCircle(x,y,30,0xFF8F65);
	}
}

void StateGame::renderModules(float cameraX, float cameraY)
{
	if(run.sector == 3 && ship)
	{
		SpaceArt::fog(static_cast<int>(ship->x+ship->w/2-cameraX),
		              static_cast<int>(ship->y+ship->h/2-cameraY));
		if(run.stormX && run.stormClock < 2400)
		{
			int x = static_cast<int>(run.stormX-cameraX);
			bool live = run.stormClock >= 1800;
			for(int side : {-1,1})
				SDLBase::drawRect(x+side*115,0,4,WORLD_BUFFER_H,live ? 0xFF9B72 : 0xCF86FF);
			for(int y = 0; y < WORLD_BUFFER_H; y+=28)
			{
				int offset = (y%56 ? -1 : 1)*(live ? 94 : 24);
				SDLBase::drawLine(x+offset,y,x-offset,y+28, live ? 0xFFE7BD : 0xA97AD3, live ? 1 : 10);
			}
		}
	}
	if(run.pulseMs > 0 && !GameSettings::reduceFlash())
	{
		int x = static_cast<int>(run.originX-cameraX), y = static_cast<int>(run.originY-cameraY);
		float t = 1 - run.pulseMs/340.f;
		int px = x + static_cast<int>((run.impactX-run.originX)*t);
		int py = y + static_cast<int>((run.impactY-run.originY)*t);
		SDLBase::drawCircle(x,y,85+static_cast<int>(120*t),0x6BE8DE);
		SDLBase::drawLine(x,y,px,py,0x58DAD7,16);
		SpaceArt::glow(px,py,SpaceArt::CYAN);
		SDLBase::drawRect(px-5,py-5,10,10,0xCBFFF9);
	}
	if(run.echoMs > 0)
	{
		int x = static_cast<int>(echo.x-cameraX), y = static_cast<int>(echo.y-cameraY);
		SpaceArt::glow(x,y,SpaceArt::VIOLET);
		if(run.level[E::WELL])
			for(int r = 0; r < 3; ++r)
				SDLBase::drawCircle(x,y,18 + (run.echoMs/6 + r*26)%78,0xC58BFF);
		if(run.level[E::CLONE])
		{
			shipSprite->render(x-47,y-50);
			for(int j = -42; j <= 42; j+=7)
				SDLBase::drawRect(x-39,y+j,78,2,0x5EB2C7);
		}
	}
}
