#include "PilotPanel.h"
#include "PlayStats.h"
#include "SpaceArt.h"
#include "InputManager.h"
#include <algorithm>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

using std::string;
using std::to_string;
using E = Expedition;

namespace
{
constexpr int white = 0xE9F3FF, muted = 0xAAC5DC, cyan = 0x68EBFF, gold = 0xFFD287;
constexpr int panel = 0x10243D, selected = 0x194367, green = 0x7AEAB3;
const char *tabs[] = {"Voos","Montagens","Tecnologias","Alienígenas","Desafios","Convite"};
struct Alien { const char *name, *ability, *tip, *pixels; };
const Alien aliens[] = {
	{"Batedor","Segue sua nave e pede reforços.","Vire durante a deriva e atire para trás.","00183c7eff7e2400"},
	{"Aríete","Marca a rota antes da investida.","Saia de lado quando vir a linha laranja.","18183c7edb5a2442"},
	{"Colmeia","Lança drones durante a perseguição.","Use o feixe para conseguir um aliado.","425adbff7e3c2442"},
	{"Regente","Cerca a Terra com rajadas em anel.","Procure a abertura entre os disparos.","81a5ff5a7effa542"},
	{"Drone de ruptura","Explode ao se aproximar da nave.","Afaste-se quando o aviso aparecer.","0018423c3c421800"},
	{"Drone atirador","Orbita o alvo enquanto dispara.","Capture-o para ter escolta por 12 s.","42247eff5a3c1800"},
	{"Interceptador","Chega na segunda estrela de alerta.","Guarde o impulso para escapar da explosão.","18183c7eff245a00"},
	{"Caçador de recompensa","Tem mais blindagem e mantém distância.","Uma pedra lançada causa quatro de dano.","4224db7eff662442"},
	{"Esquadrão de elite","Ataca em grupo com quatro estrelas.","Use o clone para dividir a perseguição.","81245a3cff5aa581"},
	{"Nave-mãe","Dispara leques e convoca escoltas.","Derrube a capitânia para limpar a ficha.","81c342ff7effa581"}
};
static_assert(sizeof(aliens)/sizeof(*aliens) == FlightLog::ALIENS,"Enciclopédia");
bool clicked(int x,int y,int w,int h)
{
	auto &im = InputManager::getInstance();
	return im.isMouseDown(1) && im.mousePosX() >= x && im.mousePosX() < x+w &&
	       im.mousePosY() >= y && im.mousePosY() < y+h;
}
int countBits(int mask,int n)
{
	int count = 0;
	for(int i=0;i<n;++i) if(mask & (1<<i)) ++count;
	return count;
}
string formatCode(const string &digits)
{
	string s = "L"+digits.substr(0,3);
	if(digits.size() > 3) s += "-"+digits.substr(3,digits.size() > 6 ? digits.size()-5 : 1);
	if(digits.size() > 4) s += "-"+digits.substr((std::max)(size_t(4),digits.size()-2));
	return s;
}
}

void PilotPanel::label(const string &value,int x,int y,int size,int rgb)
{
	SDL_Color color = {Uint8(rgb>>16),Uint8(rgb>>8),Uint8(rgb),255};
	labels.emplace_back(new Text(UI_FONT,value,size,0,color,x,y));
}

void PilotPanel::box(int x,int y,int w,int h,int rgb)
{
	SDL_Rect rect = {};
	rect.x=x; rect.y=y; rect.w=w; rect.h=h;
	boxes.push_back({rect,rgb});
}

void PilotPanel::open(bool invalid)
{
	active = true;
	tab = invalid ? INVITE : HISTORY;
	cursor = 0;
	digits.clear();
	warning = invalid ? "Convite inválido ou desafio diário encerrado." : "";
	refresh();
}

void PilotPanel::close()
{
	active = false;
	labels.clear();
	boxes.clear();
}

