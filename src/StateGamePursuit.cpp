#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

using E = Expedition;
using std::to_string;

namespace
{
constexpr int thresholds[] = {0,0,4,9,15,22};

void star(int x, int y, int color)
{
	static const int widths[] = {1,2,3,3,9,8,7,6,5,5,6,6,7};
	for(int j = 0; j < 13; ++j)
	{
		int w = widths[j], gap = (std::max)(0,2*(j-9));
		SDLBase::drawRect(x-w,y+j,w-gap,1,color);
		SDLBase::drawRect(x+gap,y+j,w-gap,1,color);
	}
}
}

const char *E::Pursuit::name() const
{
	static const char *names[] = {"","Patrulha","Interceptador","Caçador de recompensa","Esquadrão de elite","Nave-mãe"};
	return names[rank];
}

bool E::Pursuit::provoke(int amount)
{
	int previous = rank;
	alert = (std::min)(thresholds[5],alert+amount);
	while(rank < (defeated ? 4 : 5) && alert >= thresholds[rank+1]) ++rank;
	if(rank == previous) return false;
	responseMs = rank == 5 ? 2400 : 900;
	return true;
}

void StateGame::provoke(int amount)
{
	if(!run.sector || !run.wanted.provoke(amount)) return;
	floaters.toast("Procurado "+to_string(run.wanted.rank)+"/5   •   "+run.wanted.name()+" a caminho");
}

void StateGame::updatePursuit(int dt)
{
	auto &w = run.wanted;
	if(w.rank < 2) return;
	float x = ship->x+ship->w/2, y = ship->y+ship->h/2;
	if(!w.motherHP)
	{
		w.responseMs -= dt;
		if(w.responseMs > 0) return;
		if(w.rank < 5)
		{
			fleet.deployResponse(w.rank,x,y,worldWidth,worldHeight,effects);
			w.responseMs = static_cast<int>(18000/run.risk());
			return;
		}
		w.motherHP = E::Pursuit::MAX_HP;
		if(!GameSettings::reduceFlash()) cinema.introMs = 1500;
		w.x = x+(x < worldWidth/2 ? 480 : -480);
		w.y = y+(y < worldHeight/2 ? 210 : -210);
		w.volley = 2400;
		w.escort = 6000;
		effects.burst(w.x,w.y,42,0xFFD28B);
		radio.react(FlightRadio::WANTED);
		floaters.toast("NAVE-MÃE   /   Derrube a capitânia para limpar a ficha!");
	}
	float dx = x-w.x, dy = y-w.y;
	float distance = fmaxf(1,hypotf(dx,dy));
	float speed = fmaxf(-.08f,fminf(.22f,(distance-310)*.001f));
	w.x += (dx*speed-dy*.06f)*dt/distance;
	w.y += (dy*speed+dx*.06f)*dt/distance;
	w.x = fmaxf(100,fminf(worldWidth-100.f,w.x));
	w.y = fmaxf(65,fminf(worldHeight-65.f,w.y));
	w.volley -= dt;
	w.escort -= dt;
	if(w.volley <= 0)
	{
		for(int a : {-32,-16,0,16,32})
			projectiles.addEnemyShot(w.x,w.y,x,y,.255f,GameSettings::enemyShotDamage(),a);
		w.volley = w.motherHP <= E::Pursuit::MAX_HP/2 ? 2350 : 3400;
	}
	if(w.escort <= 0)
	{
		fleet.launchDrone(w.x-76,w.y,true,run.route,worldWidth,worldHeight,effects);
		fleet.launchDrone(w.x+76,w.y,false,run.route,worldWidth,worldHeight,effects);
		w.escort = 9200;
	}
}

