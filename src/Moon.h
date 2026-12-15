/*
 * Moon.h
 *
 *  Created on: 28/05/2013
 *      Author: Victor
 */

#ifndef MOON_H_
#define MOON_H_

#define MOON_SPEED 0.0005 // rad/ms

#include "Planet.h"
#include <cmath>

class Moon: public Planet
{
	private:
		float radius;
		float angle;
		Planet* center;
	public:
		Moon(Sprite* sprite, int hp, Planet* center);
		void update(int dt) override;
};

#endif /* MOON_H_ */
