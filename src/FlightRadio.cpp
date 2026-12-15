#include "FlightRadio.h"
#include "PlayStats.h"
#include <algorithm>

namespace
{
constexpr int DURATION = 5200;
const int palette[] = {0x62E6FF,0xFFC47C,0xC6A6FF,0x73F6BC};
const char *names[] = {"BIA    /    IA DE BORDO","LIA    /    MECÂNICA","NILO    /    CARTÓGRAFO","ÍRIS    /    TORRE DA TERRA"};
}

void FlightRadio::start()
{
	heard.reset();
	speaker.reset(new Text(UI_FONT,"",13,0,{130,229,255,255}));
	message.reset(new Text(UI_FONT,"",16,0,{235,246,255,255}));
	chime.reset(new Audio("sfx/radio.wav",AUDIOTYPE_SOUND));
}

void FlightRadio::stop()
{
	chime.reset();
	speaker.reset();
	message.reset();
}

void FlightRadio::clear()
{
	if(chime) chime->stop();
	remaining = cooldown = pendingMs = 0;
	pending = COUNT;
}

void FlightRadio::enter(int n)
{
	clear();
	sector = (n >= 0 && n <= Expedition::LAST) ? n : 0;
	elapsed = chapter = 0;
}

void FlightRadio::say(Voice who, const char *line)
{
	if(!speaker || !message || !chime) return;
	voice = who;
	speaker->setText(names[voice]);
	int color = palette[voice];
	SDL_Color ink = {static_cast<Uint8>((color>>16)&0xFF),
	                 static_cast<Uint8>((color>>8)&0xFF),
	                 static_cast<Uint8>(color&0xFF), 255};
	speaker->setColor(ink);
	message->setText(line);
	remaining = DURATION;
	cooldown = sector ? 8400 : 14500;
	chime->play(0);
}

void FlightRadio::react(Cue cue)
{
	if(cue < 0 || cue >= COUNT) return;
	if(!PlayStats::radioOn() || heard[cue] || pending == REGENT_DOWN) return;
	// Uma reacao curta expira se o canal estiver ocupado. A queda do
	// Regente encerra o arco da Jornada e tem prioridade sobre as piadas.
	if(cue == REGENT_DOWN || cue == WANTED)
	{
		clear();
		if(cue == REGENT_DOWN) chapter = 3;
	}
	if(pending != COUNT && pending < cue) return;
	pending = cue;
	pendingMs = 3500;
}