void PilotPanel::refresh()
{
	labels.clear();
	boxes.clear();
	auto &book = PlayStats::logbook();
	box(38,32,1204,656,0x07152B);
	box(38,32,1204,4,cyan);
	label("CADERNETA DE VOO",66,54,30,white);
	label(to_string(book.flights)+" voos     /     "+to_string(book.wins)+" vitórias",645,65,17,green);
	box(1065,51,147,42,panel);
	label("Esc    Voltar",1085,62,16,muted);
	for(int i=0;i<TABS;++i)
	{
		int x = 66+i*192;
		box(x,115,186,47,i == tab ? selected : panel);
		if(i == tab) box(x,159,186,3,cyan);
		label(to_string(i+1)+"   "+tabs[i],x+15,129,16,i == tab ? cyan : muted);
	}
	if(tab <= BUILDS) history();
	else if(tab <= FOES) collection();
	else if(tab == GOALS) challenges();
	else invite();
	if(!warning.empty()) label(warning,tab <= BUILDS ? 476 : 76,582,16,0xFFAB88);
	box(66,624,1146,1,0x294363);
	label(typing() ? "Digite apenas os números     /     Backspace apaga     /     Enter abre o mapa" :
	      "←  →    Seções       /       ↑  ↓    Selecionar       /       V    Fantasma " +
	      string(book.showGhost ? "ligado" : "desligado"),76,644,15,muted);
#ifdef __EMSCRIPTEN__
	label("R    Ranking online",1015,644,15,cyan);
#endif
}

void PilotPanel::history()
{
	const auto &book = PlayStats::logbook();
	auto &list = tab == HISTORY ? book.recent : book.builds;
	label(tab == HISTORY ? "ÚLTIMOS 10 VOOS" : "TOP 5   /   JORNADA",76,190,16,cyan);
	if(list.empty())
	{
		label(tab == HISTORY ? "Conclua um voo para ver suas estatísticas." :
		      "Conclua uma Jornada com pelo menos um módulo instalado.",76,269,22,white);
		return;
	}
	for(size_t i=0;i<list.size();++i)
	{
		const auto &r = list[i];
		int y = 223+int(i)*38;
		box(68,y,360,34,int(i) == cursor ? selected : panel);
		if(int(i) == cursor) box(68,y,4,34,cyan);
		label(to_string(i+1),81,y+8,14,muted);
		label(tab == HISTORY ? GameSettings::modeName(r.code.mode) : Hangar::shipName(r.hull),115,y+8,14,white);
		label(to_string(r.points)+" pts",253,y+8,14,r.won ? green : gold);
	}
	auto &r = list[cursor];
	box(450,186,762,381,0x0C1E36);
	label(string(GameSettings::modeName(r.code.mode))+"   /   "+GameSettings::difficultyName(r.code.difficulty)
	      +(r.code.daily ? "   /   DIÁRIO" : ""),476,206,16,cyan);
	label((r.won ? "Vitória" : "Derrota")+string("     •     ")+PlayStats::raceTime(r.ms)+"     •     "+to_string(r.points)+" pts",476,239,24,white);
	label(string(Hangar::shipName(r.hull))+(r.sector ? "   /   Setor "+to_string(r.sector) : "")+"   /   "+r.code.str(),476,285,16,gold);
	label("Alvos "+to_string(r.kills)+"     UFOs "+to_string(r.ufos)+"     Combo "+to_string(r.combo)+"     Disparos "+to_string(r.shots),476,325,16,white);
	label("Impulsos "+to_string(r.dashes)+"     Capturas "+to_string(r.captures)+"     Dano recebido "+to_string(r.damage),476,356,16,muted);
	int n = 0;
	for(int i=0;i<E::TECH_COUNT;++i) if(r.levels[i]) ++n;
	label("MÓDULOS    /    "+to_string(n),476,399,15,cyan);
	n = 0;
	for(int i=0;i<E::TECH_COUNT;++i) if(r.levels[i])
	{
		label(string(E::techName(i))+"  "+to_string(r.levels[i]),476+(n%3)*242,429+(n/3)*16,12,white);
		++n;
	}
	if(warning.empty()) label("Enter    /    Repetir mapa com o equipamento atual",476,582,16,cyan);
}

