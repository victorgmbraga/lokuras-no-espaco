/*
 * FollowerObject.cpp
 *
 *  Created on: 31/05/2013
 *      Author: Victor
 */

#include "FollowerObject.h"
#include "Camera.h"
#include <cmath>

FollowerObject::FollowerObject(Sprite* sprite, float x, float y):
	GameObject(x, y, sprite ? static_cast<float>(sprite->getRenderWidth()) : 0.0f,
	           sprite ? static_cast<float>(sprite->getRenderHeight()) : 0.0f)
{
	this->sprite = sprite;
	speedX = 0;
	speedY = 0;
	deltaX = 0;
	deltaY = 0;
	autonomous = false;
	target = NULL;
	chaseSpeed = 0;
	hp = UFO_MAX_HP;
	maxHp = UFO_MAX_HP;
	renderOffsetX = 0;
	renderOffsetY = 0;
}

void FollowerObject::setAutonomous(bool value)
{
	autonomous = value;
}

void FollowerObject::setChaseTarget(GameObject* target)
{
	this->target = target;
}

void FollowerObject::setChaseSpeed(float speed)
{
	chaseSpeed = speed;
}

void FollowerObject::setHitbox(float width, float height)
{
	if (!sprite)
		return;
	float spriteW = static_cast<float>(sprite->getRenderWidth());
	float spriteH = static_cast<float>(sprite->getRenderHeight());

	if(width <= 0 || height <= 0 || width > spriteW || height > spriteH)
		return;

	float centerX = x + w/2;
	float centerY = y + h/2;

	w = width;
	h = height;
	x = centerX - w/2;
	y = centerY - h/2;

	renderOffsetX = (spriteW - w) / 2;
	renderOffsetY = (spriteH - h) / 2;
}

bool FollowerObject::isAutonomous() const
{
	return autonomous;
}

void FollowerObject::update(int dt)
{
	if(autonomous)
	{
		if(target)
		{
			float tx = target->x + target->w/2 - (x + w/2);
			float ty = target->y + target->h/2 - (y + h/2);
			float dist = sqrtf(tx*tx + ty*ty);

			if(dist > 2.0f)
			{
				float passo = chaseSpeed * dt;
				if(passo > dist)
					passo = dist;
				x += tx / dist * passo;
				y += ty / dist * passo;
			}
		}
		return;
	}

	if(InputManager::getInstance().isMouseDown(3))
	{
		int mousePosX = InputManager::getInstance().mousePosX();
		int mousePosY = InputManager::getInstance().mousePosY();
		float cameraX = Camera::getInstance().getX();
		float cameraY = Camera::getInstance().getY();

		enqueueCommand(mousePosX + cameraX - w/2, mousePosY + cameraY - h/2);
	}

	if(!xCoordinatesQueue.empty() && !yCoordinatesQueue.empty())
	{
		if(deltaX == 0.0f)
			deltaX = xCoordinatesQueue.front() - x;
		if(deltaY == 0.0f)
			deltaY = yCoordinatesQueue.front() - y;

		speedX = FOLLOW_SPEED * deltaX * dt;
		speedY = FOLLOW_SPEED * deltaY * dt;

		float cap = FOLLOW_MAX * dt;
		if(speedX > cap) speedX = cap;
		if(speedX < -cap) speedX = -cap;
		if(speedY > cap) speedY = cap;
		if(speedY < -cap) speedY = -cap;

		bool doneX = (deltaX >= 0 && x >= xCoordinatesQueue.front()) || (deltaX <= 0 && x <= xCoordinatesQueue.front());
		bool doneY = (deltaY >= 0 && y >= yCoordinatesQueue.front()) || (deltaY <= 0 && y <= yCoordinatesQueue.front());
		if(doneX && doneY)
		{
			x = xCoordinatesQueue.front();
			y = yCoordinatesQueue.front();

			xCoordinatesQueue.pop();
			yCoordinatesQueue.pop();

			speedX = speedY = deltaX = deltaY = 0;
		}
		else
		{
			if (!doneX) x += speedX;
			if (!doneY) y += speedY;
		}
	}
}

void FollowerObject::render(float cameraX, float cameraY)
{
	if(sprite)
		sprite->render(static_cast<int>(x - cameraX - renderOffsetX),
		               static_cast<int>(y - cameraY - renderOffsetY));
}

void FollowerObject::renderQueueLines(float cameraX, float cameraY) const
{
	std::queue<float> auxX(xCoordinatesQueue);
	std::queue<float> auxY(yCoordinatesQueue);

	float curX = this->x + w/2;
	float curY = this->y + h/2;

	while(!auxX.empty() && !auxY.empty())
	{
		float destX = auxX.front() + w/2;
		float destY = auxY.front() + h/2;

		SDLBase::drawLine(static_cast<int>(curX - cameraX), static_cast<int>(curY - cameraY),
		                  static_cast<int>(destX - cameraX), static_cast<int>(destY - cameraY), 0xFFFFFF, 1);

		curX = destX;
		curY = destY;

		auxX.pop();
		auxY.pop();
	}
}

void FollowerObject::enqueueCommand(float x, float y)
{
	xCoordinatesQueue.push(x);
	yCoordinatesQueue.push(y);
}
