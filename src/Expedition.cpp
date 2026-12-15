#include "Expedition.h"
#include "InputManager.h"
#include "SpaceArt.h"
#include "PlayStats.h"
#include <algorithm>

using std::string;
using std::to_string;

const char *Expedition::sectorName(int n)
{
	static const char *names[] = {"", "Cemitério orbital", "Cinturão de asteroides",
		"Nebulosa elétrica", "Campo gravitacional", "Colônia alienígena", "Sistema Solar"};
	return (n >= 0 && n <= LAST) ? names[n] : "";
}

const char *Expedition::briefing(int n)
{
	static const char *tips[] = {"", "Recupere 5 peças. Segure E perto delas ou passe por cima.",
		"Avalanche! Atravesse 4 ondas pela abertura verde.",
		"Localize 3 sinais na névoa. Fique no círculo para sintonizar.",
		"Siga os portais em órbita. Evite o núcleo dos dois poços.",
		"Segure E nos 3 terminais e extraia o farol no centro.",
		"Intercepte 5 invasores com a nave ou o feixe e derrube o Regente."};
	return (n >= 0 && n <= LAST) ? tips[n] : "";
}

const char *Expedition::routeName(Route r)
{
	static const char *names[] = {"Segura", "Desconhecida", "Perigosa", "Partida"};
	int idx = static_cast<int>(r);
	return (idx >= 0 && idx < 4) ? names[idx] : "";
}

const char *Expedition::eventName(Event e)
{
	static const char *names[] = {"Posto clandestino", "Carona alienígena", "Buraco de minhoca",
		"Planeta perseguidor", "Mercador espacial", "Relé orbital", "Docas de resgate",
		"Blitz intergaláctica", "Alienígena do Pix", "Pedágio espacial", "Crise existencial de um planeta",
		"Mercado Livre Interplanetário", "Buraco negro de bolso", ""};
	static_assert(sizeof(names)/sizeof(*names) == NONE+1, "Nomes dos eventos");
	int idx = static_cast<int>(e);
	return (idx >= 0 && idx <= static_cast<int>(NONE)) ? names[idx] : "";
}

void Expedition::begin(unsigned mapSeed)
{
	*this = Expedition();
	seed = mapSeed;
	technology.seed(seed ^ 0x4d45b73u);
	navigation.seed(seed ^ 0x39b14u);
	for(int i = 4; i > 0; --i)
		std::swap(events[i], events[navigation() % (i+1)]);
	if(GameSettings::gameMode() == MODE_JOURNEY)
	{
		const Hangar &profile = PlayStats::hangar();
		hull = profile.active(Hangar::HULL);
		contract = profile.active(Hangar::CONTRACT);
		int starter = profile.active(Hangar::STARTER);
		if(starter)
		{
			level[starter == 1 ? MAGNET : WARP] = 1;
			acquired = 1;
		}
		// Um reencontro garantido para quem explorar todas as rotas desconhecidas.
		// O baralho não consome o gerador das missões.
		if(!GameSettings::daily()) contacts = profile.contacts;
		std::minstd_rand deck(seed ^ 0x3154dfu);
		const Event pairs[][2] = {{BLITZ,TOLL},{PIX,BAZAAR},{CRISIS,POCKET}};
		int pair = deck()%3;
		events[0] = pairs[pair][0];
		events[1] = pairs[pair][1];
		int guest = (pair+1+deck()%2)%3;
		events[2] = pairs[guest][deck()%2];
		int signal = profile.active(Hangar::SIGNAL);
		if(signal) events[3] = signal == 1 ? RELAY : SALVAGE;
		for(int i = 4; i > 0; --i)
			std::swap(events[i],events[deck()%(i+1)]);
		next(START);
	}
}

void Expedition::next(Route choice)
{
	++sector;
	route = choice;
	event = (choice == UNKNOWN && sector >= 2 && static_cast<size_t>(sector - 2) < events.size())
		? events[sector - 2] : NONE;
	elapsed = charge = echoMs = pulseMs = retreatMs = stormClock = 0;
	ready = passenger = false;
	moonBlocks = warrantyMs = vortexMs = 0;
	mission = Mission();
	mission.bonus = sector != 5;
	// Um trajeto pode ser reproduzido mesmo que o combate anterior tenha mudado.
	seed = seed * 1664525u + 1013904223u + 7919u * choice;
	navigation.seed(seed ^ 0x517ca35u);
	panel = event == NONE ? FLIGHT : ENCOUNTER;
}

namespace
{
std::unique_ptr<Text> label(const string &s, int size, int color)
{
	SDL_Color c = {static_cast<Uint8>((color >> 16) & 0xFF),
	               static_cast<Uint8>((color >> 8) & 0xFF),
	               static_cast<Uint8>(color & 0xFF), 255};
	return std::unique_ptr<Text>(new Text(UI_FONT, s, size, 0, c));
}

void center(Text *text, int x, int y)
{
	if (!text) return;
	text->setPos(static_cast<int>(x - text->getWidth()/2), y);
	text->render();
}
}

