/*
 * HUD.cpp
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#include "HUD.h"
#include "GameSettings.h"
#include <cmath>

HUD::HUD()
{
	life = 100;
	fuel = 100;
	comboMult = 1.0f;
	comboStreak = 0;
	pulseMs = 0;
	hintsOn = true;
	hintsUntilMs = 12000;

	lifeCounter = new Text(UI_FONT, "VIDA  100", 15, 0, {182, 255, 221}, 25, 15);
	fuelCounter = new Text(UI_FONT, "COMB  100%", 15, 0, {255, 213, 143}, 25, 41);
	flightText = new Text(UI_FONT, "", 14, 0, {182, 209, 239}, 305, 41);
	dashText = new Text(UI_FONT, "", 15, 0, {115, 232, 255}, 305, 15);
	objectiveText = new Text(UI_FONT, "", 17, 0, {125, 239, 255}, 535, 14);
	destroyedText = new Text(UI_FONT, "", 15, 0, {170, 196, 224}, 535, 41);
	timerText = new Text(UI_FONT, "", 18, 0, {242, 249, 255});
	scoreText = new Text(UI_FONT, "", 16, 0, {139, 255, 206});
	comboText = new Text(UI_FONT, "", 15, 0, {243, 161, 255}, 966, 15);
	statusText = new Text(UI_FONT, "", 14, 0, {155, 220, 246}, 966, 41);

	bossLabel = new Text(UI_FONT, "UFO", 15, 0, {255, 163, 150});
	bossLife = bossMax = 0;
	bossWave = 1;

	commandsText = new Text(UI_FONT,
		"W  Acelerar       S  Frear e dar ré       A / D  Girar       SHIFT  Impulso       ESPAÇO / Mouse 1  Atirar",
		15, 0, {228, 243, 255});
	commandsText3 = new Text(UI_FONT,
		"Painéis bloqueiam tiros      /      C  Assistência      /      H  Dicas      /      B  Rádio      /      F  Menos efeitos      /      ESC  Pausa",
		14, 0, {156, 189, 218});
	commandsText->setPos((SCREEN_W - commandsText->getWidth())/2, SCREEN_H - 60);
	commandsText3->setPos((SCREEN_W - commandsText3->getWidth())/2, SCREEN_H - 34);

	pauseText = new Text(UI_FONT, "PAUSA", 42, 0, {144, 239, 255});
	pauseText->setPos((SCREEN_W - pauseText->getWidth())/2, SCREEN_H/2 - 62);
	pauseHint = new Text(UI_FONT, "", 16, 0, {225, 240, 255});
	refreshRadio();
}

void HUD::refreshRadio()
{
	pauseHint->setText(string("ESC  Continuar     Q  Menu     B  Rádio ") +
	                   (PlayStats::radioOn() ? "ligado" : "desligado") +
	                   "     +/-  Música     9/0  Efeitos     M  Mudo");
	pauseHint->setPos((SCREEN_W - pauseHint->getWidth())/2, SCREEN_H/2 + 18);
}

HUD::~HUD()
{
	delete(lifeCounter);
	delete(flightText);
	delete(dashText);
	delete(fuelCounter);
	delete(destroyedText);
	delete(timerText);
	delete(objectiveText);
	delete(scoreText);
	delete(comboText);
	delete(statusText);
	delete(commandsText);
	delete(commandsText3);
	delete(pauseText);
	delete(pauseHint);
	delete(bossLabel);
}

void HUD::update(int timeMs, int destroyed, int score, float comboMult, int comboStreak,
                 int comboTimer, bool gatePassed)
{
	pulseMs = timeMs;
	this->comboMult = comboMult;
	this->comboStreak = comboStreak;
	bool race = GameSettings::gameMode() == MODE_TRAV;
	timerText->setText(GameSettings::gameMode() == MODE_JOURNEY ? "Voo " + PlayStats::formatTime(timeMs) :
	                   race ? "Tempo " + PlayStats::raceTime(timeMs) :
	                   "Faltam " + PlayStats::formatTime(SURVIVAL_MS - timeMs + 999));
	timerText->setPos(SCREEN_W - timerText->getWidth() - 24, 13);
	scoreText->setText("Pontos " + std::to_string(score));
	scoreText->setPos(SCREEN_W - scoreText->getWidth() - 24, 40);

	if(GameSettings::gameMode() != MODE_JOURNEY)
	{
		objectiveText->setText(race ? (gatePassed ? "2/2   Chegue à Terra" : "1/2   Cruze um portal")
		                            : "Sobreviva até o fim");
		int record = race ? PlayStats::bestTime(PlayStats::runSeed()) : -1;
		destroyedText->setText(record > 0 ? "Melhor " + PlayStats::raceTime(record) :
		                       "Destruídos " + std::to_string(destroyed));
	}
	if(comboStreak >= 2)
	{
		char buf[48];
		int tenths = (comboTimer + 99) / 100;
		snprintf(buf, sizeof(buf), "×%.2f   %d,%d s", (double)comboMult, tenths/10, tenths%10);
		for(char *c = buf; *c; ++c)
			if(*c == '.')
				*c = ',';
		comboText->setText(buf);
	}
	else
		comboText->setText("×1,00");
}

void HUD::setSector(int sector, int percent, const string &objective)
{
	charge = percent;
	objectiveText->setText(std::to_string(sector) + "/6    Carga   " + std::to_string(percent) + "%");
	destroyedText->setText(objective);
}

void HUD::render(bool roomForHints)
{
	SDLBase::drawRect(10, 7, SCREEN_W - 20, 63, 0x081326);
	SDLBase::drawRect(10, 69, SCREEN_W - 20, 2, 0x254269);
	for(int x : {288, 516, 754, 950, 1098})
		SDLBase::drawRect(x, 18, 2, 42, 0x1E3451);
	SDLBase::drawRect(10, 7, 4, 30, 0x5FE4BC);
	SDLBase::drawRect(10, 39, 4, 30, 0xFEB55A);
	SDLBase::drawRect(516, 7, 240, 2, 0x50C3EC);
	if(charge)
		SDLBase::drawRect(516, 67, 240*charge/100, 4, charge == 100 ? 0xFFCD72 : 0x62F7DD);
	displayMeters();
	flightText->render();
	dashText->render();
	lifeCounter->render();
	fuelCounter->render();
	objectiveText->render();
	destroyedText->render();
	timerText->render();
	scoreText->render();
	comboText->render();
	statusText->render();
	renderBossBar();
	if(roomForHints && hintsOn && pulseMs <= hintsUntilMs)
	{
		int width = (int)(std::max)(commandsText->getWidth(), commandsText3->getWidth()) + 40;
		SDLBase::drawRect((SCREEN_W-width)/2, SCREEN_H-67, width, 61, 0x091323);
		commandsText->render();
		commandsText3->render();
	}
}

void HUD::toggleHints()
{
	// Se ja estao visiveis, esconde na hora; senao reexibe por 15 s.
	if(hintsOn && pulseMs <= hintsUntilMs)
		hintsOn = false;
	else
	{
		hintsOn = true;
		hintsUntilMs = pulseMs + 15000;
	}
}

void HUD::renderPause()
{
	SDLBase::drawOverlay(165);
	SDLBase::drawRect(224, 270, 832, 262, 0x0A1931);
	SDLBase::drawRect(224, 270, 832, 3, 0x44D4F8);
	pauseText->render();
	pauseHint->render();
}

static void meter(int x, int y, int cells, int value, int color)
{
	for(int i = 0; i < cells; ++i)
	{
		int fill = (std::max)(0, (std::min)(10, (value*cells - i*100 + 9)/10));
		SDLBase::drawRect(x+i*12, y, 10, 10, 0x243A57);
		if(fill) SDLBase::drawRect(x+i*12, y, fill, 10, color);
	}
}

void HUD::displayMeters()
{
	int alert = GameSettings::reduceFlash() || (pulseMs/260)%2 ? 0xFF676B : 0xC24450;
	meter(142, 19, 11, life, life <= 20 ? alert : 0x48E6AB);
	meter(142, 45, 11, fuel, fuel <= 25 ? alert : 0xFFB660);
	meter(421, 19, 7, 100 - (recharge*100 + DASH_RECHARGE-1)/DASH_RECHARGE,
	      recharge ? 0x6C84B0 : 0x4DDCFF);
}

void HUD::setFlight(const AccObject &ship)
{
	int shield = (ship.getShieldTime() + 99)/100;
	if(ship.slingshot())
		statusText->setText("RASANTE");
	else if(shield > 0)
		statusText->setText("Escudo " + std::to_string(shield/10) + "," + std::to_string(shield%10) + "s");
	else
		statusText->setText(ship.boosted() ? "TURBO" : "Sem escudo");
	recharge = ship.dashCooldown();
	int speed = (int)roundf(hypotf(ship.getVelX(), ship.getVelY())*1000);
	flightText->setText(std::string(GameSettings::assist() ? "ASSISTIDO" : "VOO LIVRE") +
	                    "   /   " + std::to_string(speed) + " px/s");
	if(recharge)
	{
		int t = (recharge+99)/100;
		dashText->setText("SHIFT  " + std::to_string(t/10) + "," + std::to_string(t%10) + "s");
	}
	else
		dashText->setText("IMPULSO");
}

void HUD::setLife(int value)
{
	life = (std::max)(0, (std::min)(100, value));
	lifeCounter->setText("VIDA  " + std::to_string(life));
}

void HUD::setFuel(int value)
{
	fuel = (std::max)(0, (std::min)(100, value));
	fuelCounter->setText("COMB  " + std::to_string(fuel) + "%");
}

void HUD::setBossLife(int life, int max, int wave, const char *type)
{
	if(life < 0)
		life = 0;
	if(max < 0)
		max = 0;

	if(life == bossLife && max == bossMax && wave == bossWave && bossType == type)
		return;

	bossLife = life;
	bossMax = max;
	bossWave = wave;
	bossType = type;

	if(max > 0 && life > 0)
	{
		if(!bossType.empty())
			bossLabel->setText(bossType + " " + std::to_string(life) + "/" + std::to_string(max));
		else if(wave > 1)
			bossLabel->setText("UFO  " + std::to_string(wave) + " " + std::to_string(life) + "/" + std::to_string(max));
		else
			bossLabel->setText("UFO " + std::to_string(life) + "/" + std::to_string(max));
	}
}

void HUD::renderBossBar()
{
	if(bossMax <= 0 || bossLife <= 0)
		return;

	const int x = 772, y = 45, barW = 160;
	SDLBase::drawRect(x, y, barW, 12, 0x43243A);
	SDLBase::drawRect(x, y, barW * bossLife / bossMax, 12, 0xFF655F);
	bossLabel->setPos(x + (barW - bossLabel->getWidth())/2, 15);
	bossLabel->render();
}
