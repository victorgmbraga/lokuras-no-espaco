/*
 * GameSettings.h
 *
 *  Created on: 20/10/2026
 *      Author: Victor
 *
 *  Configuracao global da sessao: dificuldade escolhida no menu e seed da
 *  partida (linha de comando --seed N / --daily no desktop e no navegador).
 *  Header-only: acessores estaticos com "magic statics" do C++11.
 */

#ifndef GAMESETTINGS_H_
#define GAMESETTINGS_H_

#define DIF_FACIL   0
#define DIF_NORMAL  1
#define DIF_DIFICIL 2
#define DIF_QTD     3

#define MODE_TRAV 0 // travessia: alcance a Terra (modo classico)
#define MODE_PTS  1 // pontos: sobreviva 3:00 sem Terra (score attack)

#define MODE_JOURNEY 2
constexpr int MODE_COUNT = 3;
constexpr int SURVIVAL_MS = 180000;

class GameSettings
{
	public:
		// 0 = facil, 1 = normal, 2 = dificil (mudado com 1/2/3 no menu).
		static int& difficulty()   { static int v = DIF_NORMAL; return v; }

		// 0 = travessia, 1 = pontos, 2 = jornada (teclas 4/5/6).
		static int& gameMode()   { static int v = MODE_JOURNEY; return v; }

		static const char* modeName(int m)
		{
			if(m == MODE_JOURNEY) return "JORNADA";
			if(m == MODE_PTS)
				return "PONTOS";
			return "TRAVESSIA";
		}

		// Seed informada por --seed (0 = nenhuma). --daily usa o dia atual.
		static unsigned int& seed()  { static unsigned int v = 0; return v; }
		static bool& invalidCode() { static bool v = false; return v; }
		static bool& daily()       { static bool v = false; return v; }

		static const char* difficultyName(int d)
		{
			if(d == DIF_FACIL)
				return "FACIL";
			if(d == DIF_DIFICIL)
				return "DIFICIL";
			return "NORMAL";
		}

		static int safeDifficulty()
		{
			int d = difficulty();
			if(d < DIF_FACIL) return DIF_FACIL;
			if(d >= DIF_QTD) return DIF_DIFICIL;
			return d;
		}

		// Multiplicadores por dificuldade (index = safeDifficulty()).
		static float planetSpawnMult()  { static const float v[3] = {1.3f, 1.0f, 0.72f}; return v[safeDifficulty()]; }
		static float damageMult()       { static const float v[3] = {0.75f, 1.0f, 1.3f}; return v[safeDifficulty()]; }
		// Assistencia de voo compartilhada entre tentativas da sessao.
		static bool& assist() { static bool v = true; return v; }
		// Flash reduzido (tecla F): sem piscadas de alerta (acessibilidade).
		static bool& reduceFlash()   { static bool v = false; return v; }
		static float chaseMult()        { static const float v[3] = {0.88f, 1.0f, 1.15f}; return v[safeDifficulty()]; }
		static float enemyShotMult()    { static const float v[3] = {1.3f, 1.0f, 0.78f}; return v[safeDifficulty()]; }
		// Dano do tiro inimigo (chefe e torres) por dificuldade.
		static int enemyShotDamage()    { static const int v[3] = {6, 8, 10}; return v[safeDifficulty()]; }
		static int ufoBaseHp()          { static const int v[3] = {14, 20, 28}; return v[safeDifficulty()]; }
		static int ufoHpPerWave()       { static const int v[3] = {6, 10, 14}; return v[safeDifficulty()]; }
		static int turretCount()        { static const int v[3] = {2, 4, 6}; return v[safeDifficulty()]; }
		static float fuelDrainPerSec()  { static const float v[3] = {0.5f, 0.8f, 1.3f}; return v[safeDifficulty()]; }
};

#endif /* GAMESETTINGS_H_ */
