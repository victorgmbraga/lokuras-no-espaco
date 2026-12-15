#include "StateGame.h"
#include "SpaceArt.h"
#include <algorithm>
#include <cmath>

using E = Expedition;

int E::contact() const
{
	if(event == BLITZ || event == TOLL) return 0;
	if(event == PIX || event == BAZAAR) return 1;
	return 2;
}

// Índices permanentes por personagem. As duas primeiras respostas são do
// primeiro evento de cada par. No pedágio há uma terceira saída.
void E::remember(int slot)
{
	bool second = event == TOLL || event == BAZAAR || event == POCKET;
	contacts[contact()] = (second ? 3 : 1)+slot;
}

std::string E::greeting() const
{
	static const char *names[] = {"Dona Zefa", "Zig", "Pluteco"};
	static const char *lines[][6] = {
		{"Encosta a nave ali no acostamento da Via Láctea.", "Olha o freguês que renovou o documento!",
		 "Reconheço essa placa até em hiperespaço, fujão.", "Trouxe o recibo do último pedágio?",
		 "Ainda tenho aquele pedaço do seu para-choque.", "Vai furar minha cancela de novo?"},
		{"Confia, pô. Meu CNPJ é de Saturno.", "Meu cliente do Pix! Chegou o comprovante?",
		 "Ainda desconfiando do meu Pix?", "E aí, durou os quinze segundos?",
		 "Aquela promoção acabou. Mas pra você eu invento outra."},
		{"Ser planeta dá um trabalho danado.", "Senti saudade de ser sua lua.",
		 "Você me deixou no vácuo. Literalmente.", "Achou o manual do buraco negro?",
		 "Ainda bem que você não abriu aquele bolso."}
	};
	int id = contact();
	return std::string(names[id])+"   /   "+lines[id][contacts[id]];
}

void ChoicePanel::meeting(const E &r)
{
	portrait = r.contact();
	const int gold = 0xFFCB78, mint = 0x6EF6D5, red = 0xFF9474;
	if(r.event == E::TOLL)
	{
		count = 3;
		card(0,E::KINETIC,mint,"Pagar","PISTA EXPRESSA","Entre com 12 s de escudo.","Custa 15% do tanque");
		card(1,E::REPAIR,gold,"Negociar","TROCA POR LATARIA","Entre com 25% de carga.","Custa 10 de vida");
		card(2,E::WARP,red,"Fugir","SEM PARAR","Passe sem pagar.","+4 de alerta");
		return;
	}
	switch(r.event)
	{
		case E::BLITZ:
			card(0,E::REPAIR,mint,"Regularizar","DOCUMENTO VENCIDO","Repare até 20 de vida.","Custa 15% do tanque");
			card(1,E::WARP,red,"Dar no pé","PLACA ANOTADA","Mantenha seu combustível.","+4 de alerta");
			return;
		case E::PIX:
			card(0,E::RISK,gold,"Mandar 1 sucata","DOBRO OU NADA","50% de chance de receber 2.","Sai do prêmio desta viagem");
			break;
		case E::CRISIS:
			card(0,E::MASS,mint,"Adotar como lua","CANSEI DE SER PLANETA","Bloqueia 3 tiros neste setor.","Custa 10% do tanque");
			break;
		case E::BAZAAR:
			card(0,E::RAPID,gold,"Comprar usado","GARANTIA DE 15 SEGUNDOS","Atire duas vezes mais rápido.","Custa 10% do tanque");
			break;
		case E::POCKET:
			card(0,E::WELL,gold,"Abrir o bolso","VEIO SEM MANUAL","Engole tiros próximos por 8 s.","Custa 5 de vida");
			break;
		default: return;
	}
	card(1,E::WARP,mint,"Passar direto","HOJE NÃO","Mantenha seus recursos.","Siga viagem");
}

