#ifndef SPACE_ART_H
#define SPACE_ART_H

#include "SDLBase.h"

namespace SpaceArt
{
	// A nebulosa e compartilhada pelas telas e liberada no encerramento da SDL.
	void background(float cameraX, float cameraY, int sector = 0);
	void fog(int x, int y);
	void journeyPath(int sector, int y);
	void arrival(float x, float y, int elapsed);
	enum Light { CYAN, AMBER, VIOLET };
	void glow(int x, int y, Light light);
	void release();
	SDL_Surface *ship(int hull = 0, int paint = 0);
	SDL_Surface *panels();
}

#endif