SDL_Rect ChoicePanel::bounds(int slot) const
{
	SDL_Rect r = {};
	r.x = static_cast<Sint16>(SCREEN_W/2 - count*188 + slot*376 + 8);
	r.y = 232; r.w = 360; r.h = 300;
	return r;
}

void ChoicePanel::card(int i, int iconId, int color, const string &title,
                       const string &subtitle, const string &detail, const string &extra)
{
	Card &c = cards[i];
	c.icon = iconId;
	c.color = color;
	c.affinity.reset();
	c.title = label(title, 21, 0xF1F8FF);
	c.subtitle = label(subtitle, 15, color);
	c.detail = label(detail, 16, 0xD2E0EF);
	c.extra = label(extra, 15, 0xA8BDD8);
}

void ChoicePanel::open(const Expedition &r, int hp, int fuel)
{
	using E = Expedition;
	selected = 0;
	portrait = -1;
	destination = r.panel == E::ROUTE ? r.sector+1 : 0;
	count = r.panel == E::ENCOUNTER ? 2 : 3;
	string title, sub;
	if(r.panel == E::TECHNOLOGY)
	{
		title = "Tecnologia alienígena";
		sub = r.offer[2] < E::TECH_COUNT ? "Instale um módulo até o fim da partida. Escolher de novo aumenta o nível." :
		      "Módulos no nível máximo dão lugar a suprimentos de uso imediato.";
		if(r.sector && r.offer[2] < E::TECH_COUNT)
			sub = "Afinidade indica uma combinação. Leve os dois módulos ao nível 3 para descobrir a evolução.";
		if(r.phaseCores)
			sub = "Núcleo de fase "+to_string(r.phaseCores)+"   /   Impulso dá "+to_string(300+250*r.phaseCores)+" ms de escudo. Escolha um módulo.";
		if(r.upgrades)
			sub = "Níveis extras disponíveis   "+to_string(r.upgrades)+"   /   Aplique um por instalação. Combine módulos de nível 3 para evoluir.";
		for(int i = 0; i < count; ++i)
		{
			int id = r.offer[i], rank = r.nextRank(id);
			string subtitle = rank ? string(r.family(id))+"    /    Nível "+to_string(rank)+" de 3" : "SUPRIMENTO";
			const auto *fusion = r.fusionFor(id);
			bool match = false;
			if(r.sector)
				for(const auto &recipe : E::recipes)
					if((recipe.a == id && r.level[recipe.b]) || (recipe.b == id && r.level[recipe.a]))
						match = true;
			int color = fusion ? 0xFFE775 : i == 0 ? 0x5CE9F8 : i == 1 ? 0xC8A2FF : 0xFFBC6B;
			card(i,id,color,E::techName(id),subtitle,r.techDetail(id),
			     fusion ? string("Fusão • ")+fusion->name : r.techValue(id));
			auto &c = cards[i];
			if(match) c.affinity = label(fusion ? "EVOLUI" : "AFINIDADE",12,0xFFE175);
		}
	}
	else if(r.panel == E::ROUTE)
	{
		title = "Setor " + to_string(r.sector+1) + "   /   " + E::sectorName(r.sector+1);
		sub = E::briefing(r.sector+1);
		card(0, E::KINETIC, 0x69F3B5, "Segura", "BAIXO RISCO", "Menos ameaças e menos itens.", "Repare 20 de vida ao entrar");
		card(1, E::WELL, 0xB9ABFF, "Desconhecida", "SINAL NÃO IDENTIFICADO", "Encontre um evento surpresa.", "Você decide se aceita a proposta");
		card(2, E::UNSTABLE, 0xFF9C70, "Perigosa", "ALTA PRESSÃO", "Mais torres e mais suprimentos.", "Abates valem o dobro de pontos");
	}
	else if(r.hasContact())
	{
		title = E::eventName(r.event);
		sub = r.greeting()+"     /     Vida "+to_string(hp)+"     •     Tanque "+to_string(fuel)+"%";
		meeting(r);
	}
	else
	{
		title = E::eventName(r.event);
		sub = string(E::sectorName(r.sector)) + "    /    Vida " + to_string(hp) + "    /    Combustível " + to_string(fuel) + "%";
		static const char *gain[] = {"Encha o tanque.", "+600 pontos na saída.", "Comece com 35% de carga.",
			"+800 pontos na saída.", "Escolha uma tecnologia extra.", "Comece com 50% de carga.", "Repare até 35 de vida."};
		static const char *cost[] = {"Custa 10 de vida", "Consumo de combustível +40%", "Gaste 25% do tanque",
			"Um planeta seguirá sua nave", "Entregue 30% do tanque", "Custa 15 de vida", "Gaste 20% do tanque"};
		int ev = (r.event >= 0 && r.event < E::BLITZ) ? static_cast<int>(r.event) : 0;
		card(0, E::WARP, 0xFFBF64, "Aceitar", "ACORDO", gain[ev], cost[ev]);
		card(1, E::KINETIC, 0x62E5EE, "Passar direto", "SEM TROCA", "Mantenha seus recursos.", "Siga para o próximo setor");
	}
	heading = label(title, 35, 0xEAF8FF);
	caption = label(sub, 18, 0xA7C7E3);
	help = label(count == 3 ? "1 / 2 / 3     Escolher         Setas + Enter     Confirmar         Clique     Selecionar" :
	                          "1 / 2     Escolher         Setas + Enter     Confirmar         Clique     Selecionar", 16, 0xBED7ED);
}

