#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

namespace
{
float bound(float v, float radius, int extent)
{
	return fminf(extent-radius, fmaxf(radius,v));
}

// Metade direita de cada silhueta, do eixo central para a asa.
void hull(int x, int y, const char *const *rows, int height, int cell, int accent)
{
	for(int j = 0; j < height; ++j)
		for(int i = 0; rows[j][i]; ++i)
		{
			char pixel = rows[j][i];
			if(pixel == ' ') continue;
			int color = pixel == 'w' ? 0xFFF7DD : pixel == 'a' ? accent :
			            pixel == 's' ? 0x979CC8 : pixel == 'b' ? 0x43436D : 0x10172E;
			for(int side : {-1,1})
				SDLBase::drawRect(x-cell/2+i*cell*side, y-height*cell/2+j*cell,cell,cell,color);
		}
}
}

void StateGame::prepareBoss()
{
	attack = Attack();
	if(run.sector == Expedition::LAST) attack.kind = REGENT;
	else if(run.sector == 2 || run.sector == 4) attack.kind = LANCER;
	else if(run.sector == 3 || run.sector == 5) attack.kind = HIVE;
	run.retreatMs = 0;
}

const char *StateGame::bossName() const
{
	static const char *names[] = {"Batedor","Aríete","Colmeia","Regente"};
	return run.sector ? names[attack.kind] : "";
}

// Retorna true quando a manobra assume o movimento e suspende o tiro comum.
bool StateGame::specialAttack(int dt, float tx, float ty)
{
	if(attack.kind == SCOUT) return false;
	float x = ufo->x + ufo->w/2, y = ufo->y + ufo->h/2;
	bool furious = ufo->hp*2 <= ufo->maxHp;
	if(run.retreatMs > 0)
	{
		attack.dash = attack.warning = 0;
		attack.cooldown = 2200;
		return true;
	}
	if(attack.kind == REGENT && attack.warning == 0 && attack.dash == 0)
	{
		attack.volley -= dt;
		if(attack.volley <= 0)
		{
			// Um intervalo aberto de frente para a nave permite atravessar o anel.
			for(int angle = 36; angle < 360; angle += 36)
				addEnemyShot(x,y,tx,ty,.235f,GameSettings::enemyShotDamage(),angle);
			attack.volley = furious ? 3500 : 5400;
			if(furious) launchDrone(x+62,y,true);
		}
	}
	if(attack.warning > 0)
	{
		attack.warning -= dt;
		if(attack.warning <= 0)
		{
			attack.warning = 0;
			attack.dash = 600;
			effects.burst(x,y,20,0xFF9470);
		}
		return true;
	}
	if(attack.dash > 0)
	{
		int step = (std::min)(dt, attack.dash);
		attack.dash -= step;
		ufo->x = bound(x+attack.dx*step,ufo->w/2,worldWidth)-ufo->w/2;
		ufo->y = bound(y+attack.dy*step,ufo->h/2,worldHeight)-ufo->h/2;
		return true;
	}
	attack.cooldown -= dt;
	if(attack.cooldown > 0) return false;
	if(attack.kind == HIVE)
	{
		launchDrone(x-56,y,true);
		if(furious || run.sector == 5) launchDrone(x+56,y,false);
		attack.cooldown = furious ? 6500 : 9600;
		return false;
	}
	float distance = hypotf(tx-x,ty-y);
	if(distance < 130 || distance > 670) return false;
	// A direcao fica travada no inicio do aviso, mesmo que o alvo mude.
	attack.dx = (tx-x)/distance;
	attack.dy = (ty-y)/distance;
	attack.warning = 1100;
	attack.cooldown = furious ? 3400 : 5200;
	return true;
}

void StateGame::launchDrone(float x, float y, bool gunner)
{
	if(drones.size() >= (run.route == Expedition::SAFE ? 2u : 4u)) return;
	drones.push_back({bound(x,20,worldWidth),bound(y,20,worldHeight),gunner,
	                  gunner ? 2 : 1,gunner ? 1800 : -1,19000});
	effects.burst(x,y,12,gunner ? 0xE688FF : 0xFF984C);
}

