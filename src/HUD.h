/*
 * HUD.h
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#ifndef HUD_H_
#define HUD_H_

#include "SDLBase.h"
#include "Text.h"
#include "PlayStats.h"
#include "AccObject.h"

class HUD
{
	private:
		Text *lifeCounter;
		Text *flightText;
		Text *dashText;
		Text *statusText;
		int recharge = 0, charge = 0;
		Text *commandsText;
		Text *commandsText3;
		Text *destroyedText;
		Text *timerText;
		Text *objectiveText;
		Text *pauseText;
		Text *pauseHint;
		Text *bossLabel;
		Text *scoreText;    // pontos da partida (abaixo do cronometro)
		Text *comboText;    // "COMBO x1.5" enquanto a sequencia durar
		Text *fuelCounter;  // percentual de combustivel
		bool hintsOn;        // H mostra/esconde as dicas do rodape
		int hintsUntilMs;    // visiveis ate esse tempo de partida (renovavel com H)
		int life;
		int fuel;           // 0..100
		int bossLife, bossMax, bossWave;
		string bossType;
		int pulseMs;        // tempo da partida (para as piscadas de alerta)
		float comboMult;
		int comboStreak;
		void displayMeters();
		void renderBossBar();
	public:
		HUD();
		virtual ~HUD();
		void update(int timeMs, int destroyed, int score, float comboMult, int comboStreak, int comboTimer, bool gatePassed);
		void render(bool roomForHints);
		void setSector(int sector, int percent, const string &objective);
		void refreshRadio();
		void renderPause();
		void setFlight(const AccObject &ship);
		void setLife(int life);
		void setFuel(int fuel);
		void setBossLife(int life, int max, int wave = 1, const char *type = "");
		void toggleHints(); // H: esconde ou reexibe as dicas por 15 s
};

#endif /* HUD_H_ */
