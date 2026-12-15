#include "ProjectileSystem.h"
#include "GameSettings.h"
#include "SDLBase.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

void ProjectileSystem::clearSector()
{
	bullets.clear();
	discharges.clear();
	impacts.clear();
}

void ProjectileSystem::resetStats()
{
	enemyShots = 0;
}

// Abates acontecem durante a iteração dos tiros. Só insira a descarga no próximo passo.
void ProjectileSystem::discharge(float x, float y, int count)
{
	for(int i = 0; i < count; ++i)
	{
		float a = i*2*PI/count;
		discharges.emplace_back(x,y,.6f*cosf(a),.6f*sinf(a),650,1,70,false);
	}
}

void ProjectileSystem::releaseDischarges()
{
	bullets.insert(bullets.end(),discharges.begin(),discharges.end());
	discharges.clear();
}

void ProjectileSystem::addPlayerShot(const AccObject &ship)
{
	float angulo = (ship.getRotation() - 90.0f) * PI / 180.0f;
	float dirX = -cosf(angulo);
	float dirY = sinf(angulo);
	float cx = ship.x + ship.w/2;
	float cy = ship.y + ship.h/2;

	Bullet bullet;
	bullet.x = cx + dirX * 58.0f;
	bullet.y = cy + dirY * 58.0f;
	bullet.vx = dirX * 0.95f;
	bullet.vy = dirY * 0.95f;
	bullet.life = 1300;
	bullet.damage = 1;
	bullet.grace = 60;
	bullet.enemy = false;
	bullets.push_back(bullet);
}

void ProjectileSystem::addEnemyShot(float fromX, float fromY, float targetX, float targetY,
                                    float speed, int damage, int spreadDeg)
{
	float ang = atan2f(targetY - fromY, targetX - fromX) + spreadDeg * PI / 180.0f;

	Bullet b;
	b.x = fromX;
	b.y = fromY;
	b.vx = cosf(ang) * speed;
	b.vy = sinf(ang) * speed;
	b.life = 3500;
	b.damage = damage;
	b.grace = 220;
	b.enemy = true;
	bullets.push_back(b);

	++enemyShots;
}

bool ProjectileSystem::hitTest(const Bullet &bullet, const GameObject &object)
{
	const float raio = bullet.rock ? 15.0f : 4.0f;
	return bullet.x + raio >= object.x &&
	       bullet.x - raio <= object.x + object.w &&
	       bullet.y + raio >= object.y &&
	       bullet.y - raio <= object.y + object.h;
}

bool ProjectileSystem::lineIsClear(const TileMap *tileMap, float x0, float y0, float x1, float y1)
{
	if(!tileMap)
		return true;

	float dx = x1 - x0;
	float dy = y1 - y0;
	float dist = sqrtf(dx*dx + dy*dy);
	if(dist < 80.0f)
		return true;

	for(float p = 40.0f; p < dist - 40.0f; p += 14.0f)
	{
		float t = p / dist;
		if(tileMap->solidAt(x0 + dx * t, y0 + dy * t))
			return false;
	}
	return true;
}

void ProjectileSystem::updateImpacts(int dt)
{
	for(auto &impact : impacts)
		impact.life -= dt;
	impacts.erase(std::remove_if(impacts.begin(), impacts.end(),
		[](const Impact &i) { return i.life <= 0; }), impacts.end());
}

bool ProjectileSystem::advanceAndCheckWall(Bullet &b, int dt, const TileMap *tileMap, FlightEffects &effects, int slow)
{
	float travel = b.enemy ? dt*(1-.10f*slow) : dt;
	b.x += b.vx * travel;
	b.y += b.vy * travel;
	b.life -= dt;
	if(b.life <= 0)
		return true;

	if(b.grace > 0)
	{
		b.grace -= dt;
		return false;
	}
	if(tileMap && tileMap->solidAt(b.x, b.y))
	{
		int x = static_cast<int>(b.x / TILE_SIZE) * TILE_SIZE;
		int y = static_cast<int>(b.y / TILE_SIZE) * TILE_SIZE;
		float dx = b.vx > 0 ? b.x - x : x + TILE_SIZE - b.x;
		float dy = b.vy > 0 ? b.y - y : y + TILE_SIZE - b.y;
		if(dx * fabsf(b.vy) <= dy * fabsf(b.vx))
			impacts.push_back({b.vx > 0 ? x : x + TILE_SIZE - 4, y, 4, TILE_SIZE, 180});
		else
			impacts.push_back({x, b.vy > 0 ? y : y + TILE_SIZE - 4, TILE_SIZE, 4, 180});
		effects.burst(b.x, b.y, 9, 0xFFBD52);
		return true;
	}
	return false;
}

void ProjectileSystem::pullEnemyShots(float targetX, float targetY, float range, float step)
{
	for(auto &b : bullets)
	{
		if(!b.enemy) continue;
		float dx = targetX - b.x;
		float dy = targetY - b.y;
		float d = hypotf(dx, dy);
		if(d < 1.0f || d >= range) continue;
		float factor = fminf(1.0f, step / d);
		b.x += dx * factor;
		b.y += dy * factor;
	}
}

bool ProjectileSystem::hasEnemyThreatNear(float x, float y, float radius) const
{
	float r2 = radius * radius;
	for(const auto &b : bullets)
	{
		if(!b.enemy) continue;
		float dx = b.x - x;
		float dy = b.y - y;
		if(dx*dx + dy*dy < r2)
			return true;
	}
	return false;
}

void ProjectileSystem::renderImpacts(float cameraX, float cameraY) const
{
	int color = GameSettings::reduceFlash() ? 0x917859 : 0xFFCE70;
	for(const auto &impact : impacts)
		SDLBase::drawRect(static_cast<int>(impact.x - cameraX),
		                  static_cast<int>(impact.y - cameraY),
		                  impact.w, impact.h, color);
}

void ProjectileSystem::renderBullets(float cameraX, float cameraY) const
{
	for(const auto &b : bullets)
	{
		int bx = static_cast<int>(b.x - cameraX);
		int by = static_cast<int>(b.y - cameraY);
		int tx = static_cast<int>(b.x - b.vx * 18 - cameraX);
		int ty = static_cast<int>(b.y - b.vy * 18 - cameraY);

		if(!GameSettings::reduceFlash())
			SpaceArt::glow(bx, by, b.enemy ? SpaceArt::AMBER : SpaceArt::CYAN);
		if(b.rock)
		{
			SDLBase::drawLine(tx,ty,bx,by,0xFFCA76,1);
			SDLBase::drawCircle(bx,by,15,0xFFCA76);
			SDLBase::drawRect(bx-9,by-9,18,18,0x976E58);
			SDLBase::drawRect(bx-7,by-7,9,6,0xEBCFA4);
		}
		else if(b.enemy)
		{
			SDLBase::drawLine(tx, ty, bx, by, 0xC84A12, 1);
			SDLBase::drawRect(bx - 3, by - 3, 6, 6, 0xFF8A3D);
			SDLBase::drawRect(bx - 1, by - 1, 2, 2, 0xFFFFFF);
		}
		else
		{
			SDLBase::drawLine(tx, ty, bx, by, 0x3FA8FF, 1);
			SDLBase::drawRect(bx - 3, by - 3, 6, 6, 0x7DE1FF);
			SDLBase::drawRect(bx - 1, by - 1, 2, 2, 0xFFFFFF);
		}
	}
}
