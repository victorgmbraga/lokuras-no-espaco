/*
 * StateWinLose.cpp
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#include "StateWinLose.h"
#include "InputManager.h"
#include <string>

void StateWinLose::load(int stack)
{
	bg = NULL;
	txt = NULL;
	statsText = NULL;
	waveText = NULL;
	recordText = NULL;
	pressEnter = NULL;
	music = NULL;
	returnState = 0;

	// Qualquer stack inesperado cai em derrota (antes, sem o else,
	// esses casos deixavam TUDO nulo e explodiam ao renderizar).
	bool win = (stack == WIN);

	if(win)
	{
		bg = new Sprite("img/stateWin.jpg");
		if(GameSettings::gameMode() == MODE_PTS)
			txt = new Text("ttf/PirataOne-Regular.ttf", "VOCÊ SOBREVIVEU!", 34, 0, {255, 255, 255}, 0, 0);
		else
			txt = new Text("ttf/PirataOne-Regular.ttf", "MISSÃO CUMPRIDA!", 34, 0, {255, 255, 255}, 0, 0);
		music = new Audio("sfx/stateWin.ogg", AUDIOTYPE_MUSIC);
	}
	else
	{
		bg = new Sprite("img/stateLose.jpg");
		txt = new Text("ttf/PirataOne-Regular.ttf", "NAVE DESTRUÍDA", 34, 0, {255, 255, 255}, 0, 0);
		music = new Audio("sfx/stateLose.ogg", AUDIOTYPE_MUSIC);
	}
	bg->resizeCover(SCREEN_W, SCREEN_H);

	music->play(-1);

	int textPosX = SCREEN_W/2 - txt->getWidth()/2;
	int textPosY = (SCREEN_H/4) * 1;
	txt->setPos(textPosX, textPosY);

	bool race = GameSettings::gameMode() == MODE_TRAV;
	std::string result = PlayStats::lastResult();
	if(!win)
		result = "Causa da derrota   |   " + result;
	else if(!race)
		result = "Resistência   |   +500 pontos";
	resultText = new Text("ttf/PirataOne-Regular.ttf", result, 30, 0, {128, 228, 255});
	resultText->setPos((SCREEN_W - resultText->getWidth())/2, 240);

	std::string elapsed = race ? PlayStats::raceTime(PlayStats::lastTimeMs())
	                           : PlayStats::formatTime(PlayStats::lastTimeMs());
	statsText = new Text("ttf/PirataOne-Regular.ttf",
		"Tempo: " + elapsed +
		"   |   Destruidos: " + std::to_string(PlayStats::lastDestroyed()) +
		"   |   Pontos: " + std::to_string(PlayStats::lastScore()),
		30, 0, {255, 230, 130}, 0, 0);
	textPosX = SCREEN_W/2 - statsText->getWidth()/2;
	textPosY = SCREEN_H/2 - statsText->getHeight()/2;
	statsText->setPos(textPosX, textPosY);

	// Onda do chefe alcancada e melhor sequencia de combo da partida.
	waveText = new Text("ttf/PirataOne-Regular.ttf",
		"UFOs destruidos: " + std::to_string(PlayStats::lastWave() - 1) +
		"   |   Melhor sequencia de combo: " + std::to_string(PlayStats::lastCombo()) + " abates",
		26, 0, {180, 200, 230}, 0, 0);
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
	recordText = new Text("ttf/PirataOne-Regular.ttf", record, 28, 0, {130, 255, 160});
	recordText->setPos((SCREEN_W - recordText->getWidth())/2, SCREEN_H/2 + 90);

	pressEnter = new Text("ttf/PirataOne-Regular.ttf", "ENTER repetir mapa    |    ESC menu", 30, 0, {255, 255, 255}, 0, 0);
	textPosX = SCREEN_W/2 - pressEnter->getWidth()/2;
	textPosY = (SCREEN_H/4) * 3;
	pressEnter->setPos(textPosX, textPosY);
}

int StateWinLose::unload()
{
	delete(bg);
	delete(txt);
	delete(resultText);
	delete(statsText);
	delete(waveText);
	delete(recordText);
	delete(music);
	delete(pressEnter);

	return returnState == STATE_GAME ? RETRY_MAP : 0;
}

int StateWinLose::update(int dt)
{
	bg->update(dt);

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
	bg->render(0,0);
	txt->render();
	resultText->render();
	statsText->render();
	waveText->render();

	recordText->render();

	pressEnter->render();
}
