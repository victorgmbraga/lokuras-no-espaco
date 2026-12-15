#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

using std::to_string;

namespace
{
constexpr int WAVE_MS = 6100;
constexpr int WARNING_MS = 3400;
constexpr int GAP = 155;
constexpr int SCAN_MS = 2400;
constexpr int HACK_MS = 1600;
constexpr int ORBIT = 230;

int approachTime(const Expedition::Mission &m)
{
	return !m.steps && !m.misses ? 14500 : 6500;
}
}

void StateGame::nextObjective()
{
	auto &m = run.mission;
	m.timer = 0;
	if(m.steps >= m.goal(run.sector))
	{
		// Depois da defesa ainda há pulsos para quem enfrenta o Regente sem atirar.
		if(!earth || ufo) newBeacon();
		return;
	}
	switch(run.sector)
	{
		case 1:
			if(!m.steps)
			{
				run.targetX = 416;
				run.targetY = worldHeight-480.f;
			}
			else newBeacon();
			beam.scrap.push_back({run.targetX+79,run.targetY+54,30000});
			break;
		case 2:
			run.targetX = worldWidth*.5f;
			run.targetY = worldHeight*((m.steps+m.misses)%2 ? .73f : .27f);
			m.startX = worldWidth+100.f;
			m.timer = -WARNING_MS;
			break;
		case 3:
			// Um transmissor em cada quadrante distante do ponto de partida.
			run.targetX = worldWidth*((m.steps == 0 ? .16f : .70f) + (run.navigation()%140)*.001f);
			run.targetY = worldHeight*((m.steps == 2 ? .70f : .16f) + (run.navigation()%140)*.001f);
			break;
		case 4:
		{
			auto &well = wells[m.steps/3];
			float a = m.steps*2*PI/3 + run.elapsed*.00028f;
			run.targetX = well.x + ORBIT*cosf(a);
			run.targetY = well.y + ORBIT*sinf(a);
			break;
		}
		case 5:
		{
			float a = (m.steps+.5f)*2*PI/3;
			float r = m.steps < 3 ? 320.f : 0;
			run.targetX = worldWidth*.5f + r*cosf(a);
			run.targetY = worldHeight*.5f + r*sinf(a);
			break;
		}
		case 6:
		{
			// Alterne os eixos e indique o ponto de entrada antes de cada ataque.
			bool alongX = (m.steps+m.misses)%2 == 0;
			float lane = .18f + (run.navigation()%640)*.001f;
			m.startX = run.targetX = alongX ? (earth->x+earth->w/2 > worldWidth/2 ? 150.f : worldWidth-150.f) : worldWidth*lane;
			m.startY = run.targetY = alongX ? worldHeight*lane : (earth->y+earth->h/2 > worldHeight/2 ? 150.f : worldHeight-150.f);
			m.timer = -WARNING_MS;
			break;
		}
	}
}

void StateGame::missionPulse(int damage)
{
	if(!ufo) return;
	damage += run.level[Expedition::RESONANCE];
	run.originX = run.targetX;
	run.originY = run.targetY;
	run.impactX = ufo->x + ufo->w/2;
	run.impactY = ufo->y + ufo->h/2;
	run.pulseMs = 340;
	ufo->hp -= damage;
	if(ufo->hp <= 0) killUfo();
	else floaters.add("-"+to_string(damage),run.impactX,run.impactY,{95,245,233,255},false,800);
}

