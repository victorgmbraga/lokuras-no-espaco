#ifndef GAME_RANDOM_H
#define GAME_RANDOM_H

#include <random>

// A sequencia de rand() depende da biblioteca C da plataforma. A engine
// padronizada mantem as mesmas escolhas no desktop e no WebAssembly.
inline std::minstd_rand& gameRandom()
{
	static std::minstd_rand engine;
	return engine;
}

// Resultado com sinal para expressoes de deriva como (valor % 200) - 100.
inline int nextRandom()
{
	return static_cast<int>(gameRandom()());
}

#endif
