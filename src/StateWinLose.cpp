/*
 * StateWinLose.cpp
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#include "StateWinLose.h"
#include "InputManager.h"
#include <string>
#include "SpaceArt.h"

void StateWinLose::load(int stack)
{
	txt = NULL;
	epilogue = NULL;
	statsText = NULL;
	waveText = NULL;
	recordText = NULL;
	pressEnter = NULL;
	music = NULL;
	returnState = 0;

	// Qualquer stack inesperado cai em derrota (antes, sem o else,
	// esses casos deixavam TUDO nulo e explodiam ao renderizar).
	victory = stack == WIN;

	if(victory)
	{
		if(GameSettings::gameMode() == MODE_PTS)
			txt = new Text(UI_FONT, "VOCÊ SOBREVIVEU!", 39, 0, {255, 255, 255}, 0, 0);
		else
			txt = new Text(UI_FONT, "MISSÃO CUMPRIDA!", 39, 0, {255, 255, 255}, 0, 0);
		music = new Audio("sfx/stateWin.ogg", AUDIOTYPE_MUSIC);
	}
	else
	{
		txt = new Text(UI_FONT, "NAVE DESTRUÍDA", 39, 0, {255, 255, 255}, 0, 0);
		music = new Audio("sfx/stateLose.ogg", AUDIOTYPE_MUSIC);
	}

	music->play(-1);
	if(PlayStats::lastSector() && PlayStats::radioOn())
	{
		static const char *lost[] = {"",
			"BIA    /    A boa notícia é que já estávamos num cemitério orbital.",
			"LIA    /    Encontrei a asa esquerda. Alguém viu o resto?",
			"NILO    /    Perdi seu sinal. Vou deixar o rádio ligado.",
			"BIA    /    Demos a volta completa. Infelizmente, por dentro.",
			"LIA    /    Trouxe as peças. Da próxima vez, entramos pela cozinha.",
			"ÍRIS    /    Vi seu rastro daqui. A pista continua acesa."};
		const char *line = victory ? "ÍRIS    /    Farol aceso. Pode desligar o rádio. Agora dá pra ouvir o mar." :
		                   lost[PlayStats::lastSector()];
		epilogue = new Text(UI_FONT,line,17,0,{195,220,250});
		epilogue->setPos((SCREEN_W-epilogue->getWidth())/2,293);
	}

	int textPosX = SCREEN_W/2 - txt->getWidth()/2;
	int textPosY = (SCREEN_H/4) * 1;
	txt->setPos(textPosX, textPosY);

	bool race = GameSettings::gameMode() == MODE_TRAV;
	std::string result = PlayStats::lastResult();
	if(!victory)
		result = "Causa da derrota   |   " + result;
	else if(GameSettings::gameMode() == MODE_PTS)
		result = "Resistência   |   +500 pontos";
	resultText = new Text(UI_FONT, result, 21, 0, {128, 228, 255});
	resultText->setPos((SCREEN_W - resultText->getWidth())/2, 240);

	std::string elapsed = race ? PlayStats::raceTime(PlayStats::lastTimeMs())
	                           : PlayStats::formatTime(PlayStats::lastTimeMs());
	statsText = new Text(UI_FONT,
		"Tempo: " + elapsed +
		"   |   Alvos comuns: " + std::to_string(PlayStats::lastDestroyed()) +
		"   |   Pontos: " + std::to_string(PlayStats::lastScore()),
		21, 0, {255, 230, 130}, 0, 0);
	textPosX = SCREEN_W/2 - statsText->getWidth()/2;
	textPosY = SCREEN_H/2 - statsText->getHeight()/2;
	statsText->setPos(textPosX, textPosY);

	// Onda do chefe alcancada e melhor sequência de combo da partida.
	waveText = new Text(UI_FONT,
		"UFOs destruídos: " + std::to_string(PlayStats::lastWave() - 1) +
		"   |   Melhor sequência de combo: " + std::to_string(PlayStats::lastCombo()) +
		(PlayStats::lastCombo() == 1 ? " abate" : " abates"),
		17, 0, {180, 200, 230}, 0, 0);
	textPosX = SCREEN_W/2 - waveText->getWidth()/2;
	textPosY = SCREEN_H/2 - statsText->getHeight()/2 + statsText->getHeight() + 8;
	waveText->setPos(textPosX, textPosY);

	std::string record = "Mapa " + std::to_string(PlayStats::runSeed());
	int best = PlayStats::bestTime(PlayStats::runSeed());
	if(race && best > 0)
		record += (PlayStats::newTime() ? "   |   Novo melhor tempo " : "   |   Melhor tempo ") +
		          PlayStats::raceTime(best);
	if(PlayStats::beatRecord())
		record += "   |   Recorde de pontos!";
	recordText = new Text(UI_FONT, record, 17, 0, {130, 255, 160});
	recordText->setPos((SCREEN_W - recordText->getWidth())/2, SCREEN_H/2 + 90);

	scrapText = new Text(UI_FONT, "+" + std::to_string(PlayStats::lastScrap()) + " sucata    /    Saldo " +
	                     std::to_string(PlayStats::hangar().scrap) +
	                     (PlayStats::newLog() ? "    /    Novo registro no diário do hangar!" : "    /    G no menu abre o hangar"),
	                     16, 0, {255,199,121});
	scrapText->setPos((SCREEN_W-scrapText->getWidth())/2,482);
	pressEnter = new Text(UI_FONT, "ENTER repetir mapa    |    ESC menu", 21, 0, {255, 255, 255}, 0, 0);
	textPosX = SCREEN_W/2 - pressEnter->getWidth()/2;
	textPosY = (SCREEN_H/4) * 3;
	pressEnter->setPos(textPosX, textPosY);
}

int StateWinLose::unload()
{
	delete(txt);
	delete(epilogue);
	delete(resultText);
	delete(statsText);
	delete(waveText);
	delete(scrapText);
	delete(recordText);
	delete(music);
	delete(pressEnter);

	return returnState == STATE_GAME ? RETRY_MAP : 0;
}

int StateWinLose::update(int dt)
{

	InputManager &im = InputManager::getInstance();

	if(im.isKeyDown(SDLK_RETURN))
		returnState = STATE_GAME;

	if(im.isKeyDown(SDLK_ESCAPE))
		returnState = STATE_MENU;

	if(im.quitGame())
		returnState = STATE_QUIT;

	return returnState;
}

void StateWinLose::render()
{
	SpaceArt::background(250, 350);
	bool journey = PlayStats::lastSector() > 0;
	int top = journey ? 105 : 139;
	int left = journey ? 112 : 191;
	SDLBase::drawRect(left, top, SCREEN_W-left*2, 607-top, 0x081427);
	SDLBase::drawRect(left, top, SCREEN_W-left*2, 4, victory ? 0x51E1C5 : 0xFF7969);
	if(journey) SpaceArt::journeyPath(PlayStats::lastSector(),143);
	if(epilogue) epilogue->render();
	else SDLBase::drawRect(248, 298, 784, 2, 0x203754);
	SDLBase::drawRect(248, 511, 784, 2, 0x203754);

	txt->render();
	resultText->render();
	statsText->render();
	waveText->render();
	scrapText->render();

	recordText->render();

	pressEnter->render();
}