void PilotPanel::collection()
{
	const auto &b = PlayStats::logbook();
	bool tech = tab == TECH;
	int mask = tech ? b.known : b.aliens, total = tech ? E::TECH_COUNT : int(FlightLog::ALIENS);
	label(string(tech ? "MÓDULOS INSTALADOS" : "FROTA AVISTADA")+"     "+to_string(countBits(mask,total))+" / "+to_string(total),74,191,16,cyan);
	for(int i=0;i<total;++i)
	{
		int x = 70+(i%6)*101, y = 235+(i/6)*90;
		box(x,y,91,80,i == cursor ? selected : panel);
		if(i == cursor) box(x,y+77,91,3,cyan);
		if(!(mask & (1<<i))) label("?",x+36,y+21,28,muted);
	}
	box(698,185,514,417,0x0D2038);
	bool unlocked = mask & (1<<cursor);
	label((tech ? "TECNOLOGIA   /   " : "ALIENÍGENA   /   ")+to_string(cursor+1),724,210,15,gold);
	if(unlocked)
	{
		label(tech ? E::techName(cursor) : aliens[cursor].name,724,249,23,white);
		label(tech ? E().family(cursor) : aliens[cursor].ability,724,295,15,cyan);
		label(tech ? E().techDetail(cursor) : aliens[cursor].tip,724,325,15,muted);
	}
	else
	{
		label("Sinal desconhecido",724,249,23,white);
		label(tech ? "Instale o módulo e conclua o voo." : "Encontre este inimigo e conclua o voo.",724,295,16,muted);
	}
	if(tech)
	{
		label("EVOLUÇÕES   /   "+to_string(countBits(b.evolutions,E::EVOLUTION_COUNT))+" de 5",724,388,15,gold);
		for(int i=0;i<E::EVOLUTION_COUNT;++i)
			label(b.evolutions & (1<<i) ? E::recipes[i].name : "•  Não descoberta",724,420+i*30,15,b.evolutions & (1<<i) ? green : muted);
	}
	else label("Enfrente as patrulhas e aumente o alerta.",724,438,15,muted);
}

void PilotPanel::challenges()
{
	auto &b = PlayStats::logbook();
	int w = FlightLog::weekKey(), goal = FlightLog::target(w), progress = w == b.week ? b.progress : 0;
	auto day = PlayStats::todayKey();
	box(68,195,556,396,panel);
	box(646,195,566,396,panel);
	label("DESAFIO DIÁRIO     /     "+PlayStats::dateLabel(day),96,224,16,cyan);
	label(GameSettings::modeName(GameSettings::gameMode()),96,269,26,white);
	label(FlightCode::rule(1+atoi(day.c_str())%3),96,325,17,green);
	label("Mesmo mapa para todos até 0h de Brasília.",96,371,16,muted);
	int best = PlayStats::dailyBestToday();
	int time = PlayStats::dailyTimeToday();
	label(GameSettings::gameMode() == MODE_TRAV && time > 0 ? "Melhor tempo    "+PlayStats::raceTime(time) :
	      best < 0 ? "Sem marca hoje" : "Sua marca    "+to_string(best)+" pts",96,414,17,gold);
	box(95,503,475,52,cyan);
	label("Enter    /    Jogar o desafio de hoje",118,517,19,0x072039);
	label("CONTRATO SEMANAL     /     +8 SUCATA",675,224,16,gold);
	label(FlightLog::goal(w),675,269,26,white);
	label("Todos os modos contam. Renova na segunda.",675,325,16,muted);
	box(676,382,488,12,0x203B5C);
	box(676,382,488*progress/goal,12,green);
	label(to_string(progress)+" / "+to_string(goal),676,414,20,green);
	label(progress == goal ? "Recompensa recebida!" : "Recompensa automática ao concluir.",676,510,17,white);
}

void PilotPanel::invite()
{
	label("DESAFIE UM AMIGO",76,202,21,cyan);
	label("Use o código da tela de resultado para jogar o mesmo mapa, modo e dificuldade.",76,249,18,white);
	label("Na Jornada, cada piloto usa seu hangar. O convite diário vale até meia-noite em Brasília.",76,288,16,muted);
	box(76,356,706,86,panel);
	label(formatCode(digits)+"_",105,379,30,gold);
	box(816,356,366,86,cyan);
	label("Enter    /    Jogar",876,382,24,0x081429);
	label("A letra L e os traços são automáticos.",76,475,16,muted);
}

