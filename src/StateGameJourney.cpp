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
		if(!GameSettings::reduceFlash())
		{
			cinema.jumpMs = 760;
			cinema.title.reset(new Text(UI_FONT,"Setor "+to_string(run.sector)+"   /   "+E::sectorName(run.sector),
			                            30,0,{225,247,255,255}));
		}
		return;
	}
	bool installing = run.panel == E::TECHNOLOGY;
	if(run.panel == E::ENCOUNTER && run.hasContact())
	{
		if(!resolveMeeting(slot)) return;
	}
	else if(run.panel == E::ENCOUNTER)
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
			const auto *fusion = run.fusionFor(id);
			int rank = run.nextRank(id);
			if(rank > run.level[id]+1) --run.upgrades;
			run.level[id] = rank;
			run.focus = id;
			if(fusion)
			{
				floaters.toast(string(fusion->name)+"   /   "+fusion->effect);
				effects.burst(ship->x+ship->w/2,ship->y+ship->h/2,40,0xFFE175);
			}
			else floaters.toast(string(E::techName(id)) + "   /   Nível " + to_string(rank));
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
	cinema = Cinema();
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
	run.warrantyMs = (std::max)(0,run.warrantyMs-dt);
	run.vortexMs = (std::max)(0,run.vortexMs-dt);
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
		{
			if(!run.ready) run.mission.bonus = false;
			hazard(9,"Tempestade elétrica");
		}
	}
	if(run.sector == 4)
		for(auto &well : wells)
		{
			ship->attract(well, 380, .00081f, dt);
			if(hypotf(x-well.x,y-well.y) < 66)
			{
				if(!run.ready) run.mission.bonus = false;
				hazard(8,"Poço de gravidade");
			}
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
	updateMission(dt,x,y);
}

int StateGame::collisionCost(int damage)
{
	if(run.hull == Hangar::VESPER) damage = (damage*13+5)/10;
	if(run.hull == Hangar::ATLAS) damage = (damage*7+5)/10;
	int rank = run.level[E::KINETIC];
	if(!rank) return damage;
	ship->rechargeDash();
	if(run.evolved(E::REACTOR))
	{
		fuel = fminf(100,fuel+8);
		ship->setShield((std::max)(ship->getShieldTime(),1500));
	}
	effects.burst(ship->x+ship->w/2,ship->y+ship->h/2,18,0x79EAFF);
	return (std::max)(1, damage*(85-10*rank)/100);
}

void StateGame::dashModules(float x, float y)
{
	dashSound->play(0);
	int shield = (run.phaseCores ? 300+250*run.phaseCores : 0) + 250*run.level[E::PHASE];
	if(shield) ship->setShield((std::max)(ship->getShieldTime(),shield));
	ship->shortenDash(300*run.level[E::CAPACITOR]);
	if(run.evolved(E::FORBIDDEN)) ship->setBoost(1.75f,1250);
	if(run.level[E::ARC]) projectiles.discharge(x,y,4+4*run.level[E::ARC]);
	if(run.level[E::REPULSE])
	{
		auto &shots = projectiles.allBullets();
		float radius = 120+65*run.level[E::REPULSE];
		shots.erase(std::remove_if(shots.begin(),shots.end(),[=](const ProjectileSystem::Bullet &b){
			return b.enemy && hypotf(x-b.x,y-b.y) <= radius;
		}),shots.end());
		effects.burst(x,y,26,0x61E3F7);
	}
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
		cloneTimer = 0;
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
	factor *= 1+.10f*run.level[E::OVERDRIVE];
	if(record.code.modifier() == 1) factor *= 1.15f;
	if(run.sector) updateCompanions(dt);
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
	if(run.evolved(E::SINGULARITY))
	{
		float x = ship->x+ship->w/2, y = ship->y+ship->h/2;
		for(auto &s : beam.scrap) pull(s.x,s.y,x-s.x,y-s.y,520,.45f*dt);
		for(auto &a : asteroidArray)
			pull(a->x,a->y,x-a->x-a->w/2,y-a->y-a->h/2,520,.27f*dt);
		for(auto &item : powerUpArray)
		{
			float old = item->y;
			pull(item->x,item->y,x-item->x-item->w/2,y-item->y-item->h/2,700,.85f*dt);
			item->baseY += item->y-old;
		}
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
		updateBeamPanel();
		hud->setSector(run.sector, run.percent(), missionStatus());
		static const char *labels[] = {"", "PEÇA", "BRECHA", "SINAL", "ÓRBITA", "E • PORTA", "INVASOR"};
		std::string label = labels[run.sector];
		if(run.ready) label = "SALTO";
		else if(run.sector == 5 && run.mission.steps == 3) label = "E • FAROL";
		else if(earth && run.mission.steps >= run.mission.goal(run.sector)) label = "PULSO";
		else if(earth && run.mission.timer < 0) label = "EM "+to_string((999-run.mission.timer)/1000)+"s";
		targetLabel->setText(label);
	}
}

