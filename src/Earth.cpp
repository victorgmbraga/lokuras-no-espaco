/*
 * Earth.cpp
 *
 *  Created on: 28/05/2013
 *      Author: Victor
 */

#include "Earth.h"

Earth::Earth(Sprite* sprite, float x, float y, int hp): Planet(sprite, x, y, static_cast<float>(hp))
{
}

void Earth::update(int /*dt*/)
{
}
