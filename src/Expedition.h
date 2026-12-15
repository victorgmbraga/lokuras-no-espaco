#ifndef EXPEDITION_H
#define EXPEDITION_H

#include "Text.h"
#include "GameSettings.h"
#include <array>
#include <memory>
#include <random>
#include <string>

// Tudo aqui pertence a uma unica tentativa, inclusive o sorteio das ofertas.
// Setores sao numerados de 1 a 6. Zero e um dos modos curtos.
struct Expedition
{
	enum Tech {
		MAGNET, WARP, CLONE, KINETIC, WELL, RECYCLE, UNSTABLE,
		ABDUCTION, REPULSE, MASS, CHRONO, CAPACITOR, PHASE, ENGINEER, REPAIR,
		COOLER, ECONOMY, RAPID, ARC, CHAIN, RESONANCE, FURY, OVERDRIVE, RISK, TECH_COUNT
	};
	enum Evolution { SINGULARITY, ARMY, REACTOR, FORBIDDEN, PIRATES, EVOLUTION_COUNT };
	struct Recipe { Tech a, b; const char *name, *effect; };
	static const Recipe recipes[EVOLUTION_COUNT];
	bool evolved(Evolution id) const;
	int nextRank(int id) const;
	const Recipe *fusionFor(int id) const;
	const char *family(int id) const;
	std::string techDetail(int id) const;
	std::string techValue(int id) const;
	enum Route { SAFE, UNKNOWN, DANGER, START };
	enum Event { STATION, HITCHHIKER, WORMHOLE, STALKER, TRADER, RELAY, SALVAGE,
	             BLITZ, PIX, TOLL, CRISIS, BAZAAR, POCKET, NONE };
	enum Panel { FLIGHT, TECHNOLOGY, ROUTE, ENCOUNTER };
	static constexpr int LAST = 6;
	static const char *sectorName(int sector);
	static const char *briefing(int sector);
	static const char *techName(int index);
	static const char *routeName(Route route);
	static const char *eventName(Event event);

	unsigned seed = 0;
	int sector = 0, elapsed = 0, charge = 0;
	int acquired = 0, hull = 0, contract = 0;
	Route route = START;
	Event event = NONE;
	Panel panel = FLIGHT;
	std::array<int,TECH_COUNT> level{};
	std::array<int,3> offer{};
	std::array<Event,5> events{{STATION,HITCHHIKER,WORMHOLE,STALKER,TRADER}};
	std::minstd_rand technology, navigation;
	std::array<int,3> contacts{};
	int scrapTrade = 0, moonBlocks = 0, warrantyMs = 0, vortexMs = 0;
	bool hasContact() const { return event >= BLITZ && event < NONE; }
	int contact() const;
	std::string greeting() const;
	void remember(int slot);
	float targetX = 0, targetY = 0;
	bool ready = false;
	int stormX = 0, stormClock = 0;
	int echoMs = 0, retreatMs = 0, pulseMs = 0;
	float originX = 0, originY = 0, impactX = 0, impactY = 0;
	bool passenger = false;
	int focus = -1, upgrades = 0;
	int phaseCores = 0; // Tecnologia roubada, persiste entre setores.

	struct Mission
	{
		int steps = 0, timer = 0, misses = 0;
		bool bonus = true;
		float startX = 0, startY = 0;
		int goal(int sector) const
		{
			static const int goals[] = {0,5,4,3,6,4,5};
			return sector >= 0 && sector <= LAST ? goals[sector] : 0;
		}
	} mission;

	void begin(unsigned mapSeed);
	void draft();

	struct Pursuit
	{
		int alert = 0, responseMs = 0, rank = 1;
		int motherHP = 0, volley = 0, escort = 0;
		float x = 0, y = 0;
		bool defeated = false;
		static constexpr int MAX_HP = 22;
		const char *name() const;
		bool provoke(int amount);
	} wanted;
	void next(Route choice);
	int required() const { return sector == 1 ? 110000 : 220000; }
	int percent() const { return ready || charge >= required() ? 100 : charge * 100 / required(); }
	float risk() const { return route == SAFE ? .72f : route == DANGER ? 1.26f : 1.f; }
};

// As legendas sao rasterizadas so quando muda a escolha.
class ChoicePanel
{
	struct Card
	{
		std::unique_ptr<Text> title, subtitle, detail, extra, affinity;
		int icon = 0, color = 0;
	};
	std::array<Card,3> cards;
	std::unique_ptr<Text> heading, caption, help;
	int selected = 0, count = 3, destination = 0, portrait = -1;
	void meeting(const Expedition &r);
	void renderPortrait() const;
	void card(int slot, int icon, int color, const std::string &title,
	          const std::string &subtitle, const std::string &detail, const std::string &extra);
	SDL_Rect bounds(int slot) const;
public:
	void open(const Expedition &run, int hp, int fuel);
	void insufficient();
	int input();
	int selectedIndex() const { return selected; }
	void render() const;
	static void icon(int type, int x, int y, int color, int unit);
};

#endif
