#ifndef HANGAR_H
#define HANGAR_H

#include "GameSettings.h"
#include <algorithm>
#include <array>
#include <cstdio>

// Indices permanentes no save. Zero sempre indica o equipamento original.
struct Hangar
{
	enum Category { HULL, STARTER, PAINT, SIGNAL, CONTRACT, LOGS };
	enum Ship { HYPERION, VESPER, ATLAS };
	enum Contract { STANDARD, SIEGE, VACUUM };
	int scrap = 0, owned = 0, logs = 0;
	// Cada contato guarda a última escolha. Zero indica primeiro encontro.
	std::array<int,3> contacts{};
	static const char *shipName(int i)
	{
		static const char *names[] = {"Hyperion","Vesper","Atlas"};
		return (i >= 0 && i < 3) ? names[i] : names[0];
	}
	static const char *contractName(int i)
	{
		static const char *names[] = {"Expedição livre","Cerco","Vácuo"};
		return (i >= 0 && i < 3) ? names[i] : names[0];
	}
	std::array<int, LOGS> equipped{};
	static int cost(int category, int item)
	{
		static const int prices[LOGS] = {12,8,5,6,4};
		if(category < 0 || category >= LOGS || item <= 0 || item > 2) return 0;
		return prices[category];
	}
	bool unlocked(int category, int item) const
	{
		if(item < 0 || item > 2) return false;
		if(category == LOGS) return (logs & (1 << item)) != 0;
		if(category < 0 || category >= LOGS) return false;
		return !item || (owned & (1 << (category*2+item-1))) != 0;
	}
	bool equip(int category, int item)
	{
		if(category < 0 || category >= LOGS || item < 0 || item > 2) return false;
		if(!unlocked(category,item))
		{
			int price = cost(category,item);
			if(scrap < price) return false;
			scrap -= price;
			owned |= 1 << (category*2+item-1);
		}
		equipped[category] = item;
		return true;
	}
	int active(Category c) const
	{
		if(c == LOGS) return 0;
		if(c != PAINT && (GameSettings::daily() || GameSettings::gameMode() != MODE_JOURNEY)) return 0;
		return equipped[c];
	}
	int reward(int sector, int ufos, bool won, int seconds, int trade = 0)
	{
		if(ufos) logs |= 1;
		if(sector >= 3) logs |= 2;
		if(sector && won) logs |= 4;
		int earned = 1 + (std::min)(seconds/30,6) + (std::min)(ufos,8) + (won ? 3 : 0);
		if(sector) earned += 2*(sector-1) + (won ? 5 : 0);
		if(active(CONTRACT)) earned += earned/2;
		earned = (std::max)(0,(std::min)(earned+trade,999999-scrap));
		scrap += earned;
		return earned;
	}
	void write(FILE *f) const
	{
		fprintf(f,"scrap=%d\nowned=%d\nlogs=%d\n",scrap,owned,logs);
		for(int i = 0; i < 3; ++i) fprintf(f,"contact%d=%d\n",i,contacts[i]);
		for(int i = 0; i < LOGS; ++i) fprintf(f,"equip%d=%d\n",i,equipped[i]);
	}
	void validate()
	{
		scrap = (std::max)(0,(std::min)(999999,scrap));
		owned = (std::max)(0,owned) & ((1 << (LOGS*2))-1);
		logs = (std::max)(0,logs) & 7;
		for(int i = 0; i < 3; ++i)
			if(contacts[i] < 0 || contacts[i] > (i == 0 ? 5 : 4)) contacts[i] = 0;
		for(int i = 0; i < LOGS; ++i)
			if(equipped[i] < 0 || equipped[i] > 2 || !unlocked(i,equipped[i])) equipped[i] = 0;
	}
};
#endif
