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
#include <memory>
#include <string>

class HUD
{
	private:
		std::unique_ptr<Text> lifeCounter;
		std::unique_ptr<Text> flightText;
		std::unique_ptr<Text> dashText;
		std::unique_ptr<Text> statusText;
		int recharge = 0, charge = 0;
		std::unique_ptr<Text> commandsText;
		std::unique_ptr<Text> commandsText3;
		std::unique_ptr<Text> destroyedText;
		std::unique_ptr<Text> timerText;
		std::unique_ptr<Text> objectiveText;
		std::unique_ptr<Text> pauseText;
		std::unique_ptr<Text> pauseHint;
		std::unique_ptr<Text> bossLabel;
		std::unique_ptr<Text> scoreText;    // pontos da partida (abaixo do cronometro)
		std::unique_ptr<Text> comboText;    // "COMBO x1.5" enquanto a sequencia durar
		std::unique_ptr<Text> fuelCounter;  // percentual de combustivel
		bool hintsOn;        // H mostra/esconde as dicas do rodape
		int hintsUntilMs;    // visiveis ate esse tempo de partida (renovavel com H)
		int life;
		int fuel;           // 0..100
		int bossLife, bossMax, bossWave;
		std::string bossType;
		int pulseMs;        // tempo da partida (para as piscadas de alerta)
		void displayMeters();
		void renderBossBar();

		HUD(const HUD&) = delete;
		HUD& operator=(const HUD&) = delete;
	public:
		HUD();
		virtual ~HUD() {}
		void update(int timeMs, int destroyed, int score, float comboMult, int comboStreak, int comboTimer, bool gatePassed);
		void render(bool roomForHints);
		void setSector(int sector, int percent, const std::string &objective);
		void refreshRadio();
		void renderPause(int bottom);
		void setFlight(const AccObject &ship);
		void setLife(int life);
		void setFuel(int fuel);
		void setBossLife(int life, int max, int wave = 1, const char *type = "");
		void toggleHints(); // H: esconde ou reexibe as dicas por 15 s
		const std::string& statusLabel() const { return statusText->getText(); }
		int displayedFuel() const { return fuel; }
};

#endif /* HUD_H_ */
