/*
 * Animation.cpp
 *
 *  Created on: 05/06/2013
 *      Author: Victor
 */

#include "Animation.h"

Animation::Animation(const std::string &filename, int frameTime, int n_sprites): Sprite(filename)
{
	this->frameTime = frameTime > 0 ? frameTime : 1;
	this->n_sprites = n_sprites > 0 ? n_sprites : 1;
	time = 0;
	oneShot = false;
	finished = false;

	clipRect.w = static_cast<Uint16>(surface->w / this->n_sprites);
	clipRect.h = static_cast<Uint16>(surface->h);
}

void Animation::update(int dt)
{
	// Animacao de uso unico terminada: congela no ultimo quadro e nao avanca.
	if (oneShot && finished)
		return;

	time += dt;
	int saltoFrame = time / frameTime;
	time = time % frameTime;

	int nextX = clipRect.x + clipRect.w * saltoFrame;

	// Em modo one-shot, para no ultimo quadro.
	if (oneShot)
	{
		int lastX = clipRect.w * (n_sprites - 1);
		if (nextX >= lastX)
		{
			nextX = lastX;
			finished = true;
		}
	}
	else if (surface->w > 0 && nextX >= surface->w)
		nextX = (nextX - surface->w) % surface->w;

	// Passa o novo X para clip() sem mutar clipRect antes, garantindo que
	// surfaceRotoZoom seja atualizada quando a animacao estiver rotacionada.
	clip(nextX, clipRect.y, clipRect.w, clipRect.h);
}

void Animation::setFrame(int frame)
{
	int nextX = clipRect.w * frame;
	if (surface->w > 0 && nextX >= surface->w)
		nextX = (nextX - surface->w) % surface->w;
	if (nextX < 0)
		nextX = 0;

	clip(nextX, clipRect.y, clipRect.w, clipRect.h);
}

void Animation::setFrameTime(int newTime)
{
	if (newTime > 0)
		frameTime = newTime;
}

int Animation::getFrameTime() const
{
	return frameTime;
}

void Animation::setOneShot(bool value)
{
	oneShot = value;
	if (oneShot)
		finished = false;
}

bool Animation::isFinished() const
{
	return oneShot && finished;
}

void Animation::restart()
{
	time = 0;
	finished = false;
	clip(0, clipRect.y, clipRect.w, clipRect.h);
}
