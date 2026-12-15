#ifndef FLOATING_TEXT_POOL_H
#define FLOATING_TEXT_POOL_H

#include "SDLBase.h"
#include "Text.h"
#include <memory>
#include <string>
#include <vector>

class FloatingTextPool
{
	private:
		struct Floater
		{
			std::unique_ptr<Text> text;
			bool active = false;
			bool big = false;
			float x = 0.0f, y = 0.0f;
			int life = 0;
			int total = 0;
		};
		std::vector<Floater> floaters;

	public:
		void init();
		void clear();
		void deactivateAll();
		void add(const std::string &text, float x, float y, SDL_Color color, bool big, int lifeMs);
		void toast(const std::string &text);
		bool toastActive() const;
		void update(int dt);
		void render(float cameraX, float cameraY, float scale) const;
};

#endif /* FLOATING_TEXT_POOL_H */