void FlightRadio::update(int dt, Expedition::Event event)
{
	elapsed += dt;
	if(!PlayStats::radioOn()) return;
	remaining = (std::max)(0,remaining-dt);
	cooldown = (std::max)(0,cooldown-dt);
	pendingMs = (std::max)(0,pendingMs-dt);
	if(pendingMs <= 0) pending = COUNT;
	if(cooldown) return;

	// Cada setor tem uma transmissao e uma resposta. A historia nao
	// depende das rotas, do equipamento nem de um sorteio de combate.
	struct Line { Voice who; const char *text; };
	static const Line story[Expedition::LAST + 1][2] = {
		{{BIA,"Três minutos. Prometo não perguntar se já chegamos."},
		 {BIA,"Detectei vida inteligente nas proximidades. Finalmente."}},
		{{BIA,"Achei o sinal da Terra. Está vindo daquele UFO."},
		 {LIA,"Essas peças são nossas. Quem levou o farol de casa?"}},
		{{NILO,"O farol está em movimento. Acabou de ultrapassar a gente."},
		 {BIA,"Pedi passagem. O Aríete entendeu como um desafio."}},
		{{IRIS,"Aqui é a Terra. Se ouvirem minha voz duas vezes, não sigam a segunda."},
		 {NILO,"Ouvi meu nome na estática. A Colmeia está copiando nosso rádio."}},
		{{LIA,"Separei as duas vozes. A verdadeira tem o barulho do mar."},
		 {BIA,"Ouvi uma gaivota. Nunca fiquei tão feliz com um grito."}},
		{{NILO,"O Regente roubou o farol. Está guiando a frota até a Terra."},
		 {LIA,"Achei o farol no centro da estação. Nilo, liga o feixe!"}},
		{{IRIS,"Vejo sua nave daqui. Não deixe os invasores passarem!"},
		 {BIA,"O mar voltou ao rádio. Desta vez, tem gente aplaudindo."}}
	};
	if(pending != WANTED && chapter < 2 && elapsed >= (chapter ? (sector ? 12600 : 24500) : 4200))
	{
		int s = (sector >= 0 && sector <= Expedition::LAST) ? sector : 0;
		const Line &line = story[s][chapter++];
		say(line.who,line.text);
		return;
	}
	if(pending != WANTED && chapter == 2 && elapsed >= 21000 && event >= 0 && event < Expedition::NONE)
	{
		++chapter;
		static const char *replies[] = {
			"Tanque cheio. O posto ficou com o retrovisor de troco.",
			"O passageiro perguntou se falta muito. Já gosto dele.",
			"Chegamos antes de sair. Vou corrigir o diário a lápis.",
			"O planeta ainda está nos seguindo. Você deu comida a ele?",
			"O mercador aceitou combustível. O cartão foi recusado em três galáxias.",
			"O relé cobrou em lataria. Pelo menos ficou mais leve.",
			"Remendaram o casco. A porta do banheiro agora abre pra fora.",
			"A Zefa pediu o triângulo de emergência. Entreguei a constelação inteira.",
			"O comprovante do Pix veio desenhado num guardanapo.",
			"A pista é paga. Os buracos negros são por conta da casa.",
			"O Pluteco atualizou o cadastro. Agora é lua de família.",
			"Já venceu a garantia. A avaliação do vendedor ainda está em órbita.",
			"O manual estava dentro do buraco negro. Que ideia genial."
		};
		static_assert(sizeof(replies)/sizeof(*replies) == Expedition::NONE, "Respostas do rádio");
		say(BIA,replies[event]);
		return;
	}
	if(pending == COUNT) return;
	static const Line reactions[] = {
		{BIA,"Combustível abaixo da reserva. Excelente momento para se perder."},
		{LIA,"Se ouvir um assobio, tape o buraco. Se for o Nilo, peça silêncio."},
		{BIA,"Essa manobra tinha 97% de chance de dar errado. Recalculando."},
		{BIA,"Parabéns. Você conseguiu irritar uma civilização inteira."},
		{LIA,"O módulo encaixou sem adaptador. Isso, sim, é tecnologia alienígena."},
		{BIA,"O clone quer saber se também ganha sucata."},
		{BIA,"A dobra funcionou. Sua bagagem chega no próximo voo."},
		{BIA,"Parabéns. Agora existe um planeta inteiro cujo feriado nacional é a sua captura."},
		{IRIS,"Farol recuperado. Pista acesa. Estamos esperando por vocês."}
	};
	static const Line alternatives[] = {
		{BIA,"Desliguei o ar-condicionado. Aceito outras sugestões."},
		{LIA,"O casco ainda aguenta. O meu café já foi pro espaço."},
		{NILO,"Anotei a curva no mapa. Marquei como acidente geográfico."},
		{BIA,"A frota pediu um minuto de silêncio. Recusei."},
		{BIA,"A garantia cobre abdução. Roubo de peças é por nossa conta."},
		{BIA,"O outro piloto acenou. Achei educado."},
		{BIA,"Chegamos. Minha dignidade ficou na curva."},
		{BIA,"A nave-mãe veio buscar os filhos. Alguém esconde os drones!"},
		{IRIS,"Recebi o sinal do farol. Desta vez, é o nosso."}
	};
	// A variedade usa so bits da semente. Nao avanca o gerador do mapa.
	const Line &line = (PlayStats::runSeed() >> pending) & 1 ? alternatives[pending] : reactions[pending];
	say(line.who,line.text);
	heard.set(pending);
	pending = COUNT;
}

bool FlightRadio::visible() const
{
	return PlayStats::radioOn() && remaining > 0 && speaker && message;
}

void FlightRadio::render(bool above) const
{
	if(!visible()) return;
	int color = palette[voice], y = above ? 122 : SCREEN_H-96;
	int width = (std::max)(540, int(message->getWidth())+112);
	int x = (SCREEN_W-width)/2;
	SDLBase::drawRect(x,y,width,76,0x081529);
	SDLBase::drawRect(x,y,4,76,color);
	SDLBase::drawRect(x+4,y+74,width-4,2,0x254463);
	SDLBase::drawRect(x+4,y+74,(width-4)*remaining/DURATION,2,color);
	bool animate = !GameSettings::reduceFlash();
	// Monitor de bordo em pixel art. A assinatura de cada tripulante
	// continua legivel mesmo com a animacao desativada.
	static const unsigned char portraits[][10] = {
		{0x18,0x18,0x7e,0xff,0x81,0xa5,0x81,0x7e,0x18,0x3c},
		{0x1c,0x3e,0x7f,0xf8,0xbe,0x54,0x7c,0x38,0x7c,0xee},
		{0x78,0xfc,0x7e,0xff,0x42,0x5a,0x7e,0x3c,0x18,0x7e},
		{0x3c,0x7e,0xff,0xc3,0xbd,0xa5,0x81,0x7e,0x3c,0x66}
	};
	SDLBase::drawRect(x+16,y+10,56,54,0x142D46);
	for(int j = 0; j < 10; ++j)
		for(int i = 0; i < 8; ++i)
			if(portraits[voice][j] & (128>>i))
				SDLBase::drawRect(x+28+i*4,y+17+j*4,4,4,color);
	for(int i = 0; i < 12; ++i)
	{
		int h = 3 + (i*7+(animate ? elapsed/110 : 0))%12;
		SDLBase::drawRect(x+width-85+i*5,y+20-h/2,3,h,color);
	}
	speaker->setPos(x+87,y+12);
	message->setPos(x+87,y+38);
	speaker->render();
	message->render();
}
