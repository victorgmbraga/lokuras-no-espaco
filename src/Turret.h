/*
 * Turret.h
 *
 *  Created on: 20/10/2026
 *      Author: Victor
 *
 *  Torreta fixa ancorada nos paineis solidos do mapa. Aponta para a nave e
 *  atira quando ela esta ao alcance (a linha de tiro e bloqueada por tiles).
 *  A cadencia, o alvo e os tiros vivem no StateGame; aqui so o objeto.
 */

#ifndef TURRET_H_
#define TURRET_H_

#include "GameObject.h"
#include "Sprite.h"
#include <memory>

class Turret: public GameObject
{
	private:
		std::unique_ptr<Sprite> sprite;

		Turret(const Turret&) = delete;
		Turret& operator=(const Turret&) = delete;
	public:
		int hp;         // 2 tiros para destruir
		int cooldown;   // ms ate o proximo disparo
		float angle;    // graus, usado no rotoZoom da sprite (cano para cima em 0)

		Turret(std::unique_ptr<Sprite> ownedSprite, float x, float y);
		virtual ~Turret() {}
		void update(int dt) override;
		void render(float cameraX, float cameraY) override;
		void aimAt(float targetX, float targetY);
};

#endif /* TURRET_H_ */
