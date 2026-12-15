/*
 * PlayStats.h
 *
 *  Created on: 17/10/2026
 *      Author: Victor
 *
 *  Estatisticas de partida e recorde persistido (lokuras.rec). Formato v2:
 *  linhas "chave=valor" com recorde por dificuldade, contadores acumulados
 *  (planetas/UFO destruidos em todas as partidas) e conquistas. O formato
 *  antigo (um inteiro = melhor pontuacao) ainda e lido e vira recorde da
 *  dificuldade NORMAL. Header-only: usa "magic statics" do C++11.
 */

#ifndef PLAYSTATS_H_
#define PLAYSTATS_H_

#include <cstdlib>
#include <cstdio>
#include "GameRandom.h"
#include <cstring>
#include <ctime>
#include <map>
#include <string>
#include <vector>
#include "GameSettings.h"
#include "Hangar.h"
#include "FlightLog.h"

// No build WebAssembly o recorde vai para /save (IDBFS, montado e sincronizado
// com o IndexedDB pela pagina web/shell.html); no desktop continua sendo um
// arquivo ao lado do jogo.
#ifdef __EMSCRIPTEN__
#define PLAYSTATS_FILE "/save/lokuras.rec"

// Definida em web/compat/sdl12_web.cpp: pede a gravacao imediata do /save no
// IndexedDB depois que o recorde muda no disco virtual.
extern "C" void lokurasWebSincronizarSave(void);
#else
#define PLAYSTATS_FILE "lokuras.rec"
#endif

// Conquistas persistidas (indices de achFlags()).
#define ACH_EARTH  0 // alcancar a Terra (modo travessia)
#define ACH_HUNT   1 // destruir um UFO
#define ACH_50     2 // 50 planetas destruidos (somando todas as partidas)
#define ACH_NODMG  3 // vencer sem levar dano
#define ACH_MINUTE   4 // sobreviver ao primeiro minuto de Pontos
#define ACH_COMBO  5 // emendar combo x3 numa partida
#define ACH_SURV   6 // sobreviver 3 min no modo pontos
#define ACH_COUNT  7

class PlayStats
{
	public:
		// -1 = nenhum recorde ainda naquele modo e dificuldade.
		static int& bestScoreM(int mode, int diff)
		{
			static int v[MODE_COUNT][3] = { {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1} };
			if(mode < 0 || mode >= MODE_COUNT)
				mode = MODE_TRAV;
			if(diff < 0 || diff > 2)
				diff = DIF_NORMAL;
			return v[mode][diff];
		}

		// Compat: recorde da travessia (formato antigo do save).
		static int& bestScore(int diff)
		{
			return bestScoreM(MODE_TRAV, diff);
		}

		static int& lastSector() { static int sector = 0; return sector; }
		static bool& radioOn() { static bool enabled = true; return enabled; }
		static void toggleRadio()
		{
			radioOn() = !radioOn();
			writeFile();
		}
		static FlightLog& logbook() { static FlightLog book; return book; }
		static int& runWeek() { static int w; return w; }
		static void toggleGhost() { logbook().showGhost = !logbook().showGhost; writeFile(); }
		static Hangar& hangar() { static Hangar h; return h; }
		static bool& newLog() { static bool v = false; return v; }
		static int& lastScrap() { static int v = 0; return v; }
		static bool equip(int category, int item)
		{
			if(!hangar().equip(category,item)) return false;
			writeFile();
			return true;
		}

		static int& lastScore()     { static int v = 0; return v; }
		static int& lastTimeMs()    { static int v = 0; return v; }
		static int& lastDestroyed() { static int v = 0; return v; }
		static int& lastWave()      { static int v = 1; return v; }
		static int& lastCombo()     { static int v = 1; return v; }
		static bool& beatRecord()   { static bool v = false; return v; }

