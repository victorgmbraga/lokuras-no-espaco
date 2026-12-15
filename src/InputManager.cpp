/*
 * InputManager.cpp
 *
 *  Created on: 17/05/2013
 *      Author: Victor
 */

#include "InputManager.h"
#include <cstring>
#include "GameSettings.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>

EM_JS(void, gamepadRumble, (int strength, int duration), {
	try {
		if (!navigator.getGamepads) return;
		const pad = Array.from(navigator.getGamepads()).find(p => p && p.connected);
		const motor = pad && pad.vibrationActuator;
		if (!motor || !motor.playEffect) return;
		const result = !duration && motor.reset ? motor.reset() :
			motor.playEffect('dual-rumble', {duration: duration, strongMagnitude: strength/100, weakMagnitude: strength/150});
		if (result && result.catch) result.catch(() => {});
	} catch (_) {}
});
#else
#include <SDL/SDL_loadso.h>
#endif

InputManager::InputManager()
{
	mouse = 0;
	keyboard = NULL;
	std::memset(keyDown, 0, sizeof(keyDown));
	std::memset(keyUp, 0, sizeof(keyUp));
	std::memset(mouseDown, 0, sizeof(mouseDown));
	std::memset(mouseUp, 0, sizeof(mouseUp));
	std::memset(joyButtonState, 0, sizeof(joyButtonState));
	std::memset(joyButtonUp, 0, sizeof(joyButtonUp));
	mouseX = 0;
	mouseY = 0;
	quit = false;
	fullscreenToggle = false;
	altEnterDown = false;
	joystick = NULL;

	// Abre o primeiro joystick/gamepad, se houver (opcional).
	if (SDL_WasInit(SDL_INIT_JOYSTICK) && SDL_NumJoysticks() > 0)
	{
		joystick = SDL_JoystickOpen(0);
		if (joystick == NULL)
			std::cerr << "InputManager: nao foi possivel abrir o joystick 0: " << SDL_GetError() << std::endl;
		else
			SDL_JoystickEventState(SDL_ENABLE);
	}
}

InputManager& InputManager::getInstance()
{
	static InputManager instance;
	return instance;
}

void InputManager::rumble(int strength, int durationMs)
{
	if(durationMs && GameSettings::reduceFlash()) return;
	if(!durationMs && !rumbleUntil) return;
#ifdef __EMSCRIPTEN__
	gamepadRumble(strength,durationMs);
#else
	if(!joystick) return;
#ifdef _WIN32
	// O SDL 1.2 do pacote Windows não expõe os motores do XInput.
	if(!rumbleLibrary) rumbleLibrary = SDL_LoadObject("xinput1_4.dll");
	if(!rumbleLibrary) rumbleLibrary = SDL_LoadObject("xinput9_1_0.dll");
	if(!rumbleLibrary) return;
	struct Motors { Uint16 left, right; };
	using SetState = unsigned long (__stdcall *)(unsigned long, Motors *);
	auto setState = reinterpret_cast<SetState>(SDL_LoadFunction(rumbleLibrary,"XInputSetState"));
	Motors motors = {Uint16(strength*650),Uint16(strength*420)};
	if(!setState || setState(0,&motors)) return;
#else
	// sdl12-compat já abriu o dispositivo na SDL 2. Consulte a instância
	// real, pois os ponteiros de joystick das duas APIs são incompatíveis.
#ifdef __APPLE__
	if(!rumbleLibrary) rumbleLibrary = SDL_LoadObject("libSDL2-2.0.0.dylib");
#else
	if(!rumbleLibrary) rumbleLibrary = SDL_LoadObject("libSDL2-2.0.so.0");
#endif
	if(!rumbleLibrary) return;
	using DeviceId = Sint32 (*)(int);
	using Find = void *(*)(Sint32);
	using Vibrate = int (*)(void *,Uint16,Uint16,Uint32);
	auto id = reinterpret_cast<DeviceId>(SDL_LoadFunction(rumbleLibrary,"SDL_JoystickGetDeviceInstanceID"));
	auto find = reinterpret_cast<Find>(SDL_LoadFunction(rumbleLibrary,"SDL_JoystickFromInstanceID"));
	auto vibrate = reinterpret_cast<Vibrate>(SDL_LoadFunction(rumbleLibrary,"SDL_JoystickRumble"));
	void *device = id && find ? find(id(0)) : nullptr;
	if(!device || !vibrate || vibrate(device,strength*650,strength*420,durationMs)) return;
#endif
#endif
	rumbleUntil = durationMs ? SDL_GetTicks()+durationMs : 0;
}

void InputManager::shutdown()
{
	rumble(0,0);
#ifndef __EMSCRIPTEN__
	if(rumbleLibrary) SDL_UnloadObject(rumbleLibrary);
	rumbleLibrary = nullptr;
#endif
	if (joystick != NULL)
	{
		if (SDL_WasInit(SDL_INIT_JOYSTICK))
			SDL_JoystickClose(joystick);
		joystick = NULL;
	}
	keyboard = NULL;
}

