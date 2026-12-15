/*
 * AccObject.h
 *
 *  Created on: 09/06/2013
 *      Author: Victor
 */

#ifndef ACCOBJECT_H_
#define ACCOBJECT_H_

#define PI 3.14159265f

// Fisica em tempo REAL: velocidade em px/ms, aceleracao em px/ms^2,
// rotacao em graus/ms (tudo multiplicado pelo dt do frame).
#define MAX_SPEED      0.35f
#define ACCELERATION   0.001f
#define DASH_MS        160
#define DASH_RECHARGE  2200
#define ROTATION_SPEED 0.15f

// Power-up de turbo (aplicado no StateGame).
#define BOOST_MULT 1.6f
#define BOOST_TIME 5000

// Zona morta do analogico do gamepad (mesmos ~24% do InputManager).
#define JOY_DEAD 0.24f

#include "GameObject.h"
#include "Sprite.h"

class AccObject: public GameObject
{
	protected:
		Sprite *sprite;
		float vx, vy, throttle;
		float dashX, dashY;
		int dashTime, recharge, flybyMs;
		bool dashTriggered;
		float rotation;
		float boostMult;
		float engine = 1;
		int boostTime;   // ms restantes de turbo
		int shieldTime;  // ms restantes de escudo (imune a planetas/lua)
	public:
		int hp;
		AccObject(Sprite* sprite, float x, float y, float w, float h, int hp);
		virtual ~AccObject() {}
		void render(float cameraX, float cameraY) override;
		void update(int dt) override;
		void stop();
		void shortenDash(int ms) { recharge = ms < recharge ? recharge-ms : 0; }
		void rechargeDash() { recharge = 0; }
		bool consumeDash();
		void setEngine(float factor) { engine = factor; }
		float engineFactor() const { return engine; }
		void setVelocity(float newVx, float newVy) { vx = newVx; vy = newVy; }
		void setRotation(float deg) { rotation = deg; }
		void attract(const GameObject &body, float range, float strength, int dt, bool flyby = false);
		void constrain(int width, int height);
		int dashCooldown() const { return recharge; }
		bool dashing() const { return dashTime > 0; }
		float thrust() const { return throttle; }
		bool slingshot() const { return flybyMs > 0; }
		bool boosted() const { return boostTime > 0; }
		void setBoost(float mult, int durationMs);
		void setShield(int durationMs);
		int getShieldTime() const;
		float getRotation() const;
		bool isAccelerating() const;
		// Componentes da velocidade (px/ms) para o lookahead da Camera.
		virtual float getVelX() const override;
		virtual float getVelY() const override;
};

#endif /* ACCOBJECT_H_ */
