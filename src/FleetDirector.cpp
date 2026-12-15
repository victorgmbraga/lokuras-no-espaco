#include "FleetDirector.h"
#include "GameSettings.h"
#include "Hangar.h"
#include "SDLBase.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

namespace
{
float bound(float v, float radius, int extent)
{
	return fminf(extent - radius, fmaxf(radius, v));
}

// Metade direita de cada silhueta, do eixo central para a asa.
void hull(int x, int y, const char *const *rows, int height, int cell, int accent, int damage)
{
	for(int j = 0; j < height; ++j)
		for(int i = 0; rows[j][i]; ++i)
		{
			char pixel = rows[j][i];
			if(pixel == ' ') continue;
			int color = pixel == 'w' ? 0xFFF7DD : pixel == 'a' ? accent :
			            pixel == 's' ? 0x979CC8 : pixel == 'b' ? 0x43436D : 0x10172E;
			for(int side : {-1, 1})
			{
				if(damage >= (side < 0 ? 1 : 2) && i >= (height == 7 ? 3 : 6) && j < height/2) continue;
				SDLBase::drawRect(x - cell/2 + i*cell*side, y - height*cell/2 + j*cell, cell, cell, color);
			}
		}
}
}

void FleetDirector::resetSector()
{
	drones.clear();
	patrolTimer = 7500;
	patrolIndex = 0;
}

void FleetDirector::prepareBoss(Expedition &run)
{
	attack = Attack();
	if(run.sector == Expedition::LAST) attack.kind = REGENT;
	else if(run.sector == 2 || run.sector == 4) attack.kind = LANCER;
	else if(run.sector == 3 || run.sector == 5) attack.kind = HIVE;
	run.retreatMs = 0;
}

const char *FleetDirector::bossName(int sector) const
{
	static const char *names[] = {"Batedor", "Aríete", "Colmeia", "Regente"};
	return sector ? names[attack.kind] : "";
}

int FleetDirector::bossHP(int sector, int wave) const
{
	if(sector)
		return GameSettings::ufoBaseHp()/2 + sector - 1 + (attack.kind == REGENT ? 9 : 0);
	return GameSettings::ufoBaseHp() + (wave - 1) * GameSettings::ufoHpPerWave();
}

bool FleetDirector::specialAttack(int dt, float tx, float ty, FollowerObject &ufo,
                                  const Expedition &run, int worldWidth, int worldHeight,
                                  ProjectileSystem &projectiles, FlightEffects &effects)
{
	if(attack.kind == SCOUT) return false;
	float x = ufo.x + ufo.w/2, y = ufo.y + ufo.h/2;
	bool furious = ufo.hp * 2 <= ufo.maxHp;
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
				projectiles.addEnemyShot(x, y, tx, ty, .235f, GameSettings::enemyShotDamage(), angle);
			attack.volley = furious ? 3500 : 5400;
			if(furious) launchDrone(x + 62, y, true, run.route, worldWidth, worldHeight, effects);
		}
	}
	if(attack.warning > 0)
	{
		attack.warning -= dt;
		if(attack.warning <= 0)
		{
			attack.warning = 0;
			attack.dash = 600;
			effects.burst(x, y, 20, 0xFF9470);
		}
		return true;
	}
	if(attack.dash > 0)
	{
		int step = (std::min)(dt, attack.dash);
		attack.dash -= step;
		ufo.x = bound(x + attack.dx * step, ufo.w/2, worldWidth) - ufo.w/2;
		ufo.y = bound(y + attack.dy * step, ufo.h/2, worldHeight) - ufo.h/2;
		return true;
	}
	attack.cooldown -= dt;
	if(attack.cooldown > 0) return false;
	if(attack.kind == HIVE)
	{
		launchDrone(x - 56, y, true, run.route, worldWidth, worldHeight, effects);
		if(furious || run.sector == 5)
			launchDrone(x + 56, y, false, run.route, worldWidth, worldHeight, effects);
		attack.cooldown = furious ? 6500 : 9600;
		return false;
	}
	float distance = hypotf(tx - x, ty - y);
	if(distance < 130 || distance > 670) return false;
	// A direcao fica travada no inicio do aviso, mesmo que o alvo mude.
	attack.dx = (tx - x) / distance;
	attack.dy = (ty - y) / distance;
	attack.warning = 1100;
	attack.cooldown = furious ? 3400 : 5200;
	return true;
}

