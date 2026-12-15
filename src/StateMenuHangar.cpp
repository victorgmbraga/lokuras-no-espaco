#include "StateMenu.h"
#include "InputManager.h"
#include "SpaceArt.h"
#include <cmath>

using std::string;
using std::to_string;

namespace
{
const char *sections[] = {"Naves","Tecnologia inicial","Pintura e motor","Sinais","Contratos","Diário de bordo"};
struct Entry { const char *name, *line1, *line2; };
const Entry catalog[][3] = {
	{{Hangar::shipName(0),"Equilíbrio entre velocidade e proteção.","Desempenho padrão em todos os modos."},
	 {Hangar::shipName(1),"Motor 18% mais rápido.","Colisões causam 30% mais dano."},
	 {Hangar::shipName(2),"Colisões causam 30% menos dano.","Motor 14% mais lento."}},
	{{"Tanque cheio","Comece com 100% de combustível.","Tecnologias vêm dos UFOs."},
	 {"Ímã gravitacional","Atraia cristais desde a partida.","Nível 1 com 80% de combustível."},
	 {"Motor de dobra","Salte mais 100 px a cada impulso.","Nível 1 com 80% de combustível."}},
	{{"Glacial","Casco branco e jato azul.","Impulso violeta."},
	 {"Solar","Casco de cobre e jato laranja.","Impulso dourado."},
	 {"Aurora","Casco violeta e jato verde.","Impulso rosa."}},
	{{"Frequência local","Encontros e propostas locais.","Escolha a rota desconhecida para ouvi-las."},
	 {"Relé orbital","Troque 15 de vida por 50% da carga.","Substitui um evento da rota desconhecida."},
	 {"Docas de resgate","Gaste 20% do tanque para reparar 35 de vida.","Substitui um evento da rota desconhecida."}},
	{{Hangar::contractName(0),"Perigos e recompensas normais.","Sem condições extras."},
	 {Hangar::contractName(1),"Patrulhas desde o início, no dobro do ritmo.","Ganhe 50% mais sucata na Jornada."},
	 {Hangar::contractName(2),"O motor consome 50% mais combustível.","Ganhe 50% mais sucata na Jornada."}},
	{{"Lia  /  Mecânica","Abri o primeiro disco voador. A placa dizia","‘Peças compatíveis com Hyperion’. Como assim?"},
	 {"Nilo  /  Cartógrafo","A névoa engoliu a rota. Na última transmissão","ouvi meu nome na frequência da Terra."},
	 {"Íris  /  Torre de controle","O Regente caiu. Daqui de baixo deu para ver","seu rastro riscando o céu. Bem-vindos de volta."}}
};
const char *conditions[] = {"Derrube um UFO.","Alcance a Nebulosa elétrica.","Vença a Jornada."};
SDL_Rect tabRect(int i) { SDL_Rect r = {65,0,245,56}; r.y = 163+i*70; return r; }
SDL_Rect rowRect(int i) { SDL_Rect r = {692,0,519,128}; r.y = 163+i*144; return r; }
SDL_Rect closeRect = {1049,610,162,48};
SDL_Rect applyRect = {692,610,337,48};
}

void StateMenu::refreshHangar()
{
	const auto &h = PlayStats::hangar();
	hangarText.clear();
	auto label = [&](const string &value,int x,int y,int size,int rgb) {
		SDL_Color color = {static_cast<Uint8>((rgb>>16)&0xFF),
		                   static_cast<Uint8>((rgb>>8)&0xFF),
		                   static_cast<Uint8>(rgb&0xFF), 255};
		hangarText.emplace_back(new Text(UI_FONT,value,size,0,color,x,y));
	};
	int white = 0xF0F8FF, muted = 0xADC6DD, cyan = 0x66E9FA, gold = 0xFFCA7B;
	label("HANGAR",65,51,36,white);
	label("SUCATA    " + to_string(h.scrap),966,62,21,gold);
	label("Na Jornada, monte sua nave. Nos modos curtos e no desafio diário, só a pintura muda.",67,111,15,muted);
	for(int i = 0; i <= Hangar::LOGS; ++i)
		label(to_string(i+1)+"    "+sections[i],83,tabRect(i).y+17,16,i == section ? cyan : muted);

	int model = section == Hangar::HULL ? cursor : h.equipped[Hangar::HULL];
	int paint = section == Hangar::PAINT ? cursor : h.equipped[Hangar::PAINT];
	hangarShip.reset(new Sprite(SpaceArt::ship(model,paint)));
	hangarShip->rotoZoom(-32,1.68f,1.68f);
	label("PRÉVIA    /    "+string(catalog[0][model].name),355,184,17,cyan);
	label("EQUIPAMENTO DA JORNADA",355,415,14,cyan);
	for(int i = 0; i < Hangar::LOGS; ++i)
		label(catalog[i][h.equipped[i]].name,355+(i%2)*164,450+(i/2)*34,13,white);

	bool logs = section == Hangar::LOGS;
	for(int i = 0; i < 3; ++i)
	{
		auto &e = catalog[section][i];
		int y = rowRect(i).y;
		bool open = h.unlocked(section,i);
		string status = logs ? (open ? "RECEBIDO" : "BLOQUEADO") :
		                !open ? to_string(Hangar::cost(section,i))+" SUCATA" :
		                h.equipped[section] == i ? "EM USO" : "DISPONÍVEL";
		label(e.name,714,y+16,19,white);
		label(status,1076,y+20,13,open ? cyan : gold);
		label(logs && !open ? conditions[i] : e.line1,714,y+55,15,muted);
		if(!logs || open) label(e.line2,714,y+82,15,muted);
	}
	string action;
	if(logs) action = "Registros da tripulação";
	else if(h.equipped[section] == cursor) action = "Equipado";
	else if(h.unlocked(section,cursor)) action = "ENTER    Equipar";
	else
	{
		int cost = Hangar::cost(section,cursor);
		action = h.scrap >= cost ? "ENTER    Comprar por "+to_string(cost)+" e equipar" :
		          "Saldo insuficiente    /    "+to_string(h.scrap)+" de "+to_string(cost);
	}
	label(action,714,624,15,0x081429);
	label("ESC    Voltar",1072,624,16,white);
	label("1 a 6   Categoria       Setas   Navegar       Clique   Selecionar",65,626,15,muted);
}