		static std::string& lastResult() { static std::string v; return v; }
		static bool& newTime() { static bool v; return v; }
		static unsigned& runSeed() { static unsigned v; return v; }
		static std::string& runDate() { static std::string v; return v; }

		// A data e a semente sao fixadas na largada, mesmo se o dia virar
		// durante a partida. O desafio prevalece sobre um --seed simultaneo.
		static void beginRun(bool retry)
		{
			static std::minstd_rand maps((unsigned)time(NULL));
			time_t now = time(NULL);
			runDate() = todayKey(now);
			runWeek() = FlightLog::weekKey(now);
			if(GameSettings::daily())
				runSeed() = (unsigned)atoi(runDate().c_str());
			else if(GameSettings::seed())
				runSeed() = GameSettings::seed();
			else if(!retry || !runSeed())
				runSeed() = maps();
			gameRandom().seed(runSeed());
			newTime() = false;
			lastResult().clear();
		}

		static int bestTime(unsigned seed)
		{
			auto it = times().find(timeKey(seed));
			return it == times().end() ? -1 : it->second;
		}

		static std::string raceTime(int ms)
		{
			if (ms < 0)
				ms = 0;
			char frac[8];
			snprintf(frac, sizeof(frac), ",%02d", ms / 10 % 100);
			return formatTime(ms) + frac;
		}

		static int& totalPlanets()  { static int v = 0; return v; }
		static int& totalUfos()     { static int v = 0; return v; }

		// Uma unica instancia do array (static de funcao inline e compartilhado
		// entre todas as traducoes).
		static bool* achFlags()
		{
			static bool flags[ACH_COUNT] = { false };
			return flags;
		}

		static bool ach(int i)
		{
			return (i >= 0 && i < ACH_COUNT) && achFlags()[i];
		}

		static const char* achName(int i)
		{
			switch(i)
			{
				case ACH_EARTH: return "ATERRISSAGEM";
				case ACH_HUNT:  return "CACADOR DE UFO";
				case ACH_50:    return "EXTERMINADOR (50 planetas)";
				case ACH_NODMG: return "INTACTO";
				case ACH_MINUTE:  return "SOBREVIVENTE (1 MIN)";
				case ACH_COMBO: return "EM CHAMA (COMBO X3)";
				case ACH_SURV:  return "RESISTENCIA (3 MIN)";
				default:        return "";
			}
		}

		// Marca uma conquista; retorna true se ela acabou de ser desbloqueada
		// (grava o arquivo na hora para nao perder o progresso ao sair).
		static bool unlockAch(int i)
		{
			if(i < 0 || i >= ACH_COUNT)
				return false;

			if(achFlags()[i])
				return false;

			achFlags()[i] = true;
			writeFile();
			return true;
		}

