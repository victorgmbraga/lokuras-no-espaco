/*
 * Sprite.cpp
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#include "Sprite.h"

Sprite::Sprite(string arquivo)
{
	surface = NULL;
	surfaceRotoZoom = NULL;
	angle = 0;
	scaleX = 1;
	scaleY = 1;
	load(arquivo);
}

Sprite::Sprite(SDL_Surface *owned): surface(owned), surfaceRotoZoom(NULL), angle(0), scaleX(1), scaleY(1)
{
	clipRect.x = clipRect.y = 0;
	clipRect.w = surface->w;
	clipRect.h = surface->h;
}

Sprite::~Sprite()
{
	if (surface != NULL)
		SDL_FreeSurface(surface);

	// A surface rotacionada, se houver, tambem pertence ao Sprite: sem
	// liberar aqui ela vaza em cada objeto que usou rotoZoom.
	if (surfaceRotoZoom != NULL)
		SDL_FreeSurface(surfaceRotoZoom);
	surfaceRotoZoom = NULL;
}

void Sprite::load(string arquivo)
{
	// Limpa a surface se não vazia
	if (surface != NULL)
		SDL_FreeSurface(surface);

	// Carrega a imagem na surface
	surface = SDLBase::loadImage(arquivo);

	// Asset ausente e fatal: encerra com mensagem clara.
	if (surface == NULL)
	{
		cerr << "Sprite::load: asset essencial ausente ou corrompido: '" << arquivo << "'" << endl;
		SDLBase::unloadSDL();
		exit(1);
	}

	// Define o retângulo de clipping (mostrando a imagem toda)
	clipRect.x = 0;
	clipRect.y = 0;
	clipRect.w = surface->w;
	clipRect.h = surface->h;
}

void Sprite::clip(int x, int y, int w, int h)
{
	// Se o clip nao mudou, nada a fazer (evita recalcular a surfaceRotoZoom
	// desnecessariamente em todo frame - a animacao chama clip() sempre).
	bool mudou = (clipRect.x != x || clipRect.y != y || clipRect.w != w || clipRect.h != h);

	clipRect.x = x;
	clipRect.y = y;
	clipRect.w = w;
	clipRect.h = h;

	// Caso o clip seja alterado e a surfaceRotoZoom não seja nula, devemos
	// recalcular as transformações. Para isso, basta chamar o método rotoZoom
	// com os parâmetros atuais e a variável force == true.
	if (mudou && surfaceRotoZoom)
		rotoZoom(angle, scaleX, scaleY, true);
}

SDL_Rect* Sprite::getClip()
{
	return &clipRect;
}

void Sprite::render(int x, int y)
{
	SDL_Rect dst;

	// Temos 2 surfaces diferentes em
	// cada Sprite, temos que decidir qual mostrar na tela.
	// Para isso, basta checar	se a surfaceRotoZoom existe.
	// Se existir, mostramos ela, senão mostramos a normal.
	if(surfaceRotoZoom)
	{
		// Ao mostrar na tela a surfaceRotoZoom
		// será necessário fazer um ajuste de posição,
		// pois a rotação da imagem não é feita �pelo
		// centro�. Para isso basta calcular a diferença
		// entre o ponto central do cliprect e o ponto
		// central da surfaceRotoZoom e adicionar esse
		// valor à posição na hora de mostrar na tela.
		Sint16 xOffset = clipRect.w/2 - surfaceRotoZoom->w/2;
		Sint16 yOffset = clipRect.h/2 - surfaceRotoZoom->h/2;

		dst.x = x + xOffset;
		dst.y = y + yOffset;
		dst.w = 0;
		dst.h = 0;

		SDLBase::renderSurface(surfaceRotoZoom, NULL, &dst);
	}
	else
	{
		dst.x = x;
		dst.y = y;
		dst.w = 0;
		dst.h = 0;

		SDLBase::renderSurface(surface, &clipRect, &dst);
	}
}

int Sprite::getWidth()
{
	return surface->w;
}

int Sprite::getHeight()
{
	return surface->h;
}

int Sprite::getRenderWidth()
{
	return surfaceRotoZoom ? surfaceRotoZoom->w : surface->w;
}

int Sprite::getRenderHeight()
{
	return surfaceRotoZoom ? surfaceRotoZoom->h : surface->h;
}

void Sprite::scale(float factor)
{
	if (surface == NULL || factor <= 0.0f || factor == 1.0f)
		return;

	// Mesma estrategia do resizeCover: rotozoom e otimizacao da surface.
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

	// A escala vai para a surface em si; nao existe mais versao rotacionada.
	if (surfaceRotoZoom)
	{
		SDL_FreeSurface(surfaceRotoZoom);
		surfaceRotoZoom = NULL;
	}
	angle = 0;
	scaleX = 1;
	scaleY = 1;

	SDL_FreeSurface(surface);
	surface = scaled;

	clipRect.x = 0;
	clipRect.y = 0;
	clipRect.w = surface->w;
	clipRect.h = surface->h;
}

void Sprite::resizeCover(int width, int height)
{
	if (surface == NULL || width <= 0 || height <= 0)
		return;

	// Ja esta exatamente no tamanho pedido: nada a fazer.
	if (surface->w == width && surface->h == height)
	{
		clipRect.x = 0;
		clipRect.y = 0;
		clipRect.w = width;
		clipRect.h = height;
		return;
	}

	// Escala uniformemente para cobrir toda a area, mantendo a proporcao
	// original. O excedente e cortado, ancorado no topo para preservar os
	// planetas desenhados na parte de cima das telas de fundo.
	float scaleX = (float)width / surface->w;
	float scaleY = (float)height / surface->h;
	float scale = scaleX > scaleY ? scaleX : scaleY;

	SDL_Surface *scaled = SDLBase::rotoZoom(surface, 0, scale, scale);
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

	if (surfaceRotoZoom)
	{
		SDL_FreeSurface(surfaceRotoZoom);
		surfaceRotoZoom = NULL;
	}

	SDL_FreeSurface(surface);
	surface = scaled;

	clipRect.x = (surface->w - width) / 2;
	clipRect.y = 0;
	clipRect.w = width;
	clipRect.h = height;
}

void Sprite::restore()
{
	// Deleta a surfaceRotoZoom e encerra o uso de rotacao/zoom no sprite.
	if (surfaceRotoZoom != NULL)
		SDL_FreeSurface(surfaceRotoZoom);
	surfaceRotoZoom = NULL;
	angle = 0;
	scaleX = 1;
	scaleY = 1;
}

void Sprite::rotoZoom(float angle, float scaleX, float scaleY, bool force)
{
	// Checa se é necessário fazer alguma alteração na imagem, ou seja, se angle,
	// scalex ou scaley são diferentes dos atuais. Caso sejam, é necessário
	// rotacionar. Se force == true, a rotação também deve ser feita, independente
	// dos parâmetros passados.
	if(this->angle != angle || this->scaleX != scaleX || this->scaleY != scaleY || force)
	{
		// Libera a surfaceRotoZoom anterior, caso houver.
		if(surfaceRotoZoom)
			SDL_FreeSurface(surfaceRotoZoom);

		// Atribui os parâmetros angulo, scalex e scaley.
		this->angle = angle;
		this->scaleX = scaleX;
		this->scaleY = scaleY;

		// O método blit torna indefinidos os valores de w e h do Rect. Para
		// resolver isso, basta fazer uma cópia do rect e passar essa copia para o
		// método clip.
		SDL_Rect newClipRect = clipRect;

		// Confere se qualquer um dos valores do cliprect foi alterado, ou seja, se a
		// surface usa clip. Caso use, é necessário �clipar� a surface antes de alter�-la.
		if(clipRect.x != 0 || clipRect.y != 0 || clipRect.w != surface->w || clipRect.h != surface->h)
		{
			SDL_Surface *tempSurface = SDLBase::clip(surface, &newClipRect);
			surfaceRotoZoom = SDLBase::rotoZoom(tempSurface, angle, scaleX, scaleY);
			SDL_FreeSurface(tempSurface);
		}
		else
			surfaceRotoZoom = SDLBase::rotoZoom(surface, angle, scaleX, scaleY);
	}
}
