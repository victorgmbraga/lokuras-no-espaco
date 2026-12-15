/*
 * TileMap.cpp
 *
 *  Created on: 13/05/2013
 *      Author: Victor
 */

#include "TileMap.h"

namespace
{
void resizeMatrix(std::vector<std::vector<std::vector<int>>> &matrix, int w, int h, int l)
{
	matrix.clear();
	if (w <= 0 || h <= 0 || l <= 0)
		return;
	matrix.assign(static_cast<size_t>(w),
	              std::vector<std::vector<int>>(static_cast<size_t>(h),
	                                            std::vector<int>(static_cast<size_t>(l), 0)));
}
}

TileMap::TileMap(int mapWidth, int mapHeight, int mapLayers, TileSet* tileSet)
{
	this->mapWidth = mapWidth > 0 ? mapWidth : 0;
	this->mapHeight = mapHeight > 0 ? mapHeight : 0;
	this->mapLayers = mapLayers > 0 ? mapLayers : 0;
	this->tileSet = tileSet;

	resizeMatrix(tileMatrix, this->mapWidth, this->mapHeight, this->mapLayers);
}

TileMap::TileMap(const std::string &mapa, TileSet* tileSet)
{
	this->tileSet = tileSet;
	mapWidth = 0;
	mapHeight = 0;
	mapLayers = 0;
	load(mapa);
}

void TileMap::load(const std::string &mapPath)
{
	std::ifstream map(mapPath.c_str());
	std::string value;

	if(!map.is_open())
	{
		std::cerr << "TileMap::load: nao foi possivel abrir o mapa '" << mapPath << "'" << std::endl;
		return;
	}

	std::getline(map, value, ',');
	mapWidth = atoi(value.c_str());
	std::getline(map, value, ',');
	mapHeight = atoi(value.c_str());
	std::getline(map, value, ',');
	mapLayers = atoi(value.c_str());

	if (mapWidth <= 0 || mapHeight <= 0 || mapLayers <= 0)
	{
		mapWidth = mapHeight = mapLayers = 0;
		tileMatrix.clear();
		return;
	}

	resizeMatrix(tileMatrix, mapWidth, mapHeight, mapLayers);

	for(int i = 0; i < mapLayers; ++i)
		for(int j = 0; j < mapWidth; ++j)
			for(int k = 0; k < mapHeight; ++k)
			{
				if (!std::getline(map, value, ','))
					break;
				tileMatrix[j][k][i] = atoi(value.c_str());
			}
	map.close();
}

void TileMap::setTileSet(TileSet* tileSet)
{
	this->tileSet = tileSet;
}

bool TileMap::inBounds(int x, int y, int z) const
{
	return x >= 0 && x < mapWidth && y >= 0 && y < mapHeight && z >= 0 && z < mapLayers;
}

int& TileMap::at(int x, int y, int z)
{
	return tileMatrix[x][y][z];
}

bool TileMap::solidAt(float x, float y) const
{
	if(mapLayers < 2)
		return false;

	if(x < 0.0f || y < 0.0f)
		return false;

	int tx = static_cast<int>(x / TILE_SIZE);
	int ty = static_cast<int>(y / TILE_SIZE);

	if(tx >= mapWidth || ty >= mapHeight)
		return false;

	return tileMatrix[tx][ty][1] != 0;
}

void TileMap::render(float cameraX, float cameraY)
{
	if (tileSet == NULL || mapWidth <= 0 || mapHeight <= 0 || mapLayers <= 0)
		return;

	int tileWidth = tileSet->getTileWidth();
	int tileHeight = tileSet->getTileHeight();
	SDL_Surface *screen = SDLBase::getScreen();
	if (!screen)
		return;

	// A camada decorativa dos mapas aleatorios cedeu lugar a nebulosa.
	for (int i = mapLayers == 2 ? 1 : 0; i < mapLayers; i++)
		for (int j = 0; j < mapWidth; j++)
			for (int k = 0; k < mapHeight; k++)
			{
				int index = tileMatrix[j][k][i];
				if (index > 0)
				{
					float posX = j * tileWidth - cameraX * scrollFactor(i, mapLayers);
					float posY = k * tileHeight - cameraY * scrollFactor(i, mapLayers);

					if(posX > screen->w || posY > screen->h ||
					   posX < -tileWidth || posY < -tileHeight)
						continue;

					tileSet->render(index - 1, posX, posY);
				}
			}
}

int TileMap::width() const
{
	return mapWidth;
}

int TileMap::height() const
{
	return mapHeight;
}

int TileMap::layers() const
{
	return mapLayers;
}
