/*
 * StateMenu.h
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#ifndef STATEMENU_H_
#define STATEMENU_H_

#include "SDLBase.h"
#include "State.h"
#include "Sprite.h"
#include "Text.h"
#include "Audio.h"
#include "PlayStats.h"
#include <memory>
#include <vector>

#define MENU_ACH_LINHAS 7
#define MENU_LEG_LINHAS 4

class StateMenu: public State
{
	private:
		std::unique_ptr<Sprite> previewShip, hangarShip;
		std::unique_ptr<Text> hangarButton;
		std::vector<std::unique_ptr<Text>> hangarText;
		bool inHangar = false;
		int section = 0, cursor = 0;
		void refreshHangar();
		void updateHangar();
		void renderHangar();
		Text *pressEnter;
		Text *title;
		Text *recordText;  // recorde do modo e dificuldade (NULL se ainda nao existe)
		Text *options[6];
		Text *achTitle, *itemsTitle;
		Text *diffDesc;      // o que muda em cada dificuldade
		Text *modeDescText;  // objetivo de cada modo
		Text *dailyText;     // desafio diario: melhor de hoje
		Text *hintText;    // semente/desafio do dia
		Text *achTexts[MENU_ACH_LINHAS]; // lista de conquistas (lado esquerdo)
		Text *legendTexts[MENU_LEG_LINHAS]; // legenda dos power-ups (lado direito)
		Audio *music;
		float menuTime;    // para a deriva da nave
		int returnState;
		int shownDifficulty; // última dificuldade refletida nos textos
		int shownMode;       // ultimo modo refletido nos textos
		void refreshTexts();
	public:
		StateMenu() {}
		virtual ~StateMenu() {}
		void load(int stack = 0);
		int unload();
		int update(int dt);
		void render();
};

#endif /* STATEMENU_H_ */
