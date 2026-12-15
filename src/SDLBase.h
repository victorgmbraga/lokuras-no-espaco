/*
 * SDLBase.h
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#ifndef SDLBASE_H_
#define SDLBASE_H_

// Constantes em constexpr (em vez de #define) para terem tipo e escopo.
constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;
constexpr int WORLD_BUFFER_W = 1440;
constexpr int WORLD_BUFFER_H = 810;
constexpr const char* GAME_NAME = "Lokuras no Espaço";

#include <iostream>
#include <stdlib.h>
#include <string>

#include <SDL/SDL.h>
#include <SDL/SDL_image.h>
#include <SDL/SDL_rotozoom.h>
#include <SDL/SDL_ttf.h>
#include <SDL/SDL_mixer.h>

class SDLBase
{
	private:
		static SDL_Surface *screen;
		static SDL_Surface *display, *world;
		static bool fullscreen;
	public:
		static void loadSDL();
		static void unloadSDL();
		static SDL_Surface* getScreen();
		static void beginWorld();
		static void endWorld(int width, int height);
		static bool toggleFullscreen();
		static bool isFullscreen();
		static SDL_Surface* loadImage(const std::string &arquivo);
		static void renderSurface(SDL_Surface* surface, SDL_Rect* clip = NULL, SDL_Rect* dst = NULL);
		static void atualizarTela();
		static void drawLine(int x1, int y1, int x2, int y2, int rgb, int spacing);
		static void drawCircle(int cx, int cy, int r, int rgb);
		static void drawOverlay(int alpha);
		static SDL_Surface* clip(SDL_Surface* original, SDL_Rect* clip);
		static SDL_Surface* rotoZoom(SDL_Surface* surface, float angle, float scalex = 1.0f, float scaley = 1.0f);
		static void drawRect(int x, int y, int w, int h, int rgb);
};

#endif /* SDLBASE_H_ */
