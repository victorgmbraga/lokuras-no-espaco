/*
 * StateManager.cpp
 *
 *  Created on: 13/06/2013
 *      Author: Victor
 */

#include "StateManager.h"
#include "GameSettings.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#ifndef __EMSCRIPTEN__
// Alvo de ~60 FPS: cada ciclo do loop dura ~16ms.
static const int FRAME_MS = 16;
#endif

// Limite de dt: se a janela ficar congelada (alt-tab, pausa do sistema),
// o jogo "acorda" com o passo limitado em vez de teleportar tudo.
static const int MAX_DT = 50;

StateManager::StateManager()
{
	stack = 0;
	quit = false;

	// Transicao suave entre estados: 0 = tela normal,
	// 1 = escurecendo, 2 = clareando apos a troca.
	fadeAlpha = 0.0f;
	fadePhase = 0;
	targetCode = 0;

	SDLBase::loadSDL();

	timer.start();
	dt = 0;

	currentState.reset(new StateMenu());
	currentState->load();

	InputManager::getInstance().update();
}

StateManager::~StateManager()
{
	if(currentState)
	{
		currentState->unload();
		currentState.reset();
	}

	SDLBase::unloadSDL();
}

void StateManager::frame()
{
	dt = timer.getTime();
	timer.start();

	if(dt > MAX_DT)
		dt = MAX_DT;
	if(dt <= 0)
		dt = 1;

	InputManager &im = InputManager::getInstance();
	im.update();
#ifdef __EMSCRIPTEN__
	if(EM_ASM_INT({ return Module.lokurasRankingAberto ? 1 : 0; })) return;
#endif

	// Alt+Enter alterna entre janela e tela cheia.
	if(im.consumeFullscreenToggle())
	{
		SDLBase::toggleFullscreen();
		if(Audio::isCaptionVolumeActive())
			Audio::refreshCaption();
	}

	// Teclas globais de volume (tocam em qualquer estado): +/- musica,
	// 9/0 efeitos (SFX), M mudo geral.
	if(im.isKeyDown(SDLK_PLUS) || im.isKeyDown(SDLK_EQUALS) || im.isKeyDown(SDLK_KP_PLUS))
		Audio::setMusicVolume(Audio::getMusicVolume() + 16);
	if(im.isKeyDown(SDLK_MINUS) || im.isKeyDown(SDLK_KP_MINUS))
		Audio::setMusicVolume(Audio::getMusicVolume() - 16);
	if(!currentState->typing() && im.isKeyDown(SDLK_9))
		Audio::setSoundVolume(Audio::getSoundVolume() - 16);
	if(!currentState->typing() && im.isKeyDown(SDLK_0))
		Audio::setSoundVolume(Audio::getSoundVolume() + 16);
	if(im.isKeyDown(SDLK_m))
		Audio::toggleMute();

	// Durante o fade o jogo congela (evita troca dupla).
	if(fadePhase == 0 && currentState)
	{
		int request = currentState->update(dt);
		if(request != 0)
		{
			targetCode = request;
			fadePhase = 1;
		}
	}

	if(currentState)
		currentState->render();

	// Transição entre estados.
	if(fadePhase == 1)
	{
		fadeAlpha += dt * 0.55f;
		if(fadeAlpha >= 255.0f)
		{
			fadeAlpha = 255.0f;

			switch(targetCode)
			{
				case STATE_MENU:
					stack = currentState->unload();
					currentState.reset(new StateMenu());
					currentState->load(stack);
				break;
				case STATE_GAME:
					stack = currentState->unload();
					currentState.reset(new StateGame());
					currentState->load(stack);
				break;
				case STATE_WINLOSE:
					stack = currentState->unload();
					currentState.reset(new StateWinLose());
					currentState->load(stack);
				break;
				case STATE_QUIT:
					quit = true;
				break;
			}

			fadePhase = 2;
		}
	}
	else if(fadePhase == 2)
	{
		fadeAlpha -= dt * 0.90f;
		if(fadeAlpha <= 0.0f)
		{
			fadeAlpha = 0.0f;
			fadePhase = 0;
		}
	}

	if(fadeAlpha > 0.0f)
		SDLBase::drawOverlay(static_cast<int>(fadeAlpha));

	SDLBase::atualizarTela();

	#ifdef __EMSCRIPTEN__
	if(quit)
	{
		if(currentState)
		{
			currentState->unload();
			currentState.reset();
		}
		emscripten_cancel_main_loop();
	}
	#endif
}

#ifdef __EMSCRIPTEN__
void StateManager::frameCallback(void *arg)
{
	static_cast<StateManager *>(arg)->frame();
}
#endif

void StateManager::run()
{
	#ifdef __EMSCRIPTEN__
	emscripten_set_main_loop_arg(frameCallback, this, 0, 1);
	#else
	while(!quit)
	{
		frame();

		int elapsedMs = timer.getTime();
		if(elapsedMs < FRAME_MS)
			SDL_Delay(FRAME_MS - elapsedMs);
	}
	#endif
}
