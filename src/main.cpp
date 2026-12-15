/*
 * main.cpp
 *
 *  Created on: 16/04/2013
 *      Author: Victor
 */

#include "StateManager.h"
#include "GameSettings.h"
#include "FlightLog.h"
#include <cstdlib>
#include <cstring>

int main(int argc, char *argv[])
{
	// Argumentos opcionais (desktop e web via Module.arguments):
	//   --seed N   gera o mapa/posicoes com a semente N (mesma seed = mesmo mundo)
	//   --daily    usa o numero do dia como semente (desafio diario igual para todos)
	for(int i = 1; i < argc; ++i)
	{
		if(!strcmp(argv[i], "--seed") && i + 1 < argc)
			GameSettings::seed() = static_cast<unsigned int>(atoi(argv[++i]));
		else if(!strcmp(argv[i], "--code") && i+1 < argc)
		{
			FlightCode code;
			if(!code.parse(argv[++i]) || !code.apply())
			{
				std::cerr << "Código de voo inválido ou desafio encerrado." << std::endl;
				GameSettings::invalidCode() = true;
			}
			else if(i+2 < argc && !strcmp(argv[i+1],"--target"))
			{
				i += 2;
				char *end = nullptr;
				long n = strtol(argv[i],&end,10);
				if(!*end && n > 0 && n <= 100000000) code.setGoal(int(n));
			}
		}
		else if(!strcmp(argv[i], "--daily"))
			GameSettings::daily() = true;
	}

	StateManager manager;
	manager.run();
	return 0;
}
