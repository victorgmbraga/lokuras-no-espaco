/*
 * Camera.h
 *
 *  Created on: 28/05/2013
 *      Author: Victor
 */

#ifndef CAMERA_H_
#define CAMERA_H_

// Velocidade da camara livre em px/ms (tempo real, nao por frame).
#define CAMERA_SPEED 0.6f

class GameObject;

#include <stdlib.h>
#include "SDLBase.h"
#include "InputManager.h"
#include "GameObject.h"

class Camera
{
	private:
		float x, y;
		float widen = 0;
		GameObject *bindObject;
		int boundW, boundH;  // limites do mundo atual (px); sem limites = livre
		bool hasBounds;
		Camera(float x = 0, float y = 0, GameObject* bindObject = NULL);
		void clampToBounds();

		Camera(const Camera&) = delete;
		Camera& operator=(const Camera&) = delete;
	public:
		static Camera& getInstance();
		void update(int dt, float focusX = 0, float focusY = 0, float weight = 0);
		inline float getX() const { return x; }
		inline float getY() const { return y; }
		int width() const { return SCREEN_W + (int)(widen + 0.5f); }
		int height() const { return (width() * SCREEN_H + SCREEN_W/2) / SCREEN_W; }
		float scale() const { return (float)SCREEN_W / width(); }
		void bind(GameObject* bindObject);
		void unBind();
		void setBounds(int w, int h);
		void clearBounds();
};

#endif /* CAMERA_H_ */