void StateGame::updatePause()
{
	if(run.sector)
	{
		string route = run.event != E::NONE ? E::eventName(run.event) : E::routeName(run.route);
		centered(*loadout, string(Hangar::shipName(run.hull)) + "    /    " +
		         Hangar::contractName(run.contract) + "    /    " + route, 161);
		centered(*sectorTip, E::briefing(run.sector), 187);
		static const char *goals[] = {"", "Use o feixe em todas as peças", "Passe por todas as brechas sem errar",
			"Evite todas as descargas", "Evite os dois núcleos", "Capture um drone na estação", "Proteja a Terra sem impactos"};
		string status = run.mission.steps >= run.mission.goal(run.sector) ? (run.mission.bonus ? "Recebido" : "Perdido") :
		                run.mission.bonus ? "Ativo" : run.sector == 5 ? "Pendente" : "Perdido";
		centered(*bonusLabel, status+"   /   "+goals[run.sector]+"   /   +300 pts, +15% tanque, nível extra",214);
		string detail = run.wanted.motherHP ? "Derrube a nave-mãe para limpar a ficha" :
		                run.wanted.defeated ? "Nave-mãe abatida   /   Limite de 4 estrelas" :
		                "Abates e capturas atraem reforços";
		centered(*pursuitTip,detail+"   /   +"+to_string(25*(run.wanted.rank-1))+"% por abate   /   Níveis extras "+to_string(run.upgrades),245);
	}
	std::array<string,8> rows;
	int count = 0;
	for(int i = 0; i < E::TECH_COUNT; ++i)
	{
		if(!run.level[i]) continue;
		string &row = rows[count++ / 3];
		if(!row.empty()) row += "    /    ";
		row += string(E::techName(i)) + " " + to_string(run.level[i]);
	}
	if(!count) rows[0] = "Derrube um UFO para escolher uma tecnologia";
	if(run.sector && rows[1].empty())
		rows[1] = "E   /   Rocha protege ou voa ao soltar   •   Drone vira aliado   •   Destroços dão combustível";
	int y = run.sector ? 410 : 425;
	for(size_t i = 0; i < rows.size(); ++i)
	{
		centered(*modules[i], rows[i], y);
		if(!rows[i].empty()) y += 21;
	}
	for(int i = 0; i < E::EVOLUTION_COUNT; ++i)
	{
		const auto &r = E::recipes[i];
		bool active = run.evolved(static_cast<E::Evolution>(i));
		centered(*evolutions[i],active ? string(r.name)+"   /   "+r.effect : "",y);
		if(active) y += 21;
	}
	pauseBottom = run.sector ? y+17 : 532;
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
	if(run.sector && ship) renderCompanions(cameraX,cameraY);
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

void StateGame::updateCompanions(int dt)
{
	int engineer = run.level[E::ENGINEER];
	bool army = run.evolved(E::ARMY) && run.echoMs;
	if(!engineer && !army) return;
	float tx, ty;
	if(run.wanted.motherHP)
	{
		tx = run.wanted.x;
		ty = run.wanted.y;
	}
	else if(ufo)
	{
		tx = ufo->x+ufo->w/2;
		ty = ufo->y+ufo->h/2;
	}
	else if(!fleet.allDrones().empty())
	{
		tx = fleet.allDrones().front().x;
		ty = fleet.allDrones().front().y;
	}
	else return;
	auto fire = [&](float x, float y) {
		float a = atan2f(ty-y,tx-x);
		projectiles.allBullets().emplace_back(x,y,.86f*cosf(a),.86f*sinf(a),1300,1,60,false);
	};
	if(engineer && (droneTimer -= dt) <= 0)
	{
		int size = run.evolved(E::PIRATES) ? 3 : 1;
		for(int i = 0; i < size; ++i)
			fire(ship->x+ship->w/2+(i-1)*70,ship->y+ship->h/2+65);
		droneTimer = 2200-400*engineer;
	}
	if(army && (cloneTimer -= dt) <= 0)
	{
		for(int side : {-1,1}) fire(echo.x+side*105,echo.y);
		cloneTimer = 420;
	}
}

void StateGame::renderCompanions(float cx, float cy)
{
	int x = static_cast<int>(ship->x+ship->w/2-cx), y = static_cast<int>(ship->y+ship->h/2-cy);
	if(run.evolved(E::SINGULARITY))
		for(int i = 0; i < 24; ++i)
		{
			float a = i*PI/12+(GameSettings::reduceFlash() ? 0 : run.elapsed*.002f);
			SDLBase::drawRect(x+static_cast<int>(100*cosf(a)),y+static_cast<int>(100*sinf(a)),5,5,0xC79DFF);
		}
	if(run.level[E::ENGINEER])
	{
		int size = run.evolved(E::PIRATES) ? 3 : 1;
		for(int i = 0; i < size; ++i)
		{
			int px = x+(i-1)*70;
			SDLBase::drawRect(px-14,y+62,28,7,0x73A5DB);
			SDLBase::drawRect(px-7,y+58,14,15,0x2C3967);
			SDLBase::drawRect(px-4,y+60,8,8,0xFFE797);
		}
	}
	if(run.echoMs && run.evolved(E::ARMY))
		for(int side : {-1,1})
		{
			int px = static_cast<int>(echo.x-cx)+side*105, py = static_cast<int>(echo.y-cy);
			shipSprite->render(px-47,py-50);
			for(int j = -42; j <= 42; j+=7)
				SDLBase::drawRect(px-39,py+j,78,2,0xD5A5FE);
		}
}
