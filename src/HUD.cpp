/*
 * HUD.cpp
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#include "HUD.h"
#include "GameSettings.h"

HUD::HUD()
{
	life = 100;
	fuel = 100;
	comboMult = 1.0f;
	comboStreak = 0;
	pulseMs = 0;
	hintsOn = true;
	hintsUntilMs = 12000;

	// Contador numerico ao lado da barra de vida.
	lifeCounter = new Text("ttf/PirataOne-Regular.ttf", "Vida: 100", 23, 0, {255, 255, 255}, 0, 0);
	lifeCounter->setPos(24, 10);

	// Contador de combustivel (barra desenhada abaixo da de vida).
	fuelCounter = new Text("ttf/PirataOne-Regular.ttf", "Comb.: 100", 23, 0, {255, 200, 110}, 0, 0);
	fuelCounter->setPos(24, 38);

	// Painel superior: planetas destruidos e cronometro.
	destroyedText = new Text("ttf/PirataOne-Regular.ttf", "Destruidos: 0", 28, 0, {255, 230, 130}, 0, 0);
	destroyedText->setPos(SCREEN_W / 2 - 300, 6);

	timerText = new Text("ttf/PirataOne-Regular.ttf", "Tempo: 00:00", 28, 0, {255, 230, 130}, 0, 0);
	objectiveText = new Text("ttf/PirataOne-Regular.ttf", "", 25, 0, {125, 239, 255});

	// Pontuacao (abaixo do cronometro) e combo (abaixo dos destruidos).
	scoreText = new Text("ttf/PirataOne-Regular.ttf", "Pontos: 0", 28, 0, {130, 255, 160}, 0, 0);
	scoreText->setPos(SCREEN_W - 200, 36);

	comboText = new Text("ttf/PirataOne-Regular.ttf", "", 25, 0, {255, 120, 255}, 0, 0);

	// Barra de vida do UFO (chefe).
	bossLabel = new Text("ttf/PirataOne-Regular.ttf", "UFO", 24, 0, {255, 180, 120}, 0, 0);
	bossLife = 0;
	bossMax = 0;
	bossWave = 1;

	commandsText = new Text("ttf/PirataOne-Regular.ttf",
		"W acelera    S freia e dá ré    A/D giram    ESPAÇO ou Mouse 1 atira",
		23, 0, {240, 249, 255});
	commandsText3 = new Text("ttf/PirataOne-Regular.ttf",
		"Painéis bloqueiam tiros    |    H dicas    F menos flash    ESC pausa",
		21, 0, {165, 202, 225});
	commandsText->setPos((SCREEN_W - commandsText->getWidth())/2, SCREEN_H - 64);
	commandsText3->setPos((SCREEN_W - commandsText3->getWidth())/2, SCREEN_H - 36);

	// Overlay de pausa.
	pauseText = new Text("ttf/PirataOne-Regular.ttf", "PAUSA", 72, 0, {255, 255, 255}, 0, 0);
	int posTextX = SCREEN_W / 2 - pauseText->getWidth() / 2;
	int posTextY = SCREEN_H / 2 - pauseText->getHeight() - 10;
	pauseText->setPos(posTextX, posTextY);

	pauseHint = new Text("ttf/PirataOne-Regular.ttf", "ESC: continuar   |   Q: menu   |   +/-: musica   |   9/0: sfx   |   M: mudo", 30, 0, {255, 255, 255}, 0, 0);
	posTextX = SCREEN_W / 2 - pauseHint->getWidth() / 2;
	posTextY = SCREEN_H / 2 + 24;
	pauseHint->setPos(posTextX, posTextY);
}

HUD::~HUD()
{
	delete(lifeCounter);
	delete(fuelCounter);
	delete(destroyedText);
	delete(timerText);
	delete(objectiveText);
	delete(scoreText);
	delete(comboText);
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
	timerText->setText(race ? "Tempo " + PlayStats::raceTime(timeMs) :
	                   "Faltam " + PlayStats::formatTime(SURVIVAL_MS - timeMs + 999));
	timerText->setPos(SCREEN_W - timerText->getWidth() - 24, 9);
	scoreText->setText("Pontos " + std::to_string(score));
	scoreText->setPos(SCREEN_W - scoreText->getWidth() - 24, 36);

	objectiveText->setText(race ? (gatePassed ? "2/2   Chegue à Terra" : "1/2   Cruze um portal")
	                            : "Sobreviva até o fim");
	objectiveText->setPos(367, 10);
	int record = race ? PlayStats::bestTime(PlayStats::runSeed()) : -1;
	destroyedText->setText(record > 0 ? "Melhor " + PlayStats::raceTime(record) :
	                       "Destruídos " + std::to_string(destroyed));
	destroyedText->setPos(367, 36);
	if(comboStreak >= 2)
	{
		char buf[48];
		int tenths = (comboTimer + 99) / 100;
		snprintf(buf, sizeof(buf), "x%.2f   %d,%d s", (double)comboMult, tenths/10, tenths%10);
		for(char *c = buf; *c; ++c)
			if(*c == '.')
				*c = ',';
		comboText->setText(buf);
		comboText->setPos(934, 23);
	}
	else
		comboText->setText("");
}

void HUD::render(bool roomForHints)
{
	SDLBase::drawRect(12, 7, SCREEN_W - 24, 62, 0x091323);
	SDLBase::drawRect(12, 69, SCREEN_W - 24, 2, 0x24415F);
	SDLBase::drawRect(342, 17, 2, 42, 0x24415F);
	SDLBase::drawRect(577, 17, 2, 42, 0x24415F);
	displayLife();
	displayFuel();
	lifeCounter->render();
	fuelCounter->render();
	objectiveText->render();
	destroyedText->render();
	timerText->render();
	scoreText->render();
	comboText->render();
	renderBossBar();
	if(roomForHints && hintsOn && pulseMs <= hintsUntilMs)
	{
		int width = (int)commandsText->getWidth() + 32;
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
	SDLBase::drawOverlay(140);
	pauseText->render();
	pauseHint->render();
}

void HUD::displayLife()
{
	int maxWidth = 188;
	int barHeight = 12;
	int barWidth = maxWidth * life / 100;

	if(barWidth < 0)
		barWidth = 0;
	if(barWidth > maxWidth)
		barWidth = maxWidth;

	// Vida baixa: pisca em vermelho forte (ou vermelho fixo com flash
	// reduzido) para dar alerta.
	int color;
	if(life > 20)
		color = 0x43E1A3;
	else if(GameSettings::reduceFlash())
		color = 0xC03030;
	else if((pulseMs / 200) % 2 == 0)
		color = 0xFF4040;
	else
		color = 0x601010;

	SDLBase::drawRect(136, 19, maxWidth, barHeight, 0x263549);
	SDLBase::drawRect(136, 19, barWidth, barHeight, color);
}

void HUD::displayFuel()
{
	int maxWidth = 188;
	int barHeight = 12;
	int barWidth = maxWidth * fuel / 100;

	if(barWidth < 0)
		barWidth = 0;
	if(barWidth > maxWidth)
		barWidth = maxWidth;

	// Acabando o combustivel: a barra pisca em vermelho (fixo com flash
	// reduzido).
	int color;
	if(fuel > 25)
		color = 0xFFB23A;
	else if(GameSettings::reduceFlash())
		color = 0xC03030;
	else if((pulseMs / 250) % 2 == 0)
		color = 0xFF4040;
	else
		color = 0x601010;

	SDLBase::drawRect(136, 47, maxWidth, barHeight, 0x263549);
	SDLBase::drawRect(136, 47, barWidth, barHeight, color);
}

void HUD::setLife(int life)
{
	this->life = life;

	if(life < 0)
		life = 0;

	lifeCounter->setText("Vida: " + std::to_string(life));
}

void HUD::setFuel(int fuel)
{
	this->fuel = fuel;
	if(this->fuel < 0)
		this->fuel = 0;
	if(this->fuel > 100)
		this->fuel = 100;

	fuelCounter->setText("Comb.: " + std::to_string(this->fuel) + "%");
}

void HUD::setBossLife(int life, int max, int wave)
{
	if(life < 0)
		life = 0;
	if(max < 0)
		max = 0;

	if(life == bossLife && max == bossMax && wave == bossWave)
		return;

	bossLife = life;
	bossMax = max;
	bossWave = wave;

	if(max > 0 && life > 0)
	{
		if(wave > 1)
			bossLabel->setText("UFO ONDA " + std::to_string(wave) + " " + std::to_string(life) + "/" + std::to_string(max));
		else
			bossLabel->setText("UFO " + std::to_string(life) + "/" + std::to_string(max));
	}
}

void HUD::renderBossBar()
{
	if(bossMax <= 0 || bossLife <= 0)
		return;

	const int x = 605, y = 46, barW = 310;
	SDLBase::drawRect(x, y, barW, 12, 0x43243A);
	SDLBase::drawRect(x, y, barW * bossLife / bossMax, 12, 0xFF655F);
	bossLabel->setPos(x + (barW - bossLabel->getWidth())/2, 10);
	bossLabel->render();
}
