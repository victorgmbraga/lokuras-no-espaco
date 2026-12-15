/*
 * TileMap.h
 *
 *  Created on: 13/05/2013
 *      Author: Victor
 */

#ifndef TILEMAP_H_
#define TILEMAP_H_

// Pontos usa o tamanho base. Na Travessia, a distancia extra permite
// que o escudo inicial expire antes da aproximacao final.
constexpr int RACE_EXTRA_TILES = 4;
#define TILEMAP_MIN_SIZE 18
#define TILEMAP_MAX_SIZE 22
#define TILE_SIZE 75

#include "TileSet.h"
#include <fstream>
#include <iostream>
#include <stdlib.h>
#include <string>
#include <vector>

class TileMap
{
	private:
		std::vector<std::vector<std::vector<int>>> tileMatrix;
		TileSet *tileSet;
		int mapWidth, mapHeight, mapLayers;

	public:
		TileMap(int mapWidth, int mapHeight, int mapLayers = 1, TileSet* tileSet = NULL);
		TileMap(const std::string &mapa, TileSet* tileSet = NULL);
		void load(const std::string &mapPath);
		void setTileSet(TileSet* tileSet);
		int& at(int x, int y, int z = 0);
		bool inBounds(int x, int y, int z = 0) const;
		const std::vector<std::vector<std::vector<int>>>& cells() const { return tileMatrix; }
		// Colisao com o mapa: a camada 1 anda 1:1 com a camera (mesma "escala"
		// dos objetos do mundo), entao os tiles dela sao solidos para tiros,
		// planetas e linha de visada. A nave atravessa (nao ha colisao com a
		// nave). Fora do mapa (ou com uma camada so) nao ha obstaculo.
		bool solidAt(float x, float y) const;
		static float scrollFactor(int layer, int layers)
		{
			return 0.25f + 0.75f * (layer + 1) / layers;
		}
		void render(float cameraX = 0.0, float cameraY = 0.0);
		int width() const;
		int height() const;
		int layers() const;
};

#endif /* TILEMAP_H_ */