void StateGame::updateDrones(int dt)
{
	float sx = ship->x+ship->w/2, sy = ship->y+ship->h/2;
	bool decoy = run.echoMs && run.level[Expedition::CLONE];
	if((run.sector > 1 || run.contract == Hangar::SIEGE) && (patrolTimer -= dt) <= 0)
	{
		// Patrulhas entram pela borda oposta, sem consumir o sorteio do mapa.
		launchDrone(sx < worldWidth/2 ? worldWidth-30 : 30,sy,patrolIndex++%2 == 1);
		patrolTimer = int((run.contract == Hangar::SIEGE ? 7500 : 15000)/run.risk());
	}
	for(auto &d : drones)
	{
		d.life -= dt;
		float dx = (decoy ? echo.x : sx)-d.x, dy = (decoy ? echo.y : sy)-d.y;
		float distance = fmaxf(1,hypotf(dx,dy));
		dx /= distance;
		dy /= distance;
		if(d.gunner)
		{
			float v = fminf(.20f,fmaxf(-.15f,(distance-265)*.002f));
			d.x += (dx*v-dy*.11f)*dt;
			d.y += (dy*v+dx*.11f)*dt;
			d.timer -= dt;
			if(d.timer <= 0 && distance < 520 && lineIsClear(d.x,d.y,d.x+dx*distance,d.y+dy*distance))
			{
				addEnemyShot(d.x,d.y,d.x+dx,d.y+dy,.30f,GameSettings::enemyShotDamage(),0);
				d.timer = int(2600*GameSettings::enemyShotMult());
			}
		}
		else
		{
			if(d.timer < 0 && distance < 120) d.timer = 950;
			if(d.timer < 0)
			{
				d.x += dx*.28f*dt;
				d.y += dy*.28f*dt;
			}
			else if((d.timer -= dt) <= 0)
			{
				effects.burst(d.x,d.y,26,0xFF924E);
				sfx->play(0);
				d.life = 0;
				if(hypotf(sx-d.x,sy-d.y) <= 138 && invulnTime <= 0 && ship->getShieldTime() <= 0)
				{
					int damage = GameSettings::enemyShotDamage();
					damageShip(damage,"Drone de ruptura");
					addFloater("-"+to_string(damage),sx,sy,{255,139,99},false,800);
					invulnTime = 800;
					shakeTime = 160;
				}
			}
		}
		d.x = bound(d.x,20,worldWidth);
		d.y = bound(d.y,20,worldHeight);
	}
	drones.erase(std::remove_if(drones.begin(),drones.end(),
		[](const Drone &d){return d.life <= 0;}),drones.end());
}

bool StateGame::hitDrone(float x, float y)
{
	for(auto it = drones.begin(); it != drones.end(); ++it)
	{
		if(hypotf(it->x-x,it->y-y) > 24) continue;
		effects.burst(it->x,it->y,12,0xFFBD61);
		if(--it->hp == 0)
		{
			addKillScore(it->gunner ? 40 : 20,it->x,it->y);
			spawnDrop(it->x,it->y,35);
			++destroyedCount;
			drones.erase(it);
		}
		return true;
	}
	return false;
}

void StateGame::renderFleet(float cx, float cy)
{
	static const char *gunner[] = {" k  k"," skak","sbbsk","wakba","bbask"," k ak","    k"};
	static const char *seeker[] = {" k  k","kasak","abbbk","wask","abaak","kasak"," k  k"};
	for(auto &d : drones)
	{
		int x = int(d.x-cx), y = int(d.y-cy);
		if(!d.gunner && d.timer > 0)
		{
			SDLBase::drawCircle(x,y,138,0xFF9765);
			SDLBase::drawCircle(x,y,20+118*(950-d.timer)/950,0xFFE082);
		}
		SpaceArt::glow(x,y,d.gunner ? SpaceArt::VIOLET : SpaceArt::AMBER);
		hull(x,y,d.gunner ? gunner : seeker,7,4,d.gunner ? 0xED85FF : 0xFF8549);
	}
	if(!ufo || attack.kind == SCOUT) return;
	int x = int(ufo->x+ufo->w/2-cx), y = int(ufo->y+ufo->h/2-cy);
	if(attack.warning)
	{
		int px = x+600*attack.dx, py = y+600*attack.dy;
		SDLBase::drawLine(x,y,px,py,0xFFA870,8);
		SDLBase::drawCircle(px,py,22,0xFFA870);
		SDLBase::drawCircle(x,y,48+attack.warning/25,0xFFAA76);
	}
	static const char *lancer[] = {
		"        k","   k   ak","kkkbk sak","sbbsssaak","aasbbbbsk","wakkassa",
		"aasbbbbsk","sbbsssaak","kkkbk sak","   k   ak","        k"};
	static const char *hive[] = {
		"kk   kkk","ssk kask","basbsbbak","kbbbsaaak","waasabwsk","akbksaaak",
		"bbbasbbak","aakkbask"," k  kkk","     a",""};
	static const char *regent[] = {
		"a  a    a","ak ak  ak","sasasbsak","aabksaas","bbssbbbsk","wakkawwak",
		"awbbsbbsk","saaaskas","bbakbs ak","ak  s   k","k"};
	bool regentActive = attack.kind == REGENT;
	SpaceArt::glow(x,y,regentActive ? SpaceArt::AMBER : SpaceArt::VIOLET);
	if(regentActive)
	{
		for(int i = 0; i < 6; ++i)
		{
			float angle = i*PI/3 + run.elapsed*.001f;
			int px = x + int(53*cosf(angle)), py = y + int(35*sinf(angle));
			SDLBase::drawRect(px-4,py-4,8,8,0xAE612B);
			SDLBase::drawRect(px-2,py-2,4,4,0xFFF5A6);
		}
	}
	hull(x,y,regentActive ? regent : attack.kind == HIVE ? hive : lancer,11,5,
	     regentActive ? 0xFFCC58 : attack.kind == HIVE ? 0xDC7FFF : 0xFF604E);
	if(regentActive && attack.volley < 1000 && !attack.warning && !attack.dash)
		SDLBase::drawCircle(x,y,42+attack.volley/22,0xFFCC58);
}
