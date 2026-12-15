/*
 * AccObject.cpp
 *
 *  Created on: 09/06/2013
 *      Author: Victor
 */

#include "AccObject.h"
#include "GameSettings.h"
#include <algorithm>
#include <cmath>

AccObject::AccObject(Sprite *sprite, float x, float y, float w, float h, int hp): GameObject(x, y, w, h)
{
	this->sprite = sprite;
	stop();
	recharge = 0;
	rotation = 0;
	boostMult = 1.0f;
	boostTime = 0;
	shieldTime = 0;
	this->hp = hp;
}

void AccObject::render(float cameraX, float cameraY)
{
	if (sprite)
		sprite->render(static_cast<int>(x - cameraX), static_cast<int>(y - cameraY));
}

void AccObject::update(int dt)
{
	InputManager &im = InputManager::getInstance();

	float turn = im.getJoyAxisRaw(0);
	float pedal = -im.getJoyAxisRaw(1);
	if(im.isKeyPressed(SDLK_a) || im.isKeyPressed(SDLK_d))
		turn = static_cast<float>(im.isKeyPressed(SDLK_d) - im.isKeyPressed(SDLK_a));
	if(im.isKeyPressed(SDLK_w) || im.isKeyPressed(SDLK_s))
		pedal = static_cast<float>(im.isKeyPressed(SDLK_w) - im.isKeyPressed(SDLK_s));
	throttle = fabsf(pedal) > JOY_DEAD ? pedal : 0;
	if(fabsf(turn) > JOY_DEAD)
		rotation = remainderf(rotation - ROTATION_SPEED * turn * dt, 360);
	float fx = -sinf(rotation * PI/180), fy = -cosf(rotation * PI/180);

	// O impulso conserva a deriva e trava a direcao apenas no instante do toque.
	recharge = (std::max)(0, recharge - dt);
	if(!recharge && (im.isKeyDown(SDLK_LSHIFT) || im.isKeyDown(SDLK_RSHIFT) || im.isJoyDown(1)))
	{
		dashTime = DASH_MS;
		recharge = DASH_RECHARGE;
		dashX = fx * 0.72f;
		dashY = fy * 0.72f;
		dashTriggered = true;
	}

	// Em voo assistido, os propulsores laterais corrigem a deriva sob
	// aceleracao. Girar em voo livre nunca gira o vetor de velocidade.
	if(throttle)
	{
		float lateral = vx * fy - vy * fx;
		float correction = GameSettings::assist() ? 1 - expf(-0.008f * fabsf(throttle) * dt) : 0;
		float impulse = ACCELERATION * boostMult * engine * throttle * dt;
		vx += fx * impulse - fy * lateral * correction;
		vy += fy * impulse + fx * lateral * correction;
	}
	else
	{
		float drag = expf(-dt * (GameSettings::assist() ? 0.0026f : 0.00032f));
		vx *= drag;
		vy *= drag;
		if(vx*vx + vy*vy < 0.000004f)
			vx = vy = 0;
	}
	float speed = sqrtf(vx*vx + vy*vy);
	// A velocidade extra de uma rasante decai gradualmente na saida.
	float limit = MAX_SPEED * boostMult * engine + 0.08f * (flybyMs / 600.f);
	flybyMs = (std::max)(0, flybyMs-dt);
	if(speed > limit)
	{
		vx *= limit/speed;
		vy *= limit/speed;
	}

	int burst = (std::min)(dt, dashTime);
	x += vx * dt + dashX * burst;
	y += vy * dt + dashY * burst;
	dashTime -= burst;

	if (sprite)
		sprite->rotoZoom(rotation);

	// Timers dos power-ups (contam em tempo de partida).
	if(boostTime > 0)
	{
		boostTime -= dt;
		if(boostTime <= 0)
		{
			boostTime = 0;
			boostMult = 1.0f;
		}
	}
	if(shieldTime > 0)
		shieldTime -= dt;
}

void AccObject::stop()
{
	vx = vy = throttle = dashX = dashY = 0;
	dashTime = flybyMs = 0;
	dashTriggered = false;
}

bool AccObject::consumeDash()
{
	bool fired = dashTriggered;
	dashTriggered = false;
	return fired;
}

void AccObject::attract(const GameObject &body, float range, float strength, int dt, bool flyby)
{
	float dx = body.x + body.w/2 - x - w/2;
	float dy = body.y + body.h/2 - y - h/2;
	float d = sqrtf(dx*dx + dy*dy);
	if(d >= range || d < 1)
		return;
	// Campo radial suave, sem singularidade nem corte brusco na borda.
	// Passagem tangencial rapida: transfere momento na direcao de voo.
	// Aproximacao frontal, colisao e nave parada nao ativam a manobra.
	if(flyby && d > 88 && d < 175 && fabsf(vx*dy - vy*dx)/d > 0.26f)
	{
		float gain = 1 + 0.00075f * dt;
		vx *= gain;
		vy *= gain;
		flybyMs = 600;
	}
	float pull = strength * (1 - d / range) * dt / d;
	vx += dx * pull;
	vy += dy * pull;
}

void AccObject::constrain(int width, int height)
{
	// Cancela so o movimento que sairia do mapa. Preserva a tangente.
	const float margin = 64;
	float cx = x + w/2, cy = y + h/2;
	if((cx <= margin && vx < 0) || (cx >= width-margin && vx > 0)) vx = 0;
	if((cy <= margin && vy < 0) || (cy >= height-margin && vy > 0)) vy = 0;
	x = fmaxf(margin, fminf(width-margin, cx)) - w/2;
	y = fmaxf(margin, fminf(height-margin, cy)) - h/2;
}

void AccObject::setBoost(float mult, int durationMs)
{
	if(durationMs > 0 && mult > 1.0f)
	{
		boostMult = mult;
		boostTime = durationMs;
	}
	else
	{
		boostMult = 1.0f;
		boostTime = 0;
	}
}

void AccObject::setShield(int durationMs)
{
	shieldTime = durationMs > 0 ? durationMs : 0;
}

int AccObject::getShieldTime() const
{
	return shieldTime;
}

float AccObject::getRotation() const
{
	return rotation;
}

bool AccObject::isAccelerating() const
{
	return throttle != 0 || dashing();
}

float AccObject::getVelX() const
{
	return vx + (dashing() ? dashX : 0);
}

float AccObject::getVelY() const
{
	return vy + (dashing() ? dashY : 0);
}