void InputManager::update()
{
	if(rumbleUntil && Sint32(SDL_GetTicks()-rumbleUntil) >= 0)
	{
#ifdef _WIN32
		rumble(0,0);
#endif
		rumbleUntil = 0;
	}
	SDL_Event event;

	std::memset(keyDown, 0, sizeof(keyDown));
	std::memset(keyUp, 0, sizeof(keyUp));
	std::memset(mouseDown, 0, sizeof(mouseDown));
	std::memset(mouseUp, 0, sizeof(mouseUp));
	std::memset(joyButtonState, 0, sizeof(joyButtonState));
	std::memset(joyButtonUp, 0, sizeof(joyButtonUp));

	mouse = SDL_GetMouseState(NULL, NULL);
	keyboard = SDL_GetKeyState(NULL);

	while(SDL_PollEvent(&event))
	{
		switch (event.type)
		{
			case SDL_KEYDOWN:
				// Alt+Enter alterna a tela cheia. O evento nao vira um ENTER
				// normal para nao iniciar o jogo sem querer no menu.
				if ((event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER)
					&& (event.key.keysym.mod & KMOD_ALT))
				{
					if (!altEnterDown)
						fullscreenToggle = true;
					altEnterDown = true;
				}
				else if (event.key.keysym.sym >= 0 && event.key.keysym.sym < N_KEYS)
					keyDown[event.key.keysym.sym] = true;
				break;
			case SDL_KEYUP:
				if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER)
					altEnterDown = false;
				if (event.key.keysym.sym >= 0 && event.key.keysym.sym < N_KEYS)
					keyUp[event.key.keysym.sym] = true;
				break;
			case SDL_MOUSEMOTION:
				mouseX = event.motion.x;
				mouseY = event.motion.y;
				break;
			case SDL_MOUSEBUTTONDOWN:
				mouseX = event.button.x;
				mouseY = event.button.y;
				if (event.button.button < N_MOUSE_BUTTONS)
					mouseDown[event.button.button] = true;
				break;
			case SDL_MOUSEBUTTONUP:
				if (event.button.button < N_MOUSE_BUTTONS)
					mouseUp[event.button.button] = true;
				break;
			case SDL_JOYBUTTONDOWN:
				if (event.jbutton.button < N_JOY_BUTTONS)
					joyButtonState[event.jbutton.button] = true;
				break;
			case SDL_JOYBUTTONUP:
				if (event.jbutton.button < N_JOY_BUTTONS)
					joyButtonUp[event.jbutton.button] = true;
				break;
			case SDL_QUIT:
				quit = true;
				break;
		}
	}
}

bool InputManager::isKeyDown(int key) const
{
	return key >= 0 && key < N_KEYS && keyDown[key];
}

bool InputManager::isKeyUp(int key) const
{
	return key >= 0 && key < N_KEYS && keyUp[key];
}

bool InputManager::isKeyPressed(int key) const
{
	return keyboard != NULL && key >= 0 && key < N_KEYS && keyboard[key] != 0;
}

bool InputManager::isMouseDown(int button) const
{
	return button >= 0 && button < N_MOUSE_BUTTONS && mouseDown[button];
}

bool InputManager::isMouseUp(int button) const
{
	return button >= 0 && button < N_MOUSE_BUTTONS && mouseUp[button];
}

// "Pressionado agora": o press event chegou neste frame.
bool InputManager::isMousePressed(Uint8 button) const
{
	return button < N_MOUSE_BUTTONS && mouseDown[button];
}

// "Segurado": estado atual do botão (polling da SDL, não eventos).
bool InputManager::isMouseHeld(Uint8 button) const
{
	return button >= 1 && button <= 8 && (mouse & SDL_BUTTON(button));
}

int InputManager::mousePosX() const
{
	return mouseX;
}

int InputManager::mousePosY() const
{
	return mouseY;
}

bool InputManager::isMouseInside(SDL_Rect *rect) const
{
	if (!rect)
		return false;
	return mouseX >= rect->x && mouseX <= rect->x + rect->w &&
	       mouseY >= rect->y && mouseY <= rect->y + rect->h;
}

// Tenta abrir o joystick 0 sob demanda (hotplug: conectado depois do inicio).
static SDL_Joystick* abrirJoystickSePreciso(SDL_Joystick *atual)
{
	if(atual != NULL || !SDL_WasInit(SDL_INIT_JOYSTICK) || SDL_NumJoysticks() <= 0)
		return atual;
	SDL_Joystick *joy = SDL_JoystickOpen(0);
	if(joy != NULL)
		SDL_JoystickEventState(SDL_ENABLE);
	return joy;
}

float InputManager::getJoyAxisRaw(int axis)
{
	if(axis < 0 || axis > 1)
		return 0.0f;
	joystick = abrirJoystickSePreciso(joystick);
	if(joystick == NULL)
		return 0.0f;
	Sint16 v = SDL_JoystickGetAxis(joystick, axis);
	float f = static_cast<float>(v) / 32768.0f;
	if(f > 1.0f)
		f = 1.0f;
	if(f < -1.0f)
		f = -1.0f;
	// Zona morta (~24% do curso).
	if(f > -0.24f && f < 0.24f)
		return 0.0f;
	return f;
}

bool InputManager::isJoyDown(int button) const
{
	return button >= 0 && button < N_JOY_BUTTONS && joyButtonState[button];
}

bool InputManager::isJoyUp(int button) const
{
	return button >= 0 && button < N_JOY_BUTTONS && joyButtonUp[button];
}

bool InputManager::isJoyHeld(int button)
{
	if(button < 0 || button >= N_JOY_BUTTONS)
		return false;
	joystick = abrirJoystickSePreciso(joystick);
	if(joystick == NULL)
		return false;
	return SDL_JoystickGetButton(joystick, button) != 0;
}

bool InputManager::quitGame() const
{
	return quit;
}

bool InputManager::consumeFullscreenToggle()
{
	bool requested = fullscreenToggle;
	fullscreenToggle = false;
	return requested;
}

void InputManager::injectKeyDown(int key, bool down)
{
	if (key >= 0 && key < N_KEYS)
		keyDown[key] = down;
}

void InputManager::injectMouseDown(int button, bool down)
{
	if (button >= 0 && button < N_MOUSE_BUTTONS)
		mouseDown[button] = down;
}

void InputManager::injectJoyDown(int button, bool down)
{
	if (button >= 0 && button < N_JOY_BUTTONS)
		joyButtonState[button] = down;
}
