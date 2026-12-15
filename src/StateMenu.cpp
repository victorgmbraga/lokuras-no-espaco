/*
 * StateMenu.cpp
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#include "StateMenu.h"
#include "GameSettings.h"
#include "InputManager.h"
#include <cmath>
#include "SpaceArt.h"

namespace
{
SDL_Rect optionRect(int i)
{
	SDL_Rect r = {};
	r.x = 63 + (i%3*199);
	r.y = i < 3 ? 304 : 156;
	r.w = 192;
	r.h = 45;
	return r;
}
SDL_Rect hangarRect = {61, 529, 590, 39};
SDL_Rect startRect = {61, 461, 590, 57};
}

void StateMenu::load(int stack)
{
	// Recordes, contadores e conquistas salvos de partidas anteriores.
	PlayStats::load();

	hangarButton.reset(new Text(UI_FONT,"",16,0,{128,230,254}));
	title = new Text("ttf/SpaceAge.ttf", "LOKURAS NO ESPAÇO", 54, 0, {229, 249, 255}, 53, 50);
	pressEnter = new Text(UI_FONT, "ENTER     /     INICIAR VOO", 20, 0, {7, 23, 47}, 0, 477);
	pressEnter->setPos(356 - pressEnter->getWidth()/2, 477);
	music = new Audio("sfx/stateMenu.ogg", AUDIOTYPE_MUSIC);
	music->play(-1);
	returnState = 0;
	menuTime = 0;

	const char *names[] = {"1    FÁCIL", "2    NORMAL", "3    DIFÍCIL", "4    TRAVESSIA", "5    PONTOS", "6    JORNADA"};
	for(int i = 0; i < 6; ++i)
	{
		SDL_Rect r = optionRect(i);
		options[i] = new Text(UI_FONT, names[i], 18, 0, {255,255,255});
		options[i]->setPos(r.x + (r.w-options[i]->getWidth())/2, r.y+12);
	}
	modeDescText = new Text(UI_FONT, "", 15, 0, {220, 233, 255}, 74, 218);
	hintText = new Text(UI_FONT, "", 14, 0, {133, 189, 224}, 74, 249);
	diffDesc = new Text(UI_FONT, "", 15, 0, {220, 233, 255}, 74, 370);
	recordText = new Text(UI_FONT, "", 15, 0, {255, 213, 136}, 60, 572);
	dailyText = new Text(UI_FONT, "", 14, 0, {183, 206, 235}, 60, 608);
	achTitle = new Text(UI_FONT, "CONQUISTAS", 15, 0, {114,226,255}, 713, 454);
	itemsTitle = new Text(UI_FONT, "CARGA", 15, 0, {114,226,255}, 1018, 454);
	for(int i = 0; i < MENU_ACH_LINHAS; ++i)
		achTexts[i] = new Text(UI_FONT, "", 13, 0, {180, 200, 230}, 713, 487 + i*24);

	// Legenda dos power-ups (coluna direita): forma + cor + efeito.
	// Mesmos marcadores brancos desenhados sobre os cristais no jogo.
	struct Legenda { const char *texto; unsigned char r, g, b; };
	static const Legenda legendas[MENU_LEG_LINHAS] = {
		{"+    Vida +20", 130, 255, 160},
		{"O    Escudo por 6 s", 140, 200, 255},
		{">    Turbo ×1,6", 255, 190, 110},
		{"<>  Combustível +40%", 255, 230, 130}
	};
	for(int i = 0; i < MENU_LEG_LINHAS; ++i)
	{
		legendTexts[i] = new Text(UI_FONT, legendas[i].texto, 14, 0,
			{legendas[i].r, legendas[i].g, legendas[i].b}, 0, 0);
		legendTexts[i]->setPos(1018, 487 + i * 36);
	}

	shownDifficulty = -1; // força o primeiro refresh
	shownMode = -1;
	refreshTexts();
}

void StateMenu::refreshTexts()
{
	int diff = GameSettings::difficulty();
	int mode = GameSettings::gameMode();
	shownDifficulty = diff;
	shownMode = mode;
	const auto &h = PlayStats::hangar();
	previewShip.reset(new Sprite(SpaceArt::ship(h.active(Hangar::HULL),h.active(Hangar::PAINT))));
	previewShip->rotoZoom(-48,1.7f,1.7f);
	hangarButton->setText("G     /     HANGAR         "+std::to_string(h.scrap)+" sucata");
	hangarButton->setPos(356-hangarButton->getWidth()/2,538);

	for(int i = 0; i < 6; ++i)
	{
		bool selected = i == diff || i == mode + 3;
		options[i]->setColor(selected ? SDL_Color{121,237,255} : SDL_Color{148,172,203});
	}
	if(mode == MODE_JOURNEY)
	{
		modeDescText->setText("De volta à Terra   /   Cruze seis setores e escolha suas rotas.");
		hintText->setText("Passe pelas balizas e derrube UFOs para roubar tecnologia.");
	}
	else if(mode == MODE_PTS)
	{
		modeDescText->setText("Sobreviva por 3 minutos. Use a ré para atirar enquanto foge.");
		hintText->setText("9 abates em sequência dão combo ×3. O losango indica combustível.");
	}
	else
	{
		modeDescText->setText("Cruze um portal e chegue à Terra. Escolha o atalho ou o escudo.");
		hintText->setText("Ouro em até 5,50 s sem dano. Prata em até 9 s ou sem dano.");
	}
	if(mode == MODE_JOURNEY)
		diffDesc->setText("O risco varia por setor. Pressione Esc para ver seus módulos.");
	else if(diff == DIF_FACIL)
		diffDesc->setText("UFO lento, 2 torres, tiros fracos e mais combustível.");
	else if(diff == DIF_DIFICIL)
		diffDesc->setText("UFO rápido, 6 torres, tiros fortes e menos combustível.");
	else
		diffDesc->setText("4 torres, dano e consumo de combustível padrão.");

	int best = PlayStats::bestScoreM(mode, diff);
	std::string record = best >= 0 ? "Recorde   " + std::to_string(best) + " pts"
	                               : "Sem recorde nesta categoria";
	std::string date = PlayStats::todayKey();
	unsigned seed = GameSettings::daily() ? (unsigned)atoi(date.c_str()) : GameSettings::seed();
	if(seed && mode == MODE_TRAV && PlayStats::bestTime(seed) > 0)
		record += "   |   Melhor tempo " + PlayStats::raceTime(PlayStats::bestTime(seed));
	recordText->setText(record);
	int today = PlayStats::dailyBestToday();
	std::string daily = "Desafio de " + PlayStats::dateLabel(date);
	if(GameSettings::daily())
		daily += " ativo";
	else
	{
#ifdef __EMSCRIPTEN__
		daily += "   |   ?daily=1";
#else
		daily += "   |   --daily";
#endif
	}
	if(today >= 0)
		daily += "   |   Melhor   " + std::to_string(today) + " pts";
	dailyText->setText(daily);

	for(int i = 0; i < MENU_ACH_LINHAS; ++i)
	{
		achTexts[i]->setText(std::string(PlayStats::ach(i) ? "[X] " : "[ ] ") + PlayStats::achName(i));

		// Conquistadas ficam verdes, pendentes em cinza.
		SDL_Color cor;
		if(PlayStats::ach(i))
		{
			cor.r = 130; cor.g = 255; cor.b = 160;
		}
		else
		{
			cor.r = 150; cor.g = 155; cor.b = 175;
		}
		achTexts[i]->setColor(cor);
	}
}

int StateMenu::unload()
{
	delete(pressEnter);
	delete(title);
	for(auto option : options) delete option;
	delete(achTitle);
	delete(itemsTitle);
	delete(diffDesc);
	delete(modeDescText);
	delete(dailyText);
	delete(recordText);
	delete(hintText);

	for(int i = 0; i < MENU_ACH_LINHAS; ++i)
		delete(achTexts[i]);

	for(int i = 0; i < MENU_LEG_LINHAS; ++i)
		delete(legendTexts[i]);

	delete(music);

	return 0;
}

int StateMenu::update(int dt)
{
	menuTime += dt;

	InputManager &im = InputManager::getInstance();

	if(im.quitGame()) return STATE_QUIT;
	if(inHangar)
	{
		updateHangar();
		return returnState;
	}
	if(im.isKeyDown(SDLK_g) || (im.isMouseDown(1) && im.isMouseInside(&hangarRect)))
	{
		inHangar = true;
		section = Hangar::HULL;
		cursor = PlayStats::hangar().equipped[section];
		refreshHangar();
		return returnState;
	}

	// 1/2/3 escolhem a dificuldade; os textos refletem a mudanca na hora.
	if(im.isKeyDown(SDLK_1) && GameSettings::difficulty() != DIF_FACIL)
		GameSettings::difficulty() = DIF_FACIL;
	if(im.isKeyDown(SDLK_2) && GameSettings::difficulty() != DIF_NORMAL)
		GameSettings::difficulty() = DIF_NORMAL;
	if(im.isKeyDown(SDLK_3) && GameSettings::difficulty() != DIF_DIFICIL)
		GameSettings::difficulty() = DIF_DIFICIL;

	// 4/5/6 escolhem o modo; os textos refletem a mudanca na hora.
	if(im.isKeyDown(SDLK_4) && GameSettings::gameMode() != MODE_TRAV)
		GameSettings::gameMode() = MODE_TRAV;
	if(im.isKeyDown(SDLK_5) && GameSettings::gameMode() != MODE_PTS)
		GameSettings::gameMode() = MODE_PTS;

	if(im.isKeyDown(SDLK_6))
		GameSettings::gameMode() = MODE_JOURNEY;

	if(im.isMouseDown(1))
	{
		for(int i = 0; i < 6; ++i)
		{
			SDL_Rect r = optionRect(i);
			if(im.isMouseInside(&r))
			{
				if(i < 3) GameSettings::difficulty() = i;
				else GameSettings::gameMode() = i-3;
			}
		}
		if(im.isMouseInside(&startRect)) returnState = STATE_GAME;
	}

	if(GameSettings::difficulty() != shownDifficulty ||
	   GameSettings::gameMode() != shownMode)
		refreshTexts();

	if(im.isKeyDown(SDLK_RETURN))
		returnState = STATE_GAME;

	// ESC encerra o jogo (acessivel de qualquer estado).
	if(im.isKeyDown(SDLK_ESCAPE))
		returnState = STATE_QUIT;

	if(im.quitGame())
		returnState = STATE_QUIT;

	return returnState;
}

void StateMenu::render()
{
	float drift = sinf(menuTime * .0012f);
	SpaceArt::background(140 + drift*40, 650);
	if(inHangar) { renderHangar(); return; }
	previewShip->render(965+drift*9, 199-drift*11);
	title->render();
	SDLBase::drawRect(42, 141, 628, 280, 0x081429);
	SDLBase::drawRect(42, 439, 628, 231, 0x081429);
	SDLBase::drawRect(691, 439, 547, 231, 0x081429);
	SDLBase::drawRect(998, 457, 2, 187, 0x203753);
	for(int i = 0; i < 6; ++i)
	{
		bool selected = i == shownDifficulty || i == shownMode + 3;
		SDL_Rect r = optionRect(i);
		bool hover = InputManager::getInstance().isMouseInside(&r);
		SDLBase::drawRect(r.x, r.y, r.w, r.h, selected ? 0x153C57 : (hover ? 0x203556 : 0x101F38));
		if(selected) SDLBase::drawRect(r.x, r.y+r.h-2, r.w, 3, 0x59E4FC);
		options[i]->render();
	}
	SDLBase::drawRect(startRect.x, startRect.y, startRect.w, startRect.h,
	                  InputManager::getInstance().isMouseInside(&startRect) ? 0xA7F4FF : 0x5ADEF1);
	pressEnter->render();
	SDLBase::drawRect(hangarRect.x,hangarRect.y,hangarRect.w,hangarRect.h,
	                  InputManager::getInstance().isMouseInside(&hangarRect) ? 0x23465F : 0x10304B);
	hangarButton->render();
	achTitle->render();
	itemsTitle->render();
	modeDescText->render();
	diffDesc->render();
	recordText->render();
	dailyText->render();
	hintText->render();

	for(int i = 0; i < MENU_ACH_LINHAS; ++i)
		achTexts[i]->render();
	for(int i = 0; i < MENU_LEG_LINHAS; ++i)
		legendTexts[i]->render();
}