bool StateGame::hitMother(const ProjectileSystem::Bullet &b)
{
	auto &w = run.wanted;
	if(fabsf(b.x-w.x) > 92 || fabsf(b.y-w.y) > 42) return false;
	effects.burst(b.x,b.y,8,0xFEB559);
	w.motherHP = (std::max)(0,w.motherHP-b.damage);
	if(w.motherHP) effects.debris(b.x,b.y,2);
	if(!w.motherHP)
	{
		cinema.introMs = 0;
		bossImpact(w.x,w.y);
		sfx->play(0);
		++destroyedCount;
		score += 1600;
		fuel = fminf(100,fuel+30);
		ship->setShield((std::max)(ship->getShieldTime(),4000));
		++run.upgrades;
		w.defeated = true;
		w.alert = 0;
		w.rank = 1;
		floaters.toast("Ficha limpa!   +1600 pontos   /   +30% tanque   /   módulo +1");
	}
	return true;
}

void StateGame::renderWanted()
{
	const auto &w = run.wanted;
	int x = SCREEN_W-275, y = 78;
	SDLBase::drawRect(x,y,260,52,0x091323);
	int tint = w.rank >= 4 ? 0xFF846F : 0xFFC271;
	for(int i = 0; i < 5; ++i) star(x+142+i*24,y+6,i < w.rank ? tint : 0x435371);
	wantedTitle->render();
	std::string detail = w.name();
	if(w.motherHP) detail += "   "+to_string(w.motherHP)+"/"+to_string(E::Pursuit::MAX_HP);
	if(w.rank > 1) detail += "   +"+to_string(25*(w.rank-1))+"%";
	else detail += "   "+to_string(w.alert)+"/4";
	wantedLabel->setText(detail);
	wantedLabel->setPos(x+10,y+26);
	wantedLabel->render();
	int progress = w.motherHP ? 260*w.motherHP/E::Pursuit::MAX_HP :
	               w.rank == 5 || (w.defeated && w.rank == 4) ? 260 :
	               260*(w.alert-thresholds[w.rank])/(thresholds[w.rank+1]-thresholds[w.rank]);
	SDLBase::drawRect(x,y+49,progress,3,tint);
}

void StateGame::renderPursuit(float cx, float cy)
{
	const auto &w = run.wanted;
	if(w.motherHP <= 0) return;
	int x = static_cast<int>(w.x-cx), y = static_cast<int>(w.y-cy);
	static const char *half[] = {
		"   a      a","  kak    ak"," kbbkk  ask","ksbsskkkssk","sswbbssbsaa",
		"waabbbwbbaa","aabksbbbbkk","ssbkskkkak","bbaak   k"," abk","  k"};
	for(int side : {-1,1})
	{
		SpaceArt::glow(x+side*66,y,SpaceArt::AMBER);
		for(int j = 0; j < 11; ++j)
			for(int i = 0; half[j][i]; ++i)
			{
				char c = half[j][i];
				if(c == ' ' || (i >= 8 && j < 5 && w.motherHP*3 <= E::Pursuit::MAX_HP*(side < 0 ? 2 : 1))) continue;
				int color = c == 'a' ? 0xFA6759 : c == 's' ? 0x95A2CD : c == 'w' ? 0xFFF4C3 :
				            c == 'b' ? 0x48457A : 0x151531;
				SDLBase::drawRect(x+side*i*8-4,y+(j-5)*8-4,8,8,color);
			}
	}
	FlightEffects::scars(x,y,w.motherHP,E::Pursuit::MAX_HP);
	SDLBase::drawRect(x-75,y-56,150,6,0x302249);
	SDLBase::drawRect(x-75,y-56,150*w.motherHP/E::Pursuit::MAX_HP,6,0xFF8367);
	if(w.volley < 800)
	{
		SDLBase::drawCircle(x,y,12+w.volley/20,0xFFB859);
		SDLBase::drawLine(x,y,static_cast<int>(ship->x+ship->w/2-cx),
		                  static_cast<int>(ship->y+ship->h/2-cy),0xFFAC72,12);
	}
}
