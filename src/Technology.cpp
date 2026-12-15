#include "Expedition.h"
#include <algorithm>

using E = Expedition;
using std::string;
using std::to_string;

namespace
{
enum Family { GRAVITY, SPACE, ENGINEERING, ENERGY, INSTABILITY, SUPPLY };
struct Module { const char *name; Family family; const char *detail; };
constexpr Module catalog[] = {
	{"Ímã gravitacional",GRAVITY,"Atrai cristais próximos."},
	{"Motor de dobra",SPACE,"O impulso começa com um salto."},
	{"Clone holográfico",SPACE,"Cria uma isca ao usar impulso."},
	{"Escudo cinético",ENERGY,"Impactos recarregam o impulso."},
	{"Buraco negro portátil",GRAVITY,"O impulso cria um vórtice."},
	{"Reciclagem cósmica",ENGINEERING,"Abates devolvem combustível."},
	{"Motor instável",INSTABILITY,"Perder vida aumenta a velocidade."},
	{"Abdução ampliada",GRAVITY,"Amplia o alcance do feixe."},
	{"Repulsor",GRAVITY,"O impulso dissipa tiros próximos."},
	{"Massa orbital",GRAVITY,"Potencializa pedras lançadas."},
	{"Bolha temporal",SPACE,"Desacelera disparos inimigos."},
	{"Dobra rápida",SPACE,"Reduz a recarga do impulso."},
	{"Casco de fase",SPACE,"Escudo ao usar impulso."},
	{"Engenharia de drones",ENGINEERING,"Um drone permanente dá cobertura."},
	{"Nanorreparo",ENGINEERING,"Abates consertam o casco."},
	{"Radiador",ENGINEERING,"Resfria o feixe mais rápido."},
	{"Propulsão eficiente",ENGINEERING,"Reduz o consumo contínuo."},
	{"Oscilador",ENERGY,"Acelera os disparos da nave."},
	{"Arco de plasma",ENERGY,"O impulso dispara em círculo."},
	{"Reação em cadeia",ENERGY,"Abates liberam uma descarga."},
	{"Ressonância",ENERGY,"Amplifica pulsos de missão."},
	{"Sobrecarga",INSTABILITY,"Cada tiro gasta combustível."},
	{"Turbina voraz",INSTABILITY,"Mais velocidade e mais consumo."},
	{"Tudo ou nada",INSTABILITY,"Mais pontos. Tiros doem mais."},
	{"Reparo imediato",SUPPLY,"Recupere 30 de vida."},
	{"Tanque extra",SUPPLY,"Recupere 40% do tanque."},
	{"Créditos alienígenas",SUPPLY,"Ganhe 500 pontos."}
};
static_assert(sizeof(catalog)/sizeof(*catalog) == E::TECH_COUNT+3,"Catálogo de tecnologia");
}

const E::Recipe E::recipes[] = {
	{MAGNET,WELL,"Singularidade ambulante","Vórtice junto à nave"},
	{CLONE,WARP,"Exército holográfico","Duas cópias disparam"},
	{KINETIC,RECYCLE,"Reator de impacto","Colisões dão escudo e combustível"},
	{UNSTABLE,WARP,"Velocidade proibida","Impulso ativa turbo"},
	{ABDUCTION,ENGINEER,"Frota pirata","Três drones permanentes"}
};

const char *E::techName(int id)
{
	return id >= 0 && id < TECH_COUNT+3 ? catalog[id].name : "";
}

const char *E::family(int id) const
{
	static const char *names[] = {"Gravidade","Dobra espacial","Engenharia","Energia alienígena","Instabilidade","Suprimento"};
	return id >= 0 && id < TECH_COUNT+3 ? names[catalog[id].family] : "";
}

bool E::evolved(Evolution id) const
{
	return sector && level[recipes[id].a] == 3 && level[recipes[id].b] == 3;
}

int E::nextRank(int id) const
{
	if(id < 0 || id >= TECH_COUNT) return 0;
	return (std::min)(3,level[id]+1+(upgrades > 0));
}

