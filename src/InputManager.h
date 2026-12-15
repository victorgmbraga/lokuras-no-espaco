/*
 * InputManager.h
 *
 *  Created on: 17/05/2013
 *      Author: Victor
 */

#ifndef INPUTMANAGER_H_
#define INPUTMANAGER_H_

// SDL_GetKeyState cobre ate SDLK_LAST (~323): 512 cobre todas as SDLKey.
#define N_KEYS 512
// SDL 1.2: botões 1..3 + roda (4/5); 8 cobre os mouses "extras".
#define N_MOUSE_BUTTONS 8
#define N_JOY_BUTTONS 16

#include "SDLBase.h"
#include <stdlib.h>

class InputManager
{
	private:
		Uint8 mouse;
		const Uint8 *keyboard;
		bool keyDown[N_KEYS], keyUp[N_KEYS];
		bool quit;
		bool fullscreenToggle;
		bool altEnterDown;
		bool mouseDown[N_MOUSE_BUTTONS], mouseUp[N_MOUSE_BUTTONS];
		int mouseX, mouseY;
		SDL_Joystick *joystick;
#ifndef __EMSCRIPTEN__
		void *rumbleLibrary = nullptr;
#endif
		Uint32 rumbleUntil = 0;
		bool joyButtonState[N_JOY_BUTTONS];
		bool joyButtonUp[N_JOY_BUTTONS];
		InputManager();

		InputManager(const InputManager&) = delete;
		InputManager& operator=(const InputManager&) = delete;

	public:
		static InputManager& getInstance();
		void update();
		void shutdown();
		void rumble(int strength, int durationMs);
		bool isKeyDown(int key) const;
		bool isKeyUp(int key) const;
		bool isKeyPressed(int key) const;
		bool isMouseDown(int button) const;
		bool isMouseUp(int button) const;
		bool isMousePressed(Uint8 button) const;
		bool isMouseHeld(Uint8 button) const;
		int mousePosX() const;
		int mousePosY() const;
		bool isMouseInside(SDL_Rect *rect) const;
		// Eixo proporcional -1..1 com zona morta (para acelerador e giro).
		float getJoyAxisRaw(int axis);
		bool isJoyDown(int button) const;
		bool isJoyUp(int button) const;
		// Botao segurado agora (polling): permite atirar segurando no gamepad.
		bool isJoyHeld(int button);
		bool quitGame() const;
		bool consumeFullscreenToggle();

		// Injecao de entrada para simulacoes e testes automatizados.
		void setKeyboardBuffer(const Uint8 *keys) { keyboard = keys; }
		void injectKeyDown(int key, bool down);
		void injectMousePos(int x, int y) { mouseX = x; mouseY = y; }
		void injectMouseDown(int button, bool down);
		void injectJoyDown(int button, bool down);
};

#endif /* INPUTMANAGER_H_ */