void ChoicePanel::insufficient()
{
	caption = label("Recursos insuficientes. Escolha outra opção.",18,0xFFB684);
	selected = count-1;
}

int ChoicePanel::input()
{
	InputManager &im = InputManager::getInstance();
	if(im.isKeyDown(SDLK_LEFT)) selected = (selected+count-1)%count;
	if(im.isKeyDown(SDLK_RIGHT)) selected = (selected+1)%count;
	for(int i = 0; i < count; ++i)
	{
		SDL_Rect r = bounds(i);
		if(im.isKeyDown(SDLK_1+i) || im.isJoyDown(i) || (im.isMouseDown(1) && im.isMouseInside(&r)))
			return i;
	}
	return im.isKeyDown(SDLK_RETURN) ? selected : -1;
}

void ChoicePanel::icon(int id, int x, int y, int color, int u)
{
	static const char *pixels[] = {
		"6600666666663c00","08183c7e18306000","18663c183c661800","7e7e7e7e3c180000",
		"3c4299a599423c00","183c420264783000","183c7e5a18182400",
		"3c7e183c66428100","18245a9981422400","3c7e7e7e7e3c0000",
		"7e24181818247e00","247e425a427e2400","183c6642663c1800",
		"42245a7e5a244200","42663c183c664200","18245a185a241800","183c5a42427e1800",
		"0810204010204000","081c387e1c381000","0c12122448483000","18245a5a24180000",
		"102838547c7c3800","183c66183c661800","183c3c7e667e0000",
		"18187e7e18180000","183c7e7e7e3c1800","3c664c18663c0000"
	};
	static_assert(sizeof(pixels)/sizeof(*pixels) == Expedition::TECH_COUNT+3, "Icones de tecnologia");
	if(id < 0 || id >= Expedition::TECH_COUNT+3) return;
	for(int j = 0; j < 8; ++j)
	{
		const char *p = pixels[id] + 2*j;
		auto hex = [](char c){ return c <= '9' ? c-'0' : c-'a'+10; };
		int row = hex(p[0])*16 + hex(p[1]);
		for(int i = 0; i < 8; ++i)
			if(row & (128>>i))
				SDLBase::drawRect(x+(i-4)*u, y+(j-4)*u, u, u, color);
	}
}

void ChoicePanel::render() const
{
	SDLBase::drawOverlay(portrait >= 0 ? 220 : 198);
	if(portrait >= 0) renderPortrait();
	if(destination) SpaceArt::journeyPath(destination,79);
	center(heading.get(),SCREEN_W/2,112);
	center(caption.get(),SCREEN_W/2,172);
	for(int i = 0; i < count; ++i)
	{
		SDL_Rect r = bounds(i);
		const Card &c = cards[i];
		int x = r.x + r.w/2;
		bool active = selected == i;
		SDLBase::drawRect(r.x-2,r.y-2,r.w+4,r.h+4,active ? c.color : 0x29415F);
		SDLBase::drawRect(r.x,r.y,r.w,r.h,active ? 0x112843 : 0x0A192D);
		SDLBase::drawRect(r.x,r.y,r.w,5,c.color);
		for(int tick = 0; tick <= i; ++tick)
			SDLBase::drawRect(r.x+18+tick*8,r.y+18,4,12,c.color);
		SpaceArt::glow(x,r.y+74,i == 0 ? SpaceArt::CYAN : i == 1 ? SpaceArt::VIOLET : SpaceArt::AMBER);
		if(c.affinity) center(c.affinity.get(),x+112,r.y+18);
		icon(c.icon,x,r.y+75,c.color,7);
		center(c.title.get(),x,r.y+119);
		center(c.subtitle.get(),x,r.y+158);
		SDLBase::drawRect(x-112,r.y+196,224,2,0x2B415C);
		center(c.detail.get(),x,r.y+218);
		center(c.extra.get(),x,r.y+253);
	}
	center(help.get(),SCREEN_W/2,580);
}