		// Le o save (chamado ao abrir o menu). Migra o formato antigo.
		static void load()
		{
			FILE *f = fopen(PLAYSTATS_FILE, "r");
			if (!f)
				return;

			char line[512];
			FlightLog book;
			Hangar profile;
			bool sawKey = false;
			int legacy = -1;

			while (fgets(line, sizeof(line), f))
			{
				if(!strncmp(line,"log ",4)) { book.readLine(line+4); continue; }
				char *eq = strchr(line, '=');
				if (!eq)
				{
					int v = 0;
					if (sscanf(line, "%d", &v) == 1 && legacy < 0)
						legacy = v;
					continue;
				}

				*eq = 0;
				const char *key = line;
				int v = atoi(eq + 1);
				sawKey = true;

				if (!strcmp(key, "radio")) radioOn() = v != 0;
				else if (!strcmp(key, "scrap")) profile.scrap = v;
				else if (!strcmp(key, "owned")) profile.owned = v;
				else if (!strcmp(key, "logs")) profile.logs = v;
				else if (!strncmp(key, "contact", 7) && strlen(key) == 8 && key[7] >= '0' && key[7] <= '2')
					profile.contacts[key[7]-'0'] = v;
				else if (!strncmp(key,"equip",5) && strlen(key)==6 && key[5]>='0' && key[5]<'0'+Hangar::LOGS)
					profile.equipped[key[5]-'0'] = v;
				else if (!strcmp(key, "best0"))
					bestScore(DIF_FACIL) = v;
				else if (!strcmp(key, "best1"))
					bestScore(DIF_NORMAL) = v;
				else if (!strcmp(key, "best2"))
					bestScore(DIF_DIFICIL) = v;
				else if (!strncmp(key, "best", 4) && strlen(key) == 7 && key[5] == '_')
				{
					// Recorde por modo e dificuldade: "best<m>_<d>".
					int m = key[4] - '0';
					int d = key[6] - '0';
					if(m >= 0 && m < MODE_COUNT && d >= 0 && d <= 2)
						bestScoreM(m, d) = v;
				}
				else if (!strncmp(key, "time:", 5) && v > 0)
					times()[std::string(key + 5)] = v;
				else if (!strncmp(key, "daily:", 6) && (strlen(key) == 14 || strlen(key) == 18))
					dailyMap()[std::string(key + 6)] = v;
				else if (!strcmp(key, "planets"))
					totalPlanets() = v;
				else if (!strcmp(key, "ufos"))
					totalUfos() = v;
				else if (!strcmp(key, "ach"))
				{
					const char *p = eq + 1;
					for (int i = 0; i < ACH_COUNT && *p != '\0'; ++i)
					{
						char *end = NULL;
						long bit = strtol(p, &end, 10);
						if (end == p)
							break;
						achFlags()[i] = (bit != 0);
						p = (*end == ',') ? end + 1 : end;
					}
				}
			}
			fclose(f);
			book.validate();
			logbook() = std::move(book);
			profile.validate();
			hangar() = profile;

			// Formato antigo: um inteiro solto = recorde da dificuldade normal.
			if (!sawKey && legacy >= 0 && bestScore(DIF_NORMAL) < 0)
				bestScore(DIF_NORMAL) = legacy;
		}

		// Fecha uma partida: acumula contadores, atualiza o recorde do
		// modo e dificuldade atuais e persiste tudo. Define beatRecord().
		// No desafio diario (?daily=1) tambem guarda a melhor do dia.
		static void saveRun(int score, int destroyedThisRun, int ufosKilledThisRun, bool won, int sector = 0, int trade = 0, int weekly = 0)
		{
			lastSector() = sector;
			int oldLogs = hangar().logs;
			lastScrap() = hangar().reward(sector,ufosKilledThisRun,won,lastTimeMs()/1000,trade+weekly);
			newLog() = oldLogs != hangar().logs;
			totalPlanets() += destroyedThisRun;
			totalUfos()    += ufosKilledThisRun;

			if (totalPlanets() >= 50)
				achFlags()[ACH_50] = true;

			int mode = GameSettings::gameMode();
			int diff = GameSettings::difficulty();
			beatRecord() = !GameSettings::daily() && (bestScoreM(mode, diff) < 0 || score > bestScoreM(mode, diff));
			if (beatRecord())
				bestScoreM(mode, diff) = score;

			if(won && mode == MODE_TRAV)
			{
				int best = bestTime(runSeed());
				newTime() = best < 0 || lastTimeMs() < best;
				if(newTime())
					times()[timeKey(runSeed())] = lastTimeMs();
			}

			if(GameSettings::daily())
			{
				auto &days = dailyMap();
				std::string key = dailyKey(runDate());
				if(!days.count(key) || score > days[key])
					days[key] = score;

				// Cada dia pode ter nove categorias e um registro antigo sem categoria.
				int count = 0;
				std::string last;
				for(auto it = days.rbegin(); it != days.rend(); ++it)
				{
					std::string day = it->first.substr(0, 8);
					if(day != last && ++count > 7)
					{
						days.erase(days.begin(), it.base());
						break;
					}
					last = day;
				}
			}

			writeFile();
		}