void FleetDirector::launchDrone(float x, float y, bool gunner, Expedition::Route route,
                                int worldWidth, int worldHeight, FlightEffects &effects)
{
	if(drones.size() >= (route == Expedition::SAFE ? 2u : 4u)) return;
	drones.push_back({bound(x, 20, worldWidth), bound(y, 20, worldHeight), gunner,
	                  gunner ? 2 : 1, gunner ? 1800 : -1, 19000, PATROL});
	effects.burst(x, y, 12, gunner ? 0xE688FF : 0xFF984C);
}

void FleetDirector::deployResponse(int rank, float sx, float sy, int width, int height, FlightEffects &effects)
{
	// Priorize uma nova resposta sem remover as patrulhas normais.
	drones.erase(std::remove_if(drones.begin(),drones.end(),[](const Drone &d){
		return d.role != PATROL;
	}),drones.end());
	float x = sx < width/2 ? sx+560 : sx-560;
	Role role = rank == 2 ? INTERCEPTOR : rank == 3 ? HUNTER : ELITE;
	int count = role == ELITE ? 3 : 1;
	for(int i = 0; i < count; ++i)
	{
		float y = bound(sy+(i == 0 ? 0 : i == 1 ? -175 : 175),35,height);
		bool ranged = role == HUNTER || (role == ELITE && i != 0);
		drones.push_back({x,y,ranged,role == HUNTER ? 4 : 2,ranged ? 1600+350*i : -1,15500,role});
		effects.burst(x,y,12,0xFF915B);
	}
}

void FleetDirector::updateDrones(int dt, float sx, float sy, bool decoy, float echoX, float echoY,
                                 const Expedition &run, int worldWidth, int worldHeight,
                                 const TileMap *tileMap, ProjectileSystem &projectiles,
                                 FlightEffects &effects,
                                 const std::function<void(float, float)> &onBlast)
{
	if((run.sector > 1 || run.contract == Hangar::SIEGE) && (patrolTimer -= dt) <= 0)
	{
		launchDrone(sx < worldWidth/2 ? worldWidth - 30.0f : 30.0f, sy, patrolIndex++ % 2 == 1,
		            run.route, worldWidth, worldHeight, effects);
		patrolTimer = static_cast<int>((run.contract == Hangar::SIEGE ? 7500 : 15000) / run.risk());
	}
	for(auto &d : drones)
	{
		d.life -= dt;
		float dx = (decoy ? echoX : sx) - d.x;
		float dy = (decoy ? echoY : sy) - d.y;
		float distance = fmaxf(1.0f, hypotf(dx, dy));
		dx /= distance;
		dy /= distance;
		if(d.gunner)
		{
			bool hunter = d.role == HUNTER;
			float v = fminf(hunter ? .32f : .20f, fmaxf(-.15f, (distance - (hunter ? 185 : 265)) * .002f));
			d.x += (dx*v - dy*.11f) * dt;
			d.y += (dy*v + dx*.11f) * dt;
			d.timer -= dt;
			if(d.timer <= 0 && distance < 520 &&
			   ProjectileSystem::lineIsClear(tileMap, d.x, d.y, d.x + dx*distance, d.y + dy*distance))
			{
				projectiles.addEnemyShot(d.x, d.y, d.x + dx, d.y + dy, .30f, GameSettings::enemyShotDamage(), 0);
				if(hunter)
					for(int offset : {-16,16})
						projectiles.addEnemyShot(d.x,d.y,d.x+dx,d.y+dy,.30f,GameSettings::enemyShotDamage(),offset);
				d.timer = static_cast<int>((d.role == PATROL ? 2600 : 1900) * GameSettings::enemyShotMult());
			}
		}
		else
		{
			if(d.timer < 0 && distance < 120) d.timer = 950;
			if(d.timer < 0)
			{
				float speed = d.role == PATROL ? .28f : .43f;
				d.x += dx * speed * dt;
				d.y += dy * speed * dt;
			}
			else if((d.timer -= dt) <= 0)
			{
				effects.burst(d.x, d.y, 26, 0xFF924E);
				d.life = 0;
				onBlast(d.x, d.y);
			}
		}
		d.x = bound(d.x, 20, worldWidth);
		d.y = bound(d.y, 20, worldHeight);
	}
	drones.erase(std::remove_if(drones.begin(), drones.end(),
		[](const Drone &d){ return d.life <= 0; }), drones.end());
}

