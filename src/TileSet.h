/*
 * TileSet.h
 *
 *  Created on: 13/05/2013
 *      Author: Victor
 */

#ifndef TILESET_H_
#define TILESET_H_

#include "Sprite.h"
#include <memory>
#include <string>
#include <vector>

class TileSet
{
	private:
		int tileWidth, tileHeight;
		int columns; // tiles na horizontal
		int lines;   // tiles na vertical
		std::unique_ptr<Sprite> tileSet;
		std::vector<std::unique_ptr<Sprite>> vTiles;

		TileSet(const TileSet&) = delete;
		TileSet& operator=(const TileSet&) = delete;
	public:
		TileSet(int tileWidth, int tileHeight, const std::string &filePath);
		TileSet(const std::string &filePath, int lines, int columns);
		TileSet(int tileWidth, int tileHeight);
		TileSet(int tileWidth, int tileHeight, Sprite *owned);
		virtual ~TileSet() {}
		void addTile(const std::string &filePath);
		void render(int index, float posX, float posY);
		bool usingSingleFile() const;
		int getTileWidth() const;
		int getTileHeight() const;
		// Quantidade total de tiles da imagem (usada pelo mapa aleatorio).
		int getTileCount() const;
};

#endif /* TILESET_H_ */