bool PilotPanel::update()
{
	auto &im = InputManager::getInstance();
	if(im.isKeyDown(SDLK_ESCAPE) || im.isKeyDown(SDLK_p) || clicked(1065,51,147,42)) { close(); return false; }
	if(im.isKeyDown(SDLK_r) || clicked(1000,634,211,42)) ranking(false);
	int next = tab;
	if(im.isKeyDown(SDLK_LEFT)) next = (tab+TABS-1)%TABS;
	if(im.isKeyDown(SDLK_RIGHT)) next = (tab+1)%TABS;
	for(int i=0;i<TABS;++i)
		if((!typing() && im.isKeyDown(SDLK_1+i)) || clicked(66+i*192,115,186,47)) next=i;
	if(next != tab) { tab = next; cursor = 0; warning.clear(); refresh(); return false; }
	if(im.isKeyDown(SDLK_v)) { PlayStats::toggleGhost(); refresh(); }
	auto &b = PlayStats::logbook();
	bool enter = im.isKeyDown(SDLK_RETURN);
	if(typing())
	{
		string old = digits;
		for(int i=0;i<10;++i) if(im.isKeyDown(SDLK_0+i) && digits.size()<15) digits += char('0'+i);
		if(im.isKeyDown(SDLK_BACKSPACE) && !digits.empty()) digits.pop_back();
		if(old != digits) { warning.clear(); refresh(); }
		if(enter || clicked(816,356,366,86))
		{
			FlightCode code;
			if(code.parse(formatCode(digits)) && code.apply()) { close(); return true; }
			warning = "Confira os números e a validade do desafio diário.";
			refresh();
		}
		return false;
	}
	if(tab == GOALS)
	{
		if(enter || clicked(95,503,475,52)) { GameSettings::daily() = true; close(); return true; }
		return false;
	}
	const auto &list = tab == HISTORY ? b.recent : b.builds;
	int n = tab == TECH ? int(E::TECH_COUNT) : tab == FOES ? int(FlightLog::ALIENS) : int(list.size());
	if(!n) return false;
	int old = cursor;
	if(im.isKeyDown(SDLK_DOWN)) cursor = (cursor+1)%n;
	if(im.isKeyDown(SDLK_UP)) cursor = (cursor+n-1)%n;
	for(int i=0;i<n;++i)
		if(tab <= BUILDS ? clicked(68,223+i*38,360,34) : clicked(70+(i%6)*101,235+(i/6)*90,91,80)) cursor=i;
	if(cursor != old) { warning.clear(); refresh(); }
	if(tab <= BUILDS && (enter || clicked(465,574,625,40)))
	{
		if(list[cursor].code.apply()) { close(); return true; }
		warning = "Esse desafio diário já terminou.";
		refresh();
	}
	return false;
}

void PilotPanel::render() const
{
	SDLBase::drawOverlay(170);
	for(auto &b : boxes) SDLBase::drawRect(b.rect.x,b.rect.y,b.rect.w,b.rect.h,b.color);
	for(auto &label : labels) label->render();
	const auto &book = PlayStats::logbook();
	if(tab == TECH || tab == FOES)
	{
		int mask = tab == TECH ? book.known : book.aliens;
		for(int i=0;i<(tab == TECH ? int(E::TECH_COUNT) : int(FlightLog::ALIENS));++i)
		{
			if(!(mask & (1<<i))) continue;
			int x = 115+(i%6)*101,y = 274+(i/6)*90;
			if(tab == TECH) ChoicePanel::icon(i,x,y,i == cursor ? gold : cyan,6);
			else
			{
				for(int row=0;row<8;++row)
				{
					int bits = int(strtol(string(aliens[i].pixels+row*2,2).c_str(),nullptr,16));
					for(int col=0;col<8;++col) if(bits & (1<<col))
						SDLBase::drawRect(x-24+col*6,y-24+row*6,6,6,row == 3 ? white : i == cursor ? gold : 0xDC90F9);
				}
			}
		}
	}
}

void PilotPanel::ranking(bool result)
{
#ifdef __EMSCRIPTEN__
	auto &book = PlayStats::logbook();
	bool show = result && !book.recent.empty();
	FlightRecord r;
	if(show) r = book.recent.front();
	else
	{
		unsigned seed = GameSettings::daily() ? unsigned(atoi(PlayStats::todayKey().c_str())) : GameSettings::seed();
		r.code = FlightCode::current(seed);
	}
	string code = r.code.seed ? r.code.str() : "";
	EM_ASM({ Module.lokurasRanking(UTF8ToString($0),$1,$2,$3,$4,$5,$6,$7); },
	       code.c_str(),r.code.mode,r.code.difficulty,int(show),r.points,r.ms,r.sector,int(r.won));
#else
	(void)result;
#endif
}
