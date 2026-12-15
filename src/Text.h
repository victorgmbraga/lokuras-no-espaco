/*
 * Text.h
 *
 *  Created on: 11/06/2013
 *      Author: Victor
 */

#ifndef TEXT_H_
#define TEXT_H_

#include "SDLBase.h"
#include <string>

constexpr const char *UI_FONT = "ttf/DejaVuSans-Bold.ttf";

class Text
{
	private:
		TTF_Font *font;          // emprestada do cache compartilhado (nao e dona)
		SDL_Surface *textSurface;
		std::string fontFile;
		std::string text;
		int style;
		int ptsize;
		SDL_Color color;
		SDL_Rect srcRect;
		SDL_Rect dstRect;
		void redraw();

		Text(const Text&) = delete;
		Text& operator=(const Text&) = delete;
	public:
		Text(const std::string &fontFile, const std::string &text, int ptsize = 10, int style = 0,
		     SDL_Color color = {0, 0, 0, 255}, int x = 0, int y = 0);
		virtual ~Text();
		static void releaseFontCache();
		void render();
		void setPos(int x, int y);
		void setText(const std::string &text);
		void setText(int number);
		const std::string& getText() const { return text; }
		void setColor(SDL_Color color);
		void setStyle(int style);
		void setSize(int ptsize);
		float getWidth() const;
		float getHeight() const;
};

#endif /* TEXT_H_ */