void StateGame::updateMission(int dt, float x, float y)
{
	auto &m = run.mission;
	int goal = m.goal(run.sector);
	float d = hypotf(x-run.targetX,y-run.targetY);
	bool reached = d <= 85;
	bool pulling = beam.active && d <= beamRange();
	if(m.steps < goal)
	{
		switch(run.sector)
		{
			case 1:
				if(!pulling && !reached) return;
				if(!pulling) m.bonus = false;
				break;
			case 2:
				// Uma única colisão por frente, mesmo com impulso em sentido contrário.
				m.timer += dt;
				if(m.timer < 0) return;
				m.startX = (worldWidth+100.f)*(1-m.timer/float(WAVE_MS));
				if(m.startX > x) return;
				if(fabsf(y-run.targetY) > GAP)
				{
					m.bonus = false;
					++m.misses;
					if(invulnTime <= 0 && ship->getShieldTime() <= 0) damageShip(8,"Avalanche");
					floaters.toast("Fora da brecha! Próxima onda a caminho.");
					nextObjective();
					return;
				}
				break;
			case 3:
				if(reached) m.timer += dt;
				if(m.timer < SCAN_MS) return;
				break;
			case 4:
				nextObjective();
				if(hypotf(x-run.targetX,y-run.targetY) > 85) return;
				break;
			case 5:
				if(pulling && d <= 155)
				{
					beam.link(run.targetX,run.targetY);
					m.timer += dt;
				}
				if(m.timer < HACK_MS) return;
				if(m.steps < 3)
					fleet.launchDrone(worldWidth*.5f,worldHeight*.5f,true,run.route,worldWidth,worldHeight,effects);
				break;
			case 6:
			{
				m.timer += dt;
				if(m.timer < 0) return;
				float t = fminf(1,m.timer/float(approachTime(m)));
				run.targetX = m.startX+(earth->x+earth->w/2-m.startX)*t;
				run.targetY = m.startY+(earth->y+earth->h/2-m.startY)*t;
				d = hypotf(x-run.targetX,y-run.targetY);
				pulling = beam.active && d <= beamRange();
				if(d > 85 && !pulling)
				{
					if(hypotf(run.targetX-earth->x-earth->w/2,run.targetY-earth->y-earth->h/2) > 85) return;
					m.bonus = false;
					if(++m.misses >= 3)
					{
						damageShip(ship->hp,"Defesa da Terra rompida");
						return;
					}
					floaters.toast("Terra atingida! Escudos restantes " + to_string(3-m.misses));
					nextObjective();
					return;
				}
				break;
			}
		}
		if(pulling && (run.sector == 1 || earth)) beam.link(run.targetX,run.targetY);
		++m.steps;
		run.charge += (run.required()+goal-1)/goal;
		score += 50;
		bool danger = run.route == Expedition::DANGER;
		ship->hp = (std::min)(100,ship->hp+(danger ? 3 : 5));
		ship->setShield((std::max)(ship->getShieldTime(),danger ? 800 : 1250));
		effects.burst(run.targetX,run.targetY,30,0x57F5CA);
		sfxPickup->play(0);
		if(m.steps == goal && m.bonus)
		{
			++run.upgrades;
			score += 300;
			fuel = fminf(100,fuel+15);
			floaters.add("EXTRA +300   COMB +15%   MÓDULO +1",x,y-85,{255,213,122,255},false,1800);
		}
		missionPulse((earth ? 4 : 2) + (run.percent() == 100 ? 2 : 0));
		nextObjective();
	}
	else if(earth && ufo && reached)
	{
		missionPulse(4);
		if(ufo) newBeacon();
	}
	if(m.steps == goal && !(earth && ufo))
	{
		run.ready = gatePassed = true;
		floaters.toast(earth ? "Terra defendida! Pouso liberado." : "Missão cumprida! Cruze o portal dourado.");
	}
}

std::string StateGame::missionStatus() const
{
	if(run.ready) return earth ? "Pouse na Terra" : "Cruze o portal";
	const auto &m = run.mission;
	int goal = m.goal(run.sector);
	std::string progress = to_string(m.steps)+"/"+to_string(goal);
	switch(run.sector)
	{
		case 1: return "Peças   "+progress;
		case 2: return "Brechas  "+progress+(m.timer < 0 ? "   em "+to_string((999-m.timer)/1000)+"s" : "");
		case 3: return "Sinais "+progress+"   "+to_string(m.timer*100/SCAN_MS)+"%";
		case 4: return "Órbitas   "+progress;
		case 5: return (m.steps == 3 ? "E  Farol " : "E  Portas "+to_string(m.steps)+"/3  ")+to_string(m.timer*100/HACK_MS)+"%";
		case 6: return m.steps == goal ? "Derrote o Regente" : "Defesa "+progress+"   Terra "+to_string(3-m.misses)+"/3";
	}
	return "";
}

