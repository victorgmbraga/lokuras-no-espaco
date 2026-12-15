/*
 * StateWinLose.cpp
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#include "StateWinLose.h"
#include "InputManager.h"
#include "SpaceArt.h"
#include <string>

void StateWinLose::load(int stack)
{
	unload();
	returnState = 0;
	victory = stack == WIN;

	if(victory)
	{
		if(GameSettings::gameMode() == MODE_PTS)
			txt.reset(new Text(UI_FONT, "VOCÊ SOBREVIVEU!", 39, 0, {255, 255, 255, 255}, 0, 0));
		else
			txt.reset(new Text(UI_FONT, "MISSÃO CUMPRIDA!", 39, 0, {255, 255, 255, 255}, 0, 0));
		music.reset(new Audio("sfx/stateWin.ogg", AUDIOTYPE_MUSIC));
	}
	else
	{
		txt.reset(new Text(UI_FONT, "NAVE DESTRUÍDA", 39, 0, {255, 255, 255, 255}, 0, 0));
		music.reset(new Audio("sfx/stateLose.ogg", AUDIOTYPE_MUSIC));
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
		int sec = PlayStats::lastSector();
		if (sec < 0 || sec > 6) sec = 0;
		const char *line = victory ? "ÍRIS    /    Farol aceso. Pode desligar o rádio. Agora dá pra ouvir o mar." :
		                   lost[sec];
		epilogue.reset(new Text(UI_FONT,line,17,0,{195,220,250,255}));
		epilogue->setPos(static_cast<int>((SCREEN_W-epilogue->getWidth())/2),293);
	}

	txt->setPos(static_cast<int>(SCREEN_W/2 - txt->getWidth()/2), SCREEN_H/4);

	bool race = GameSettings::gameMode() == MODE_TRAV;
	std::string result = PlayStats::lastResult();
	if(!victory)
		result = "Causa da derrota   |   " + result;
	else if(GameSettings::gameMode() == MODE_PTS)
		result = "Resistência   |   +500 pontos";
	resultText.reset(new Text(UI_FONT, result, 21, 0, {128, 228, 255, 255}));
	resultText->setPos(static_cast<int>((SCREEN_W - resultText->getWidth())/2), 240);

	std::string elapsed = race ? PlayStats::raceTime(PlayStats::lastTimeMs())
	                           : PlayStats::formatTime(PlayStats::lastTimeMs());
	statsText.reset(new Text(UI_FONT,
		"Tempo: " + elapsed +
		"   |   Alvos comuns: " + std::to_string(PlayStats::lastDestroyed()) +
		"   |   Pontos: " + std::to_string(PlayStats::lastScore()),
		21, 0, {255, 230, 130, 255}, 0, 0));
	statsText->setPos(static_cast<int>(SCREEN_W/2 - statsText->getWidth()/2),
	                  static_cast<int>(SCREEN_H/2 - statsText->getHeight()/2));

	waveText.reset(new Text(UI_FONT,
		"UFOs destruídos: " + std::to_string(PlayStats::lastWave() - 1) +
		"   |   Melhor sequência de combo: " + std::to_string(PlayStats::lastCombo()) +
		(PlayStats::lastCombo() == 1 ? " abate" : " abates"),
		17, 0, {180, 200, 230, 255}, 0, 0));
	waveText->setPos(static_cast<int>(SCREEN_W/2 - waveText->getWidth()/2),
	                 static_cast<int>(SCREEN_H/2 - statsText->getHeight()/2 + statsText->getHeight() + 8));

	auto code = FlightCode::current(PlayStats::runSeed());
	if(int target = code.goal())
	{
		int delta = race ? target-PlayStats::lastTimeMs() : PlayStats::lastScore()-target;
		std::string verdict = race && !victory ? "Conclua a Travessia para comparar" :
		                      delta > 0 ? "Você superou a marca!" : delta == 0 ? "Empate" : "Tente de novo";
		duel.reset(new Text(UI_FONT,code.goalLabel()+"   /   "+verdict,16,0,{255,212,126,255}));
		duel->setPos(int((SCREEN_W-duel->getWidth())/2),575);
	}
	std::string record = "Convite   " + code.str();
	int best = PlayStats::bestTime(PlayStats::runSeed());
	if(race && best > 0)
		record += (PlayStats::newTime() ? "   |   Novo melhor tempo " : "   |   Melhor tempo ") +
		          PlayStats::raceTime(best);
	if(PlayStats::beatRecord())
		record += "   |   Recorde de pontos!";
	recordText.reset(new Text(UI_FONT, record, 17, 0, {130, 255, 160, 255}));
	recordText->setPos(static_cast<int>((SCREEN_W - recordText->getWidth())/2), SCREEN_H/2 + 90);

	scrapText.reset(new Text(UI_FONT, "+" + std::to_string(PlayStats::lastScrap()) + " sucata    /    Saldo " +
	                     std::to_string(PlayStats::hangar().scrap) +
	                     (PlayStats::logbook().bonus ? "    /    Contrato semanal concluído! +8 incluídos" : PlayStats::newLog() ? "    /    Novo registro no diário do hangar!" : "    /    G no menu abre o hangar"),
	                     16, 0, {255,199,121,255}));
	scrapText->setPos(static_cast<int>((SCREEN_W-scrapText->getWidth())/2),482);
	std::string buttons = "ENTER repetir mapa     /     P caderneta     /     ESC menu";
#ifdef __EMSCRIPTEN__
	buttons += "     /     R ranking e convite";
#endif
	pressEnter.reset(new Text(UI_FONT, buttons, 18, 0, {255, 255, 255, 255}, 0, 0));
	pressEnter->setPos(static_cast<int>(SCREEN_W/2 - pressEnter->getWidth()/2), (SCREEN_H/4) * 3);
}

int StateWinLose::unload()
{
	pilot.close();
	duel.reset();
	txt.reset();
	epilogue.reset();
	resultText.reset();
	statsText.reset();
	waveText.reset();
	scrapText.reset();
	recordText.reset();
	music.reset();
	pressEnter.reset();

	return returnState == STATE_GAME ? RETRY_MAP : 0;
}

int StateWinLose::update(int /*dt*/)
{
	InputManager &im = InputManager::getInstance();

	if(im.quitGame()) return STATE_QUIT;
	if(pilot.active) return pilot.update() ? STATE_GAME : STATE;
	if(im.isKeyDown(SDLK_p)) { pilot.open(); return STATE; }
#ifdef __EMSCRIPTEN__
	if(im.isKeyDown(SDLK_r) || (im.isMouseDown(1) && im.mousePosY() >= 530 && im.mousePosY() <= 580 && im.mousePosX() >= 830))
	{
		PilotPanel::ranking(true);
		return STATE;
	}
#endif
	if(im.isKeyDown(SDLK_RETURN))
		returnState = STATE_GAME;

	if(im.isKeyDown(SDLK_ESCAPE))
		returnState = STATE_MENU;


	return returnState;
}

void StateWinLose::render()
{
	SpaceArt::background(250, 350);
	if(pilot.active) { pilot.render(); return; }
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
	if(duel) duel->render();
}
