/*
 * Sprite.cpp
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#include "Sprite.h"

Sprite::Sprite(const std::string &arquivo)
{
	surface = NULL;
	surfaceRotoZoom = NULL;
	clipRect = {};
	angle = 0;
	scaleX = 1;
	scaleY = 1;
	load(arquivo);
}

Sprite::Sprite(SDL_Surface *owned)
	: surface(owned), clipRect{}, surfaceRotoZoom(NULL), angle(0), scaleX(1), scaleY(1)
{
	if (surface != NULL)
	{
		clipRect.w = static_cast<Uint16>(surface->w);
		clipRect.h = static_cast<Uint16>(surface->h);
	}
}

Sprite::~Sprite()
{
	if (surface != NULL)
		SDL_FreeSurface(surface);

	// A surface rotacionada, se houver, tambem pertence ao Sprite.
	if (surfaceRotoZoom != NULL)
		SDL_FreeSurface(surfaceRotoZoom);
	surfaceRotoZoom = NULL;
}

void Sprite::load(const std::string &arquivo)
{
	restore();
	if (surface != NULL)
		SDL_FreeSurface(surface);

	surface = SDLBase::loadImage(arquivo);

	// Asset ausente e fatal: encerra com mensagem clara.
	if (surface == NULL)
	{
		std::cerr << "Sprite::load: asset essencial ausente ou corrompido: '" << arquivo << "'" << std::endl;
		SDLBase::unloadSDL();
		exit(1);
	}

	clipRect.x = 0;
	clipRect.y = 0;
	clipRect.w = static_cast<Uint16>(surface->w);
	clipRect.h = static_cast<Uint16>(surface->h);
}

void Sprite::clip(int x, int y, int w, int h)
{
	// Se o clip nao mudou, nada a fazer (evita recalcular a surfaceRotoZoom
	// desnecessariamente em todo frame - a animacao chama clip() sempre).
	bool mudou = (clipRect.x != x || clipRect.y != y || clipRect.w != w || clipRect.h != h);

	clipRect.x = static_cast<Sint16>(x);
	clipRect.y = static_cast<Sint16>(y);
	clipRect.w = static_cast<Uint16>(w);
	clipRect.h = static_cast<Uint16>(h);

	if (mudou && surfaceRotoZoom)
		rotoZoom(angle, scaleX, scaleY, true);
}

SDL_Rect* Sprite::getClip()
{
	return &clipRect;
}

void Sprite::render(int x, int y)
{
	if (!surface)
		return;

	SDL_Rect dst;
	if (surfaceRotoZoom)
	{
		// A rotação expande o retângulo da surface: ajusta o deslocamento pelo centro.
		Sint16 xOffset = static_cast<Sint16>(clipRect.w / 2 - surfaceRotoZoom->w / 2);
		Sint16 yOffset = static_cast<Sint16>(clipRect.h / 2 - surfaceRotoZoom->h / 2);

		dst.x = static_cast<Sint16>(x + xOffset);
		dst.y = static_cast<Sint16>(y + yOffset);
		dst.w = 0;
		dst.h = 0;

		SDLBase::renderSurface(surfaceRotoZoom, NULL, &dst);
	}
	else
	{
		dst.x = static_cast<Sint16>(x);
		dst.y = static_cast<Sint16>(y);
		dst.w = 0;
		dst.h = 0;

		SDLBase::renderSurface(surface, &clipRect, &dst);
	}
}

int Sprite::getWidth() const
{
	return surface ? surface->w : 0;
}

int Sprite::getHeight() const
{
	return surface ? surface->h : 0;
}

int Sprite::getRenderWidth() const
{
	return surfaceRotoZoom ? surfaceRotoZoom->w : getWidth();
}

int Sprite::getRenderHeight() const
{
	return surfaceRotoZoom ? surfaceRotoZoom->h : getHeight();
}

void Sprite::scale(float factor)
{
	if (surface == NULL || factor <= 0.0f || factor == 1.0f)
		return;

	SDL_Surface *scaled = SDLBase::rotoZoom(surface, 0, factor, factor);
	if (scaled == NULL)
		return;

	SDL_Surface *optimized = scaled->format->Amask != 0
		? SDL_DisplayFormatAlpha(scaled)
		: SDL_DisplayFormat(scaled);
	if (optimized)
	{
		SDL_FreeSurface(scaled);
		scaled = optimized;
	}

	restore();
	SDL_FreeSurface(surface);
	surface = scaled;

	clipRect.x = 0;
	clipRect.y = 0;
	clipRect.w = static_cast<Uint16>(surface->w);
	clipRect.h = static_cast<Uint16>(surface->h);
}

void Sprite::resizeCover(int width, int height)
{
	if (surface == NULL || width <= 0 || height <= 0)
		return;

	if (surface->w == width && surface->h == height)
	{
		clipRect.x = 0;
		clipRect.y = 0;
		clipRect.w = static_cast<Uint16>(width);
		clipRect.h = static_cast<Uint16>(height);
		return;
	}

	float sx = static_cast<float>(width) / surface->w;
	float sy = static_cast<float>(height) / surface->h;
	float factor = sx > sy ? sx : sy;

	SDL_Surface *scaled = SDLBase::rotoZoom(surface, 0, factor, factor);
	if (!scaled)
		return;

	SDL_Surface *optimized = scaled->format->Amask != 0
		? SDL_DisplayFormatAlpha(scaled)
		: SDL_DisplayFormat(scaled);
	if (optimized)
	{
		SDL_FreeSurface(scaled);
		scaled = optimized;
	}

	restore();
	SDL_FreeSurface(surface);
	surface = scaled;

	clipRect.x = static_cast<Sint16>((surface->w - width) / 2);
	clipRect.y = 0;
	clipRect.w = static_cast<Uint16>(width);
	clipRect.h = static_cast<Uint16>(height);
}

void Sprite::restore()
{
	if (surfaceRotoZoom != NULL)
		SDL_FreeSurface(surfaceRotoZoom);
	surfaceRotoZoom = NULL;
	angle = 0;
	scaleX = 1;
	scaleY = 1;
}

void Sprite::rotoZoom(float newAngle, float newScaleX, float newScaleY, bool force)
{
	if (!surface)
		return;

	if (this->angle != newAngle || this->scaleX != newScaleX || this->scaleY != newScaleY || force)
	{
		if (surfaceRotoZoom)
			SDL_FreeSurface(surfaceRotoZoom);

		this->angle = newAngle;
		this->scaleX = newScaleX;
		this->scaleY = newScaleY;

		SDL_Rect newClipRect = clipRect;

		// Se a surface usa recorte, recorta antes de rotacionar/escalar.
		if (clipRect.x != 0 || clipRect.y != 0 || clipRect.w != surface->w || clipRect.h != surface->h)
		{
			SDL_Surface *tempSurface = SDLBase::clip(surface, &newClipRect);
			surfaceRotoZoom = SDLBase::rotoZoom(tempSurface, newAngle, newScaleX, newScaleY);
			SDL_FreeSurface(tempSurface);
		}
		else
			surfaceRotoZoom = SDLBase::rotoZoom(surface, newAngle, newScaleX, newScaleY);
	}
}
