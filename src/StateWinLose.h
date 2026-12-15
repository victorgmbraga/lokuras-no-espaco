/*
 * StateWinLose.h
 *
 *  Created on: 14/06/2013
 *      Author: Victor
 */

#ifndef STATEWINLOSE_H_
#define STATEWINLOSE_H_

#define LOSE 0
#define WIN 1

#include "SDLBase.h"
#include "State.h"
#include "Sprite.h"
#include "Text.h"
#include "Audio.h"
#include "PlayStats.h"
#include "PilotPanel.h"
#include <memory>

class StateWinLose: public State
{
	private:
		PilotPanel pilot;
		bool victory = false;
		std::unique_ptr<Text> txt;
		std::unique_ptr<Text> epilogue;
		std::unique_ptr<Text> statsText;
		std::unique_ptr<Text> resultText;
		std::unique_ptr<Text> waveText, scrapText, duel;
		std::unique_ptr<Text> recordText;
		std::unique_ptr<Text> pressEnter;
		std::unique_ptr<Audio> music;
		int returnState = 0;

		StateWinLose(const StateWinLose&) = delete;
		StateWinLose& operator=(const StateWinLose&) = delete;
	public:
		StateWinLose() {}
		virtual ~StateWinLose() {}
		void load(int stack = 0) override;
		int unload() override;
		int update(int dt) override;
		void render() override;
		bool typing() const override { return pilot.typing(); }
		const Text* epilogueText() const { return epilogue.get(); }
};

#endif /* STATEWINLOSE_H_ */
