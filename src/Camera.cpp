/*
 * Camera.cpp
 *
 *  Created on: 28/05/2013
 *      Author: Victor
 */

#include "Camera.h"
#include <cmath>

Camera::Camera(float x, float y, GameObject *bindObject)
{
	this->x = x;
	this->y = y;
	this->bindObject = bindObject;
	this->boundW = 0;
	this->boundH = 0;
	this->hasBounds = false;
}

Camera& Camera::getInstance()
{
	static Camera instance;
	return instance;
}

void Camera::update(int dt, float focusX, float focusY, float weight)
{
	// Se a câmera está associada com um GameObject, persegue o centro
	// dele com lookahead na direcao da velocidade (antecipa a acao) e
	// aproximacao suave (sem solavanco a cada frame).
	if(bindObject)
	{
		float vx = bindObject->getVelX(), vy = bindObject->getVelY();
		float speed = sqrtf(vx*vx + vy*vy);
		float extra = WORLD_BUFFER_W - SCREEN_W;
		if(hasBounds)
			extra = fmaxf(0, fminf(extra, boundW - SCREEN_W));
		float target = extra * fmaxf(weight, fminf(1, speed / 0.54f));
		widen += (target - widen) * (1 - expf(-dt / 280.0f));

		// Limita a antecipacao durante o impulso para nao perder a nave.
		float lead = fminf(350, 158 / fmaxf(speed, 0.01f));
		float alvoX = bindObject->x + bindObject->w/2 - width()/2 + vx * lead;
		float alvoY = bindObject->y + bindObject->h/2 - height()/2 + vy * lead;
		if(weight > 0)
		{
			float sx = bindObject->x+bindObject->w/2, sy = bindObject->y+bindObject->h/2;
			alvoX += weight*(sx-width()/2+fmaxf(-215,fminf(215,(focusX-sx)*.45f))-alvoX);
			alvoY += weight*(sy-height()/2+fmaxf(-115,fminf(115,(focusY-sy)*.45f))-alvoY);
		}
		float k = 1 - expf(-dt * 0.006f);
		x += (alvoX - x) * k;
		y += (alvoY - y) * k;

		clampToBounds();
	}
	// Senão, atualiza a câmera de acordo com as setas do teclado.
	// (usada livremente apos o fim da partida)
	else
	{
		InputManager &im = InputManager::getInstance();

		if(im.isKeyPressed(SDLK_UP))
			y -= CAMERA_SPEED * dt;
		if(im.isKeyPressed(SDLK_DOWN))
			y += CAMERA_SPEED * dt;
		if(im.isKeyPressed(SDLK_LEFT))
			x -= CAMERA_SPEED * dt;
		if(im.isKeyPressed(SDLK_RIGHT))
			x += CAMERA_SPEED * dt;

		clampToBounds();
	}
}

void Camera::bind(GameObject* bindObject)
{
	this->bindObject = bindObject;
	widen = 0;

	// Encaixe imediato no alvo (sem deslizar da origem): a suavizacao
	// vale para o movimento, nao para a troca de estado.
	if(bindObject)
	{
		x = bindObject->x - SCREEN_W/2 + bindObject->w/2;
		y = bindObject->y - SCREEN_H/2 + bindObject->h/2;
		clampToBounds();
	}
}

void Camera::unBind()
{
	bindObject = NULL;
}

void Camera::setBounds(int w, int h)
{
	boundW = w;
	boundH = h;
	hasBounds = true;
	clampToBounds();
}

void Camera::clearBounds()
{
	hasBounds = false;
}

void Camera::clampToBounds()
{
	if(!hasBounds)
		return;

	// Mundo menor que a tela: centraliza (mostra as bordas como antes).
	if(boundW <= width())
		x = (boundW - width()) / 2.0f;
	else if(x < 0)
		x = 0;
	else if(x > boundW - width())
		x = (float)(boundW - width());

	if(boundH <= height())
		y = (boundH - height()) / 2.0f;
	else if(y < 0)
		y = 0;
	else if(y > boundH - height())
		y = (float)(boundH - height());
}