bool FleetDirector::hitDrone(float x, float y, FlightEffects &effects,
                             const std::function<void(bool gunner, float dx, float dy)> &onKill, int damage)
{
	for(auto it = drones.begin(); it != drones.end(); ++it)
	{
		if(hypotf(it->x - x, it->y - y) > 24) continue;
		effects.burst(it->x, it->y, 12, 0xFFBD61);
		it->hp -= damage;
		effects.debris(it->x,it->y,it->hp <= 0 ? 4 : 2);
		if(it->hp <= 0)
		{
			bool gunner = it->gunner;
			float dx = it->x, dy = it->y;
			drones.erase(it);
			onKill(gunner, dx, dy);
		}
		return true;
	}
	return false;
}

void FleetDirector::pullDrones(float targetX, float targetY, float range, float step)
{
	for(auto &d : drones)
	{
		float dx = targetX - d.x;
		float dy = targetY - d.y;
		float dist = hypotf(dx, dy);
		if(dist < 1.0f || dist >= range) continue;
		float factor = fminf(1.0f, step / dist);
		d.x += dx * factor;
		d.y += dy * factor;
	}
}

bool FleetDirector::hasArmedDroneNear(float sx, float sy, float radius) const
{
	for(const auto &d : drones)
		if(!d.gunner && d.timer > 0 && hypotf(d.x - sx, d.y - sy) < radius)
			return true;
	return false;
}

void FleetDirector::render(float cx, float cy, const FollowerObject *ufo, int elapsed) const
{
	static const char *gunner[] = {" k  k"," skak","sbbsk","wakba","bbask"," k ak","    k"};
	static const char *seeker[] = {" k  k","kasak","abbbk","wask","abaak","kasak"," k  k"};
	for(const auto &d : drones)
	{
		int x = static_cast<int>(d.x - cx), y = static_cast<int>(d.y - cy);
		if(!d.gunner && d.timer > 0)
		{
			SDLBase::drawCircle(x, y, 138, 0xFF9765);
			SDLBase::drawCircle(x, y, 20 + 118 * (950 - d.timer) / 950, 0xFFE082);
		}
		SpaceArt::glow(x, y, d.gunner ? SpaceArt::VIOLET : SpaceArt::AMBER);
		if(d.role == PATROL)
			hull(x, y, d.gunner ? gunner : seeker, 7, 4, d.gunner ? 0xED85FF : 0xFF8549,d.gunner && d.hp == 1 ? 1 : 0);
		else
		{
			static const char *hunter[] = {"    k","ks ak","bsabk","wwask","aabsk","bsak","  k"};
			static const char *dart[] = {"  k  "," k sk","asak","wwbsk","asak"," k sk","  k"};
			int tint = d.role == ELITE ? 0xFF4D82 : d.role == HUNTER ? 0xFFCE58 : 0x74E5FF;
			hull(x,y,d.gunner ? hunter : dart,7,5,tint,(d.role == HUNTER ? 4 : 2)-d.hp);
			for(int i = 0; i < d.hp; ++i) SDLBase::drawRect(x-4*d.hp+8*i,y-27,6,3,tint);
		}
	}
	if(!ufo || attack.kind == SCOUT) return;
	int x = static_cast<int>(ufo->x + ufo->w/2 - cx);
	int y = static_cast<int>(ufo->y + ufo->h/2 - cy);
	if(attack.warning)
	{
		int px = static_cast<int>(x + 600 * attack.dx);
		int py = static_cast<int>(y + 600 * attack.dy);
		SDLBase::drawLine(x, y, px, py, 0xFFA870, 8);
		SDLBase::drawCircle(px, py, 22, 0xFFA870);
		SDLBase::drawCircle(x, y, 48 + attack.warning/25, 0xFFAA76);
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
	SpaceArt::glow(x, y, regentActive ? SpaceArt::AMBER : SpaceArt::VIOLET);
	if(regentActive)
	{
		for(int i = 0; i < 6; ++i)
		{
			float angle = i*PI/3 + elapsed*.001f;
			int px = x + static_cast<int>(53 * cosf(angle));
			int py = y + static_cast<int>(35 * sinf(angle));
			SDLBase::drawRect(px - 4, py - 4, 8, 8, 0xAE612B);
			SDLBase::drawRect(px - 2, py - 2, 4, 4, 0xFFF5A6);
		}
	}
	hull(x, y, regentActive ? regent : attack.kind == HIVE ? hive : lancer, 11, 5,
	     regentActive ? 0xFFCC58 : attack.kind == HIVE ? 0xDC7FFF : 0xFF604E,
	     ufo->hp*3 <= ufo->maxHp ? 2 : ufo->hp*3 <= 2*ufo->maxHp ? 1 : 0);
	if(regentActive && attack.volley < 1000 && !attack.warning && !attack.dash)
		SDLBase::drawCircle(x, y, 42 + attack.volley/22, 0xFFCC58);
}
