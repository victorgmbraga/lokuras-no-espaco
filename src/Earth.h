/*
 * Earth.h
 *
 *  Created on: 28/05/2013
 *      Author: Victor
 */

#ifndef EARTH_H_
#define EARTH_H_

#include "Planet.h"

class Earth: public Planet
{
	public:
		Earth(Sprite* sprite, float x, float y, int hp = 1);
		void update(int dt) override;
};

#endif /* EARTH_H_ */
