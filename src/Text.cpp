/*
 * Text.cpp
 *
 *  Created on: 11/06/2013
 *      Author: Victor
 */

#include "Text.h"
#include <map>
#include <tuple>

namespace
{
using FontKey = std::tuple<std::string, int, int>;
std::map<FontKey, TTF_Font*>& fontCache()
{
	static std::map<FontKey, TTF_Font*> cache;
	return cache;
}

TTF_Font* acquireFont(const std::string &fontFile, int ptsize, int style)
{
	FontKey key(fontFile, ptsize, style);
	auto &cache = fontCache();
	auto it = cache.find(key);
	if (it != cache.end())
		return it->second;

	TTF_Font *opened = TTF_OpenFont(fontFile.c_str(), ptsize);
	if (opened == NULL)
	{
		std::cerr << "Text: fonte '" << fontFile << "' nao encontrada: " << TTF_GetError() << std::endl;
		SDLBase::unloadSDL();
		exit(1);
	}
	TTF_SetFontStyle(opened, style);
	cache[key] = opened;
	return opened;
}
}

void Text::releaseFontCache()
{
	auto &cache = fontCache();
	for (auto &entry : cache)
	{
		if (entry.second != NULL)
			TTF_CloseFont(entry.second);
	}
	cache.clear();
}

Text::Text(const std::string &fontFile, const std::string &text, int ptsize, int style,
           SDL_Color color, int x, int y)
{
	font = NULL;
	textSurface = NULL;

	this->fontFile = fontFile;
	this->ptsize = ptsize > 0 ? ptsize : 10;
	this->color = color;
	this->style = style;

	font = acquireFont(this->fontFile, this->ptsize, this->style);

	this->text = text;
	redraw();

	dstRect.x = static_cast<Sint16>(x);
	dstRect.y = static_cast<Sint16>(y);
	dstRect.w = 0;
	dstRect.h = 0;
}

Text::~Text()
{
	if (textSurface != NULL)
		SDL_FreeSurface(textSurface);
}

// (Re)renderiza a surface do texto com os atributos atuais.
void Text::redraw()
{
	if (textSurface != NULL)
		SDL_FreeSurface(textSurface);
	textSurface = NULL;

	if (!text.empty() && font != NULL)
		textSurface = TTF_RenderUTF8_Blended(font, text.c_str(), color);

	srcRect.x = 0;
	srcRect.y = 0;
	if (textSurface != NULL)
	{
		srcRect.w = static_cast<Uint16>(textSurface->w);
		srcRect.h = static_cast<Uint16>(textSurface->h);
	}
	else
		srcRect.w = srcRect.h = 0;
}

void Text::render()
{
	if (textSurface)
		SDLBase::renderSurface(textSurface, &srcRect, &dstRect);
}

void Text::setPos(int x, int y)
{
	dstRect.x = static_cast<Sint16>(x);
	dstRect.y = static_cast<Sint16>(y);
}

void Text::setText(const std::string &text)
{
	// Texto identico: evita re-renderizar em todo frame.
	if (this->text == text)
		return;

	this->text = text;
	redraw();
}

void Text::setText(int number)
{
	setText(std::to_string(number));
}

void Text::setColor(SDL_Color color)
{
	if (this->color.r == color.r && this->color.g == color.g && this->color.b == color.b)
		return;
	this->color = color;
	redraw();
}

void Text::setStyle(int style)
{
	if (this->style == style)
		return;
	this->style = style;
	font = acquireFont(fontFile, ptsize, style);
	redraw();
}

void Text::setSize(int ptsize)
{
	if (ptsize <= 0 || ptsize == this->ptsize)
		return;

	this->ptsize = ptsize;
	font = acquireFont(fontFile, ptsize, style);
	redraw();
}

float Text::getWidth() const
{
	return textSurface ? static_cast<float>(textSurface->w) : 0.0f;
}

float Text::getHeight() const
{
	return textSurface ? static_cast<float>(textSurface->h) : 0.0f;
}
