#include "FloatingTextPool.h"

void FloatingTextPool::init()
{
	floaters.clear();
	floaters.reserve(11);
	for(int i = 0; i < 10; ++i)
	{
		Floater f;
		f.text.reset(new Text(UI_FONT, "", 17, 0, {255, 230, 130, 255}, 0, 0));
		floaters.push_back(std::move(f));
	}
	{
		Floater f;
		f.text.reset(new Text(UI_FONT, "", 18, 0, {130, 255, 160, 255}, 0, 0));
		f.big = true;
		floaters.push_back(std::move(f));
	}
}

void FloatingTextPool::clear()
{
	floaters.clear();
}

void FloatingTextPool::deactivateAll()
{
	for(auto &f : floaters)
		f.active = false;
}

void FloatingTextPool::add(const std::string &text, float x, float y, SDL_Color color, bool big, int lifeMs)
{
	int alvo = -1;
	for(size_t i = 0; i < floaters.size(); ++i)
	{
		if(floaters[i].big != big)
			continue;
		if(!floaters[i].active)
		{
			alvo = static_cast<int>(i);
			break;
		}
		if(alvo == -1 || floaters[i].life < floaters[alvo].life)
			alvo = static_cast<int>(i);
	}
	if(alvo == -1)
		return;

	Floater &f = floaters[alvo];
	f.active = true;
	f.text->setText(text);
	f.text->setColor(color);
	f.x = x;
	f.y = y;
	f.life = lifeMs;
	f.total = lifeMs;
}

void FloatingTextPool::toast(const std::string &text)
{
	add(text, SCREEN_W / 2.0f, 85.0f, {120, 240, 255, 255}, true, 1900);
}

bool FloatingTextPool::toastActive() const
{
	return !floaters.empty() && floaters.back().active;
}

void FloatingTextPool::update(int dt)
{
	for(auto &f : floaters)
	{
		if(!f.active)
			continue;

		f.life -= dt;
		if(f.life <= 0)
		{
			f.active = false;
			f.text->setText("");
			continue;
		}

		if(!f.big)
			f.y -= 0.035f * dt;
	}
}

void FloatingTextPool::render(float cameraX, float cameraY, float scale) const
{
	for(const auto &f : floaters)
	{
		if(!f.active)
			continue;

		int sx = static_cast<int>((f.big ? f.x : (f.x - cameraX) * scale) - f.text->getWidth() / 2);
		int sy = static_cast<int>(f.big ? f.y : (f.y - cameraY) * scale);
		if(f.big)
			SDLBase::drawRect(sx - 12, sy - 3,
			                  static_cast<int>(f.text->getWidth()) + 24,
			                  static_cast<int>(f.text->getHeight()) + 6, 0x081627);

		if(sx > SCREEN_W || sy > SCREEN_H || sx + f.text->getWidth() < 0 || sy + f.text->getHeight() < 0)
			continue;

		f.text->setPos(sx, sy);
		f.text->render();
	}
}
