#ifndef FLIGHT_RADIO_H
#define FLIGHT_RADIO_H

#include "Audio.h"
#include "Expedition.h"
#include <bitset>

class FlightRadio
{
public:
	enum Cue { LOW_FUEL, LOW_HP, FLYBY, COMBO, FIRST_UFO, CLONE, WARP, REGENT_DOWN, COUNT };
	void start();
	void enter(int sector);
	void react(Cue cue);
	void update(int dt, Expedition::Event event);
	void render(bool above) const;
	bool visible() const;
	void clear();
	void stop();
private:
	enum Voice { BIA, LIA, NILO, IRIS };
	void say(Voice who, const char *line);
	std::unique_ptr<Audio> chime;
	std::unique_ptr<Text> speaker, message;
	std::bitset<COUNT> heard;
	int sector = 0, elapsed = 0, remaining = 0, cooldown = 0, chapter = 0;
	int pendingMs = 0;
	Cue pending = COUNT;
	Voice voice = BIA;
};
#endif
