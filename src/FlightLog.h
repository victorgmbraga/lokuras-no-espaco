#ifndef FLIGHT_LOG_H
#define FLIGHT_LOG_H

#include "Expedition.h"
#include <cstdio>
#include <ctime>
#include <vector>

// O código identifica as condições da largada. Nunca importa um placar.
struct FlightCode
{
	unsigned seed = 0;
	int mode = 0, difficulty = 0;
	bool daily = false;
	std::string str() const;
	bool parse(const std::string &text);
	bool apply() const;
	void setGoal(int value) const;
	int goal() const;
	std::string goalLabel() const;
	static FlightCode current(unsigned seed);
	int modifier() const { return daily ? 1+seed%3 : 0; }
	static const char *rule(int modifier);
};

struct FlightRecord
{
	FlightCode code;
	int points = 0, ms = 0, sector = 0, hull = 0, combo = 0;
	int kills = 0, ufos = 0, shots = 0, dashes = 0, damage = 0, captures = 0;
	int foes = 0;
	bool won = false;
	std::array<int,Expedition::TECH_COUNT> levels{};
};

struct Ghost
{
	struct Point { int ms, x, y, angle; };
	std::string code;
	std::vector<Point> path;
	int interval = 50;
	void sample(int ms, float x, float y, float angle, bool finish = false);
	bool position(int ms, float &x, float &y, float &angle) const;
	void render(int ms, float cx, float cy) const;
};

struct FlightLog
{
	enum Alien { SCOUT, LANCER, HIVE, REGENT, SEEKER, GUNNER, INTERCEPTOR, HUNTER, ELITE, MOTHER, ALIENS };
	int flights = 0, wins = 0, known = 0, aliens = 0, evolutions = 0;
	int week = 0, progress = 0, bonus = 0;
	bool showGhost = true;
	std::vector<FlightRecord> recent, builds;
	std::vector<Ghost> ghosts;
	static int weekKey(time_t now = time(NULL));
	static const char *goal(int week);
	static int target(int week);
	const Ghost *findGhost(const std::string &code) const;
	void finish(const FlightRecord &record, int weekStarted);
	void write(FILE *f) const;
	void readLine(const char *line);
	void validate();
};
#endif