const E::Recipe *E::fusionFor(int id) const
{
	if(!sector || nextRank(id) != 3) return nullptr;
	for(const auto &r : recipes)
		if((r.a == id && level[r.b] == 3) || (r.b == id && level[r.a] == 3)) return &r;
	return nullptr;
}

string E::techDetail(int id) const
{
	return id >= 0 && id < TECH_COUNT+3 ? catalog[id].detail : "";
}

string E::techValue(int id) const
{
	int n = nextRank(id);
	switch(id)
	{
		case MAGNET: return "Alcance de "+to_string(180+100*n)+" px";
		case WARP: return "+"+to_string(60+40*n)+" px instantâneos";
		case CLONE: return "Isca por "+to_string(900+250*n+(level[WELL]?400:0))+" ms";
		case KINETIC: return "−"+to_string(15+10*n)+"% de dano em colisões";
		case WELL: return "Alcance de "+to_string(190+70*n)+" px";
		case RECYCLE: return "+"+to_string(2*n+(level[MAGNET]?2:0))+"% por abate";
		case UNSTABLE: return "Até +"+to_string(15+10*n)+"% de velocidade";
		case ABDUCTION: return "+"+to_string(40*n)+" px de alcance";
		case REPULSE: return "Raio de "+to_string(120+65*n)+" px";
		case MASS: return to_string(4+2*n)+" de dano por pedra";
		case CHRONO: return "−"+to_string(10*n)+"% de velocidade";
		case CAPACITOR: return "−"+to_string(300*n)+" ms de recarga";
		case PHASE: return "+"+to_string(250*n)+" ms de proteção";
		case ENGINEER: return "Dispara a cada "+to_string(2200-400*n)+" ms";
		case REPAIR: return "+"+to_string(n)+" de vida por abate";
		case COOLER: return "+"+to_string(n*50)+"% de dissipação";
		case ECONOMY: return "−"+to_string(12*n)+"% de consumo";
		case RAPID: return "Intervalo de "+to_string(220-30*n)+" ms";
		case ARC: return to_string(4+4*n)+" raios por impulso";
		case CHAIN: return to_string(n*3)+" raios por abate";
		case RESONANCE: return "+"+to_string(n)+" de dano por pulso";
		case FURY: return "+"+to_string(n)+" de dano por 0,"+to_string(2*n)+"%";
		case OVERDRIVE: return "+"+to_string(10*n)+"% de voo / +"+to_string(20*n)+"% gasto";
		case RISK: return "+"+to_string(25*n)+"% nos abates / +"+to_string(2*n)+" dano";
		default: return "Uso imediato";
	}
}

void E::draft()
{
	// O sorteio dos modos curtos mantém a sequência original de sete módulos.
	int pool[TECH_COUNT], total = 0;
	int limit = sector ? int(TECH_COUNT) : int(ABDUCTION);
	for(int i = 0; i < limit; ++i)
		if(level[i] < 3) pool[total++] = i;
	for(int slot = 0; slot < 3; ++slot)
	{
		if(!total)
		{
			offer[slot] = TECH_COUNT + slot;
			continue;
		}
		auto roll = technology();
		int pick = roll % total;
		if(sector && slot < 2)
		{
			// Priorize o último módulo e um parceiro. A terceira carta sempre é livre.
			int best = 0, candidates[TECH_COUNT], count = 0;
			for(int j = 0; j < total; ++j)
			{
				int id = pool[j];
				int weight = id == focus ? 5 : 0;
				for(const auto &r : recipes)
				{
					if(id != r.a && id != r.b) continue;
					int other = id == r.a ? r.b : r.a;
					int priority = other == focus ? 4 : level[other] ? 3 : slot == 0 && focus < 0 ? 1 : 0;
					weight = (std::max)(weight,priority);
				}
				if(weight > best)
				{
					best = weight;
					count = 0;
				}
				if(weight == best) candidates[count++] = j;
			}
			pick = candidates[roll%count];
		}
		offer[slot] = pool[pick];
		pool[pick] = pool[--total];
	}
	panel = TECHNOLOGY;
}