void StateMenu::updateHangar()
{
	auto &im = InputManager::getInstance();
	bool click = im.isMouseDown(1);
	if(im.isKeyDown(SDLK_ESCAPE) || im.isKeyDown(SDLK_g) || (click && im.isMouseInside(&closeRect)))
	{
		inHangar = false;
		hangarShip.reset();
		hangarText.clear();
		refreshTexts();
		return;
	}
	int oldSection = section, oldCursor = cursor;
	if(im.isKeyDown(SDLK_LEFT)) section = (section+5)%6;
	if(im.isKeyDown(SDLK_RIGHT)) section = (section+1)%6;
	for(int i = 0; i < 6; ++i)
	{
		SDL_Rect tab = tabRect(i);
		if(im.isKeyDown(SDLK_1+i) || (click && im.isMouseInside(&tab))) section = i;
	}
	if(section != oldSection) cursor = section == Hangar::LOGS ? 0 : PlayStats::hangar().equipped[section];
	if(im.isKeyDown(SDLK_UP)) cursor = (cursor+2)%3;
	if(im.isKeyDown(SDLK_DOWN)) cursor = (cursor+1)%3;
	for(int i = 0; i < 3; ++i)
	{
		SDL_Rect r = rowRect(i);
		if(click && im.isMouseInside(&r)) cursor = i;
	}
	bool apply = im.isKeyDown(SDLK_RETURN) || (click && im.isMouseInside(&applyRect));
	if(section != oldSection || cursor != oldCursor) refreshHangar();
	else if(apply && section != Hangar::LOGS && cursor != PlayStats::hangar().equipped[section]
	        && PlayStats::equip(section,cursor)) refreshHangar();
}

void StateMenu::renderHangar()
{
	SDLBase::drawOverlay(160);
	SDLBase::drawRect(40,34,1200,655,0x081429);
	SDLBase::drawRect(40,34,1200,3,0x50D4ED);
	auto panel = [](SDL_Rect r,bool active) {
		bool hover = InputManager::getInstance().isMouseInside(&r);
		SDLBase::drawRect(r.x,r.y,r.w,r.h,active ? 0x143651 : hover ? 0x182E49 : 0x101F38);
		if(active) SDLBase::drawRect(r.x,r.y,4,r.h,0x64E7FB);
	};
	for(int i = 0; i < 6; ++i) panel(tabRect(i),i == section);
	for(int i = 0; i < 3; ++i) panel(rowRect(i),i == cursor);
	SDLBase::drawRect(330,163,342,416,0x0B1B32);
	for(int r : {59,84}) SDLBase::drawCircle(501,306,r,0x1D415C);
	SpaceArt::glow(501,309,SpaceArt::CYAN);
	hangarShip->render(501-hangarShip->getWidth()/2,302-hangarShip->getHeight()/2+int(4*sinf(menuTime*.002f)));
	SDLBase::drawRect(349,398,304,2,0x203954);
	auto &h = PlayStats::hangar();
	bool enabled = section != Hangar::LOGS && cursor != h.equipped[section] &&
	               (h.unlocked(section,cursor) || h.scrap >= Hangar::cost(section,cursor));
	SDLBase::drawRect(692,610,337,48,enabled ? 0x6DE6F4 : 0x7595B5);
	panel(closeRect,false);
	for(auto &t : hangarText) t->render();
}
