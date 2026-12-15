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
#include "PilotPanel.h"
#include <array>
#include <memory>
#include <vector>

#define MENU_ACH_LINHAS 7
#define MENU_LEG_LINHAS 4

class StateMenu: public State
{
	private:
		PilotPanel pilot;
		std::unique_ptr<Sprite> previewShip, hangarShip;
		std::unique_ptr<Text> hangarButton, pilotButton, extras, friendGoal;
		std::vector<std::unique_ptr<Text>> hangarText;
		bool inHangar = false;
		int section = 0, cursor = 0;
		void refreshHangar();
		void updateHangar();
		void renderHangar();
		std::unique_ptr<Text> pressEnter;
		std::unique_ptr<Text> title;
		std::unique_ptr<Text> recordText;
		std::array<std::unique_ptr<Text>, 6> options;
		std::unique_ptr<Text> achTitle, itemsTitle;
		std::unique_ptr<Text> diffDesc;
		std::unique_ptr<Text> modeDescText;
		std::unique_ptr<Text> dailyText;
		std::unique_ptr<Text> hintText;
		std::array<std::unique_ptr<Text>, MENU_ACH_LINHAS> achTexts;
		std::array<std::unique_ptr<Text>, MENU_LEG_LINHAS> legendTexts;
		std::unique_ptr<Audio> music;
		float menuTime = 0;
		int returnState = 0;
		int shownDifficulty = -1;
		int shownMode = -1;
		void refreshTexts();

		StateMenu(const StateMenu&) = delete;
		StateMenu& operator=(const StateMenu&) = delete;
	public:
		StateMenu() {}
		virtual ~StateMenu() {}
		void load(int stack = 0) override;
		int unload() override;
		int update(int dt) override;
		void render() override;
		bool typing() const override { return pilot.typing(); }
		bool isInHangar() const { return inHangar; }
};

#endif /* STATEMENU_H_ */
