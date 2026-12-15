/*
 * Audio.h
 *
 *  Created on: 12/06/2013
 *      Author: Victor
 */

#ifndef AUDIO_H_
#define AUDIO_H_

#define AUDIOTYPE_SOUND 0
#define AUDIOTYPE_MUSIC 1

#include "SDLBase.h"
#include <array>
#include <memory>
#include <string>

class Audio
{
	private:
		std::string fileName;
		Mix_Chunk *sound;
		Mix_Music *music;
		int channel;
		static void applyVolumes();
		friend class FlightScore;

		// Estado global de volume (compartilhado por todas as instancias e
		// usado pelas teclas de volume do StateManager).
		static int musicVolume;   // 0..MIX_MAX_VOLUME
		static int soundVolume;   // 0..MIX_MAX_VOLUME
		static bool muted;
		static bool captionActive; // o titulo da janela mostra o volume?

		Audio(const Audio&) = delete;
		Audio& operator=(const Audio&) = delete;
	public:
		Audio(const std::string &fileName, int type);
		virtual ~Audio();
		void play(int n);
		void stop();
		// Volume desta instancia (0..128): Mix_VolumeChunk ou Mix_VolumeMusic.
		void setVolume(int volume);
		bool hasSound() const { return sound != NULL; }
		int activeChannel() const { return channel; }

		static int getMusicVolume();
		static int getSoundVolume();
		static bool isMuted();
		static bool isCaptionVolumeActive();
		static void setMusicVolume(int volume);
		static void setSoundVolume(int volume);
		static void toggleMute();
		// Reexibe o titulo da janela com o nivel de volume atual.
		static void refreshCaption();
};

// Os tres primeiros canais tocam a trilha no mesmo andamento.
class FlightScore
{
	std::array<std::unique_ptr<Audio>,3> layers;
	std::array<int,3> volume{};
	float intensity = 0, gain = 1;
	int hold = 0;
public:
	static void configureMixer();
	bool start();
	void update(int dt, int danger, bool quiet);
	void stop();
	int layerVolume(int index) const { return (index >= 0 && index < 3) ? volume[index] : 0; }
};

#endif /* AUDIO_H_ */