void StateGame::renderMission(float cameraX, float cameraY)
{
	if(run.ready) return;
	auto &m = run.mission;
	int x = static_cast<int>(run.targetX-cameraX), y = static_cast<int>(run.targetY-cameraY);
	if(run.sector == 3 && hypotf(run.targetX-ship->x-ship->w/2,run.targetY-ship->y-ship->h/2)>380) return;
	SpaceArt::glow(x,y,SpaceArt::CYAN);
	switch(run.sector)
	{
		case 1:
			for(int j = -1; j <= 1; ++j)
			{
				SDLBase::drawRect(x-23,y+j*14-6,46,12,0x426783);
				SDLBase::drawRect(x-18,y+j*14-4,36,8,0xFBC477);
				SDLBase::drawRect(x-13,y+j*14-4,5,8,0xFFFACC);
			}
			break;
		case 2:
		{
			int front = static_cast<int>(m.startX-cameraX);
			for(int py = -32; py < WORLD_BUFFER_H+32; py+=41)
			{
				if(abs(py-y) < GAP) continue;
				int px = front+(py%7)*3;
				asteroidSprite->render(px-asteroidSprite->getRenderWidth()/2,py-asteroidSprite->getRenderHeight()/2);
				SDLBase::drawLine(px+18,py,px+66,py,0xF79862,3);
			}
			for(int side : {-1,1})
			{
				int py = y+side*GAP;
				SDLBase::drawLine(0,py,WORLD_BUFFER_W,py,0x6CFECA,8);
				SDLBase::drawRect(front-10,py-10,20,20,0x65F7BD);
			}
			break;
		}
		case 3:
			SDLBase::drawRect(x-3,y-20,6,46,0xE2C6FF);
			SDLBase::drawRect(x-17,y+22,34,6,0x9D89DC);
			for(int r : {10,22,34}) SDLBase::drawCircle(x,y-17,r,0xEBB1FF);
			break;
		case 4:
		{
			const auto &well = wells[m.steps/3];
			SDLBase::drawCircle(static_cast<int>(well.x-cameraX),static_cast<int>(well.y-cameraY),ORBIT,0x7864AE);
			for(int r : {24,38,52}) SDLBase::drawCircle(x,y,r,0xB5F0FF);
			break;
		}
		case 5:
		{
			int cx = static_cast<int>(worldWidth*.5f-cameraX), cy = static_cast<int>(worldHeight*.5f-cameraY);
			for(int j = 0; j < 3; ++j)
			{
				float a = (j+.5f)*2*PI/3;
				int px = cx+static_cast<int>(320*cosf(a)), py = cy+static_cast<int>(320*sinf(a));
				int tint = j < m.steps ? 0x6AF1BC : 0xF4906A;
				SDLBase::drawLine(cx,cy,px,py,tint,6);
				SDLBase::drawRect(px-33,py-25,66,50,0x55547E);
				SDLBase::drawRect(px-28,py-20,56,40,0x182441);
				for(int k = -1; k <= 1; ++k) SDLBase::drawRect(px+k*14-4,py-12,8,24,tint);
			}
			for(int r : {47,54,119,124}) SDLBase::drawCircle(cx,cy,r,m.steps == 3 ? 0x79FFE6 : 0xAB85EE);
			SpaceArt::glow(cx,cy,SpaceArt::AMBER);
			SDLBase::drawRect(cx-7,cy-32,14,64,0xFFCA77);
			SDLBase::drawRect(cx-20,cy-7,40,14,0xFFFFE8);
			break;
		}
		case 6:
			if(m.steps == m.goal(run.sector)) break;
			if(m.timer < 0)
			{
				SDLBase::drawCircle(x,y,25-55*m.timer/WARNING_MS,0xFFCE71);
				break;
			}
			SDLBase::drawLine(x,y,static_cast<int>(earth->x+earth->w/2-cameraX),
			                  static_cast<int>(earth->y+earth->h/2-cameraY),0xED856F,10);
			for(int side : {-1,1})
			{
				SDLBase::drawRect(x+side*22-6,y-18,12,36,0xFD7358);
				SDLBase::drawRect(x+side*12-7,y-6,14,12,0xD56D82);
			}
			SDLBase::drawCircle(x,y,13,0xFFC189);
			SDLBase::drawRect(x-6,y-6,12,12,0xFFE9A8);
			break;
	}
	if((run.sector == 3 || run.sector == 5) && m.timer)
	{
		SDLBase::drawRect(x-49,y+42,98,10,0x07172D);
		SDLBase::drawRect(x-47,y+44,94*m.timer/(run.sector == 3 ? SCAN_MS : HACK_MS),6,0x74FFE6);
	}
}