		// MM:SS (usado no HUD e na tela final).
		static std::string formatTime(int ms)
		{
			if (ms < 0)
				ms = 0;

			int s = ms / 1000;
			char buf[16];
			snprintf(buf, sizeof(buf), "%02d:%02d", s / 60, s % 60);
			return std::string(buf);
		}

	private:
		static std::map<std::string, int>& times()
		{
			static std::map<std::string, int> values;
			return values;
		}

		static std::string timeKey(unsigned seed)
		{
			bool challenge = GameSettings::daily() && (std::to_string(seed) == runDate() || std::to_string(seed) == todayKey());
			return (challenge ? "d" : "") + std::to_string(seed) + "_" + std::to_string(GameSettings::difficulty());
		}

		static std::string dailyKey(const std::string &date)
		{
			return date + "_" + std::to_string(GameSettings::gameMode()) +
			       "_" + std::to_string(GameSettings::difficulty());
		}

		// AAAAMMDD_m_d -> pontos. Preserva entradas antigas sem categoria.
		static std::map<std::string, int>& dailyMap()
		{
			static std::map<std::string, int> v;
			return v;
		}

	public:
		// Virada do desafio a meia-noite de Brasilia (UTC-3) em toda plataforma.
		static std::string todayKey(time_t agora = time(NULL))
		{
			agora -= 3 * 3600;
			struct tm *lt = gmtime(&agora);
			if (!lt)
				return "19700101";
			char buf[40];
			snprintf(buf, sizeof(buf), "%04d%02d%02d",
				lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday);
			return std::string(buf);
		}

		static void clearCachedMaps()
		{
			dailyMap().clear();
			times().clear();
		}

		// AAAAMMDD -> DD/MM para exibir no menu.
		static std::string dateLabel(const std::string& aaaammdd)
		{
			if(aaaammdd.size() != 8)
				return aaaammdd;
			return aaaammdd.substr(6, 2) + "/" + aaaammdd.substr(4, 2);
		}

		static int dailyTimeToday()
		{
			auto it = times().find("d"+todayKey()+"_"+std::to_string(GameSettings::difficulty()));
			return it == times().end() ? -1 : it->second;
		}

		static int dailyBestToday()
		{
			std::map<std::string, int>& dias = dailyMap();
			std::map<std::string, int>::iterator it = dias.find(dailyKey(todayKey()));
			return it == dias.end() ? -1 : it->second;
		}

	private:
		static void writeFile()
		{
			FILE *f = fopen(PLAYSTATS_FILE, "w");
			if (!f)
				return;

			for(int m = 0; m < MODE_COUNT; ++m)
				for(int d = 0; d < 3; ++d)
					fprintf(f, "best%d_%d=%d\n", m, d, bestScoreM(m, d));
			hangar().write(f);
			logbook().write(f);
			fprintf(f,"radio=%d\n",radioOn() ? 1 : 0);
			fprintf(f, "planets=%d\n", totalPlanets());
			fprintf(f, "ufos=%d\n", totalUfos());
			fprintf(f, "ach=");
			for (int i = 0; i < ACH_COUNT; ++i)
				fprintf(f, "%d%s", achFlags()[i] ? 1 : 0, i + 1 < ACH_COUNT ? "," : "\n");
			for(const auto &entry : times())
				fprintf(f, "time:%s=%d\n", entry.first.c_str(), entry.second);
			for(std::map<std::string, int>::iterator it = dailyMap().begin(); it != dailyMap().end(); ++it)
				fprintf(f, "daily:%s=%d\n", it->first.c_str(), it->second);
			fclose(f);

			#ifdef __EMSCRIPTEN__
			lokurasWebSincronizarSave();
			#endif
		}
};

#endif /* PLAYSTATS_H_ */