void ChoicePanel::renderPortrait() const
{
	// Meia silhueta em pixels, espelhada em torno do centro da transmissão.
	static const char *faces[][10] = {
		{"aaaas ","awaaaa","ssss  ","bbbbbb","aaaaa ","akkkk ","aawka ","aaaa  ","swws  ","sssss "},
		{"    a ","   a  ","aaaa  ","aaaaa ","akkkas","akkwas","aakas ","aaaa  ","kkk   ","assaa "},
		{"aaa   ","asaas ","aaaasa","awkaa ","akkkaa","aaaasa","aaass ","sssss ","saa   ","      "}
	};
	int color = portrait == 0 ? 0xFFB571 : portrait == 1 ? 0x7FF5BD : 0xC29AFF;
	int x = SCREEN_W/2;
	SDLBase::drawRect(x-48,25,96,84,0x263F60);
	SDLBase::drawRect(x-46,27,92,80,0x09172B);
	SpaceArt::glow(x,67,portrait == 0 ? SpaceArt::AMBER : portrait == 1 ? SpaceArt::CYAN : SpaceArt::VIOLET);
	for(int side : {-1,1})
		for(int j = 0; j < 10; ++j)
			for(int i = 0; i < 6; ++i)
			{
				char p = faces[portrait][j][i];
				if(p != ' ') SDLBase::drawRect(x+side*(3+i*6)-3,38+j*6,6,6,
					p == 'a' ? color : p == 'w' ? 0xFFFFFF : p == 's' ? 0x4B608B : 0x141932);
			}
}

bool StateGame::resolveMeeting(int slot)
{
	E::Event event = run.event;
	int gas = 0, hp = 0;
	if(slot == 0)
	{
		if(event == E::BLITZ || event == E::TOLL) gas = 15;
		if(event == E::BAZAAR || event == E::CRISIS) gas = 10;
		if(event == E::POCKET) hp = 5;
	}
	if(event == E::TOLL && slot == 1) hp = 10;
	if(fuel < gas || ship->hp <= hp)
	{
		choices.insufficient();
		return false;
	}
	run.remember(slot);
	run.panel = E::FLIGHT;
	fuel -= gas;
	if(hp) damageShip(hp,E::eventName(event));
	const char *message = E::briefing(run.sector);
	if((event == E::BLITZ && slot == 1) || (event == E::TOLL && slot == 2))
	{
		provoke(4);
		message = "Zefa anotou a placa!   /   Alerta da patrulha";
		run.event = E::NONE;
	}
	else if(event == E::TOLL && slot == 1)
	{
		run.charge = run.required()/4;
		message = "Cancela liberada!   /   +25% de carga";
	}
	else if(slot != 0) run.event = E::NONE;
	else switch(event)
	{
		case E::BLITZ:
			ship->hp = (std::min)(100,ship->hp+20);
			message = "Documento em dia. Zefa desamassou o casco!";
			break;
		case E::PIX:
			// A mesma rota sempre dá o mesmo resultado, inclusive na revanche.
			run.scrapTrade = std::minstd_rand(run.seed ^ 0x504958u)()%2 ? 1 : -1;
			message = run.scrapTrade > 0 ? "Pix recebido!   /   +1 sucata no saldo final" :
			          "Zig sumiu do mapa.   /   -1 sucata no saldo final";
			break;
		case E::TOLL:
			ship->setShield(12000);
			message = "Via expressa   /   12 s de escudo";
			break;
		case E::CRISIS:
			run.moonBlocks = 3;
			message = "Pluteco entrou em órbita!   /   Proteção contra 3 tiros";
			break;
		case E::BAZAAR:
			run.warrantyMs = 15000;
			message = "Cadência dobrada por 15 s. Guarde a nota fiscal!";
			break;
		case E::POCKET:
			run.vortexMs = 8000;
			message = "Vórtice ativo   /   8 s sem tiros por perto";
			break;
		default: break;
	}
	floaters.toast(message);
	return true;
}

void StateGame::renderGift(float cx, float cy)
{
	int x = int(ship->x+ship->w/2-cx), y = int(ship->y+ship->h/2-cy);
	float angle = GameSettings::reduceFlash() ? 0 : run.elapsed*.002f;
	if(run.moonBlocks)
	{
		int px = x+int(79*cosf(angle)), py = y+int(69*sinf(angle));
		SpaceArt::glow(px,py,SpaceArt::VIOLET);
		SDLBase::drawRect(px-10,py-7,20,14,0x8465BE);
		SDLBase::drawRect(px-7,py-10,14,18,0xC29AFF);
		for(int side : {-1,1}) SDLBase::drawRect(px+side*4-2,py-4,4,5,0x1D1738);
	}
	if(run.vortexMs)
		for(int i = 0; i < 36; ++i)
		{
			float a = angle + i*PI/18;
			SDLBase::drawLine(x+int(119*cosf(a)),y+int(119*sinf(a)),
			                  x+int(111*cosf(a+.09f)),y+int(111*sinf(a+.09f)),i%3 ? 0x9C7DD5 : 0xFFE4FF,1);
		}
}
