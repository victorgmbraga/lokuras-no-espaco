#ifndef PILOT_PANEL_H
#define PILOT_PANEL_H

#include "FlightLog.h"
#include <memory>

class PilotPanel
{
	enum Tab { HISTORY, BUILDS, TECH, FOES, GOALS, INVITE, TABS };
	struct Box { SDL_Rect rect; int color; };
	std::vector<Box> boxes;
	std::vector<std::unique_ptr<Text>> labels;
	int tab = HISTORY, cursor = 0;
	std::string digits, warning;
	void label(const std::string &value,int x,int y,int size,int rgb);
	void box(int x,int y,int w,int h,int rgb);
	void refresh();
	void history();
	void collection();
	void challenges();
	void invite();
public:
	bool active = false;
	void open(bool invalid = false);
	void close();
	bool update();
	void render() const;
	bool typing() const { return active && tab == INVITE; }
	static void ranking(bool result);
};

#endif
