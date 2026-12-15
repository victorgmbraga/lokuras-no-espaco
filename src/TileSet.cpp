/*
 * TileSet.cpp
 *
 *  Created on: 13/05/2013
 *      Author: Victor
 */

#include "TileSet.h"

TileSet::TileSet(int tileWidth, int tileHeight, const std::string &filePath):
	TileSet(tileWidth, tileHeight, new Sprite(filePath)) {}

TileSet::TileSet(int tileWidth, int tileHeight, Sprite *owned):
	tileWidth(tileWidth > 0 ? tileWidth : 1),
	tileHeight(tileHeight > 0 ? tileHeight : 1),
	columns(0),
	lines(0),
	tileSet(owned)
{
	if (tileSet)
	{
		columns = tileSet->getWidth() / this->tileWidth;
		lines = tileSet->getHeight() / this->tileHeight;
	}
}

TileSet::TileSet(const std::string &filePath, int lines, int columns):
	tileWidth(1),
	tileHeight(1),
	columns(columns > 0 ? columns : 1),
	lines(lines > 0 ? lines : 1),
	tileSet(new Sprite(filePath))
{
	tileWidth = tileSet->getWidth() / this->columns;
	tileHeight = tileSet->getHeight() / this->lines;
}

TileSet::TileSet(int tileWidth, int tileHeight):
	tileWidth(tileWidth), tileHeight(tileHeight), columns(0), lines(0) {}

void TileSet::addTile(const std::string &filePath)
{
	if (!usingSingleFile())
		vTiles.emplace_back(new Sprite(filePath));
}

void TileSet::render(int index, float posX, float posY)
{
	if (index < 0)
		return;
	if (usingSingleFile())
	{
		if (columns <= 0 || index >= columns * lines)
			return;
		int indexLine = index / columns;
		int indexColumn = index % columns;

		int clipX = indexColumn * tileWidth;
		int clipY = indexLine * tileHeight;

		tileSet->clip(clipX, clipY, tileWidth, tileHeight);
		tileSet->render(static_cast<int>(posX), static_cast<int>(posY));
	}
	else if (static_cast<size_t>(index) < vTiles.size())
	{
		vTiles[index]->render(static_cast<int>(posX), static_cast<int>(posY));
	}
}

bool TileSet::usingSingleFile() const
{
	return tileSet != NULL;
}

int TileSet::getTileWidth() const
{
	return tileWidth;
}

int TileSet::getTileHeight() const
{
	return tileHeight;
}

int TileSet::getTileCount() const
{
	return columns * lines;
}
