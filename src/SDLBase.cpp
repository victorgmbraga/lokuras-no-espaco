/*
 * SDLBase.cpp
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#include "SDLBase.h"
#include "SpaceArt.h"
#include "Audio.h"
#include "InputManager.h"
#include "Text.h"

namespace
{
SDL_Surface *overlaySurface = NULL;

Uint32 mapColor(SDL_Surface *surface, int rgb)
{
	return SDL_MapRGB(surface->format,
	                  static_cast<Uint8>((rgb >> 16) & 0xFF),
	                  static_cast<Uint8>((rgb >> 8) & 0xFF),
	                  static_cast<Uint8>(rgb & 0xFF));
}
}

SDL_Surface* SDLBase::screen = NULL;
SDL_Surface* SDLBase::display = NULL;
SDL_Surface* SDLBase::world = NULL;
bool SDLBase::fullscreen = false;

void SDLBase::loadSDL()
{
	SDL_Init(SDL_INIT_AUDIO | SDL_INIT_VIDEO | SDL_INIT_TIMER);

	// Joystick/gamepad: opcional, nao impede o jogo de rodar se faltar.
	if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) < 0)
		std::cerr << "SDL: joystick indisponivel: " << SDL_GetError() << std::endl;

	fullscreen = false;
	screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, SDL_SWSURFACE);
	if (!screen)
	{
		std::cerr << "Nao foi possivel criar a janela " << SCREEN_W << "x" << SCREEN_H
		          << ": " << SDL_GetError() << std::endl;
		exit(1);
	}
	SDL_PixelFormat *f = screen->format;
	world = SDL_CreateRGBSurface(SDL_SWSURFACE, WORLD_BUFFER_W, WORLD_BUFFER_H,
	                             f->BitsPerPixel, f->Rmask, f->Gmask, f->Bmask, f->Amask);
	if(!world)
	{
		std::cerr << "SDL: " << SDL_GetError() << std::endl;
		exit(1);
	}
	TTF_Init();
	if(Mix_OpenAudio(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 1024) == 0)
		FlightScore::configureMixer();
	SDL_WM_SetCaption(GAME_NAME, GAME_NAME);
}

void SDLBase::unloadSDL()
{
	InputManager::getInstance().shutdown();
	Text::releaseFontCache();
	SpaceArt::release();
	if (overlaySurface != NULL)
	{
		SDL_FreeSurface(overlaySurface);
		overlaySurface = NULL;
	}
	if (world != NULL)
	{
		SDL_FreeSurface(world);
		world = NULL;
	}
	screen = NULL;
	display = NULL;
	Mix_CloseAudio();
	TTF_Quit();
	SDL_Quit();
}

SDL_Surface* SDLBase::getScreen()
{
	return screen;
}

// O mundo e composto uma vez. O HUD e desenhado direto na tela, sem zoom.
void SDLBase::beginWorld()
{
	display = screen;
	screen = world;
}

void SDLBase::endWorld(int width, int height)
{
	screen = display;
	SDL_Rect view = {};
	view.w = static_cast<Uint16>(width);
	view.h = static_cast<Uint16>(height);
	if(SDL_SoftStretch(world, &view, screen, NULL) < 0)
		SDL_BlitSurface(world, &view, screen, NULL);
}

bool SDLBase::toggleFullscreen()
{
	if (!screen)
		return false;

	// O caminho normal (SDL 1.2 e sdl12-compat) troca o modo da janela sem
	// recriar a surface da tela, preservando as imagens ja carregadas.
	if (SDL_WM_ToggleFullScreen(screen))
	{
		fullscreen = !fullscreen;
		return true;
	}

	// Fallback para drivers que nao implementam WM_ToggleFullScreen.
	bool target = !fullscreen;
	Uint32 flags = SDL_SWSURFACE | (target ? SDL_FULLSCREEN : 0);
	SDL_Surface *newScreen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 32, flags);
	if (!newScreen)
	{
		std::cerr << "Nao foi possivel alternar para "
		          << (target ? "tela cheia" : "janela") << ": " << SDL_GetError() << std::endl;
		return false;
	}

	screen = newScreen;
	fullscreen = target;
	SDL_WM_SetCaption(GAME_NAME, GAME_NAME);
	return true;
}

bool SDLBase::isFullscreen()
{
	return fullscreen;
}

SDL_Surface* SDLBase::loadImage(const std::string &arquivo)
{
	SDL_Surface *surface = IMG_Load(arquivo.c_str());

	// Asset ausente/corrompido e fatal: reporta com clareza em vez de
	// estourar segfault mais adiante.
	if (surface == NULL)
	{
		std::cerr << "SDLBase::loadImage: nao foi possivel carregar '" << arquivo
		          << "': " << IMG_GetError() << std::endl;
		return NULL;
	}

	// Verifica se há transparência na imagem e otimiza para o formato da tela.
	SDL_Surface *surface_aux = (surface->format->Amask != 0)
		? SDL_DisplayFormatAlpha(surface)
		: SDL_DisplayFormat(surface);

	SDL_FreeSurface(surface);
	return surface_aux;
}

void SDLBase::renderSurface(SDL_Surface* surface, SDL_Rect* clip, SDL_Rect* dst)
{
	// surface: superfície de origem; clip: recorte; dst: posição destino na tela.
	if (surface != NULL && screen != NULL)
		SDL_BlitSurface(surface, clip, screen, dst);
}

void SDLBase::atualizarTela()
{
	if (screen != NULL)
		SDL_Flip(screen);
}

void SDLBase::drawLine(int x1, int y1, int x2, int y2, int rgb, int spacing)
{
	if (!screen)
		return;

	Uint32 color = mapColor(screen, rgb);
	int deltax = abs(x2 - x1);
	int deltay = abs(y2 - y1);
	int x = x1;
	int y = y1;
	int xinc1 = (x2 >= x1) ? 1 : -1;
	int xinc2 = xinc1;
	int yinc1 = (y2 >= y1) ? 1 : -1;
	int yinc2 = yinc1;
	int den = 0;
	int num = 0;
	int numadd = 0;
	int numpixels = 0;

	if (deltax >= deltay)
	{
		xinc1 = 0;
		yinc2 = 0;
		den = deltax;
		num = deltax / 2;
		numadd = deltay;
		numpixels = deltax;
	}
	else
	{
		xinc2 = 0;
		yinc1 = 0;
		den = deltay;
		num = deltay / 2;
		numadd = deltax;
		numpixels = deltay;
	}

	for (int curpixel = 1; curpixel <= numpixels; curpixel++)
	{
		if (spacing <= 0 || curpixel % spacing >= spacing / 2)
		{
			SDL_Rect pixel = {static_cast<Sint16>(x), static_cast<Sint16>(y), 1, 1};
			SDL_FillRect(screen, &pixel, color);
		}

		num += numadd;
		if (num >= den)
		{
			num -= den;
			x += xinc1;
			y += yinc1;
		}
		x += xinc2;
		y += yinc2;
	}
}

SDL_Surface* SDLBase::clip(SDL_Surface* original, SDL_Rect* clip)
{
	if (!original || !clip || !screen)
		return NULL;

	SDL_PixelFormat *fmt = original->format;
	bool hasAlpha = fmt->Amask != 0;
	SDL_Surface *new_surface = SDL_CreateRGBSurface(
		SDL_SWSURFACE, clip->w, clip->h, fmt->BitsPerPixel,
		fmt->Rmask, fmt->Gmask, fmt->Bmask, fmt->Amask);
	if (!new_surface)
		return NULL;

	// Copia os canais (inclusive alpha) sem misturar sobre fundo preto.
	if (hasAlpha)
		SDL_SetAlpha(original, 0, SDL_ALPHA_OPAQUE);
	SDL_BlitSurface(original, clip, new_surface, NULL);
	if (hasAlpha)
	{
		SDL_SetAlpha(original, SDL_SRCALPHA, SDL_ALPHA_OPAQUE);
		SDL_SetAlpha(new_surface, SDL_SRCALPHA, SDL_ALPHA_OPAQUE);
	}

	return new_surface;
}

SDL_Surface* SDLBase::rotoZoom(SDL_Surface* surface, float angle, float scalex, float scaley)
{
	if(surface != NULL && scalex > 0 && scaley > 0)
		return rotozoomSurfaceXY(surface, angle, scalex, scaley, 1);
	return NULL;
}

// Circulo por Bresenham (8 octantes), pixel a pixel sobre a tela.
void SDLBase::drawCircle(int cx, int cy, int r, int rgb)
{
	if (r <= 0 || !screen)
		return;

	Uint32 color = mapColor(screen, rgb);
	int x = r;
	int y = 0;
	int err = 1 - r;

	while (x >= y)
	{
		SDL_Rect pixel = {static_cast<Sint16>(cx + x), static_cast<Sint16>(cy + y), 1, 1};
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx + y); pixel.y = static_cast<Sint16>(cy + x);
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx - y); pixel.y = static_cast<Sint16>(cy + x);
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx - x); pixel.y = static_cast<Sint16>(cy + y);
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx - x); pixel.y = static_cast<Sint16>(cy - y);
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx - y); pixel.y = static_cast<Sint16>(cy - x);
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx + y); pixel.y = static_cast<Sint16>(cy - x);
		SDL_FillRect(screen, &pixel, color);
		pixel.x = static_cast<Sint16>(cx + x); pixel.y = static_cast<Sint16>(cy - y);
		SDL_FillRect(screen, &pixel, color);

		y++;
		if (err < 0)
			err += 2 * y + 1;
		else
		{
			x--;
			err += 2 * (y - x) + 1;
		}
	}
}

// Retangulo preto semitransparente cobrindo a tela toda (fade de transicao e
// pausa). O overlay e criado uma unica vez e liberado em unloadSDL().
void SDLBase::drawOverlay(int alpha)
{
	if (alpha <= 0 || !screen)
		return;

	if (overlaySurface == NULL)
	{
		overlaySurface = SDL_CreateRGBSurface(SDL_SWSURFACE | SDL_SRCALPHA,
			SCREEN_W, SCREEN_H, 32, 0, 0, 0, 0);
		if (overlaySurface == NULL)
			return;
		SDL_FillRect(overlaySurface, NULL,
			SDL_MapRGBA(overlaySurface->format, 0, 0, 0, SDL_ALPHA_OPAQUE));
	}

	if (alpha > 255)
		alpha = 255;

	SDL_SetAlpha(overlaySurface, SDL_SRCALPHA | SDL_RLEACCEL, static_cast<Uint8>(alpha));
	SDL_BlitSurface(overlaySurface, NULL, screen, NULL);
}

void SDLBase::drawRect(int x, int y, int w, int h, int rgb)
{
	if (!screen || w <= 0 || h <= 0)
		return;

	SDL_Rect rect;
	rect.x = static_cast<Sint16>(x);
	rect.y = static_cast<Sint16>(y);
	rect.w = static_cast<Uint16>(w);
	rect.h = static_cast<Uint16>(h);

	SDL_FillRect(screen, &rect, mapColor(screen, rgb));
}
