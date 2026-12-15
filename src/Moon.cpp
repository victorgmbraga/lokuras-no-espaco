/*
 * Moon.cpp
 *
 *  Created on: 28/05/2013
 *      Author: Victor
 */

#include "Moon.h"

Moon::Moon(Sprite* sprite, int hp, Planet* center):
	Planet(sprite, center ? center->x : 0.0f, center ? center->y : 0.0f, static_cast<float>(hp))
{
	this->center = center;
	angle = 0;
	radius = 200;
}

void Moon::update(int dt)
{
	if (!center || !sprite)
		return;

	angle += static_cast<float>(MOON_SPEED * dt);

	float dx = sinf(angle) * radius;
	float dy = cosf(angle) * radius;

	// A Lua orbita o CENTRO da Terra — e com a escala assada na surface a
	// hitbox tem o tamanho renderizado, entao o centro e x + w/2.
	float centerX = center->x + center->w/2;
	float centerY = center->y + center->h/2;

	float moonW = static_cast<float>(sprite->getRenderWidth());
	float moonH = static_cast<float>(sprite->getRenderHeight());

	// Alinha o centro da Lua ao ponto de orbita.
	x = centerX + dx - moonW/2;
	y = centerY + dy - moonH/2;
}
