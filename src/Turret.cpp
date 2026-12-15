/*
 * Turret.cpp
 *
 *  Created on: 20/10/2026
 *      Author: Victor
 */

#include "Turret.h"
#include <cmath>
#include <utility>

static const float TURRET_PI = 3.14159265f;

Turret::Turret(std::unique_ptr<Sprite> ownedSprite, float x, float y):
	GameObject(x, y, ownedSprite ? static_cast<float>(ownedSprite->getRenderWidth()) : 0.0f,
	           ownedSprite ? static_cast<float>(ownedSprite->getRenderHeight()) : 0.0f),
	sprite(std::move(ownedSprite))
{
	hp = 2;
	cooldown = 1200; // pequena espera para nao atirar no instante em que nasce
	angle = 0;       // cano para cima
}

void Turret::update(int dt)
{
	if(cooldown > 0)
		cooldown -= dt;
}

void Turret::aimAt(float targetX, float targetY)
{
	float cx = x + w / 2;
	float cy = y + h / 2;
	float dx = targetX - cx;
	float dy = targetY - cy;

	angle = 90.0f + atan2f(dy, -dx) * 180.0f / TURRET_PI;
}

void Turret::render(float cameraX, float cameraY)
{
	if(!sprite)
		return;

	sprite->rotoZoom(angle);
	sprite->render(static_cast<int>(x - cameraX), static_cast<int>(y - cameraY));
}
