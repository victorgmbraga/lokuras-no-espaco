/*
 * Timer.cpp
 *
 *  Created on: 12/06/2013
 *      Author: Victor
 */

#include "Timer.h"

Timer::Timer()
{
	initialTime = 0;
	pauseTime = 0;
	paused = true;
}

Timer::~Timer()
{
}

void Timer::start()
{
	initialTime = static_cast<int>(SDL_GetTicks());
	paused = false;
}

void Timer::pause()
{
	if (paused)
		return;
	pauseTime = static_cast<int>(SDL_GetTicks());
	paused = true;
}

void Timer::resume()
{
	if (!paused)
		return;
	initialTime = static_cast<int>(SDL_GetTicks()) - (pauseTime - initialTime);
	paused = false;
}

int Timer::getTime()
{
	if(paused)
		return (pauseTime - initialTime);
	else
		return (static_cast<int>(SDL_GetTicks()) - initialTime);
}
