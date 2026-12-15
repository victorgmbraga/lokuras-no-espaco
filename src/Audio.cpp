/*
 * Audio.cpp
 *
 *  Created on: 12/06/2013
 *      Author: Victor
 */

#include "Audio.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr int STEMS = 3;
constexpr int CHANNELS = 16;
}

int Audio::musicVolume = MIX_MAX_VOLUME;
int Audio::soundVolume = MIX_MAX_VOLUME;
bool Audio::muted = false;
bool Audio::captionActive = false;

Audio::Audio(const std::string &fileName, int type)
	: fileName(fileName), sound(NULL), music(NULL), channel(-1)
{
	if(type == AUDIOTYPE_SOUND)
		sound = Mix_LoadWAV(fileName.c_str());
	else if(type == AUDIOTYPE_MUSIC)
		music = Mix_LoadMUS(fileName.c_str());

	// Asset ausente/corrompido: mensagem clara em vez de NULL por ai.
	if (sound == NULL && music == NULL)
		std::cerr << "Audio: nao foi possivel carregar '" << fileName << "': "
		          << Mix_GetError() << std::endl;
}

Audio::~Audio()
{
	if(sound)
	{
		stop();
		Mix_FreeChunk(sound);
	}
	if(music)
	{
		stop();
		Mix_FreeMusic(music);
	}
}

void Audio::play(int n)
{
	if(sound)
	{
		// Um disparo curto pode ter cedido seu canal a outro efeito.
		if(channel >= 0 && Mix_GetChunk(channel) != sound) channel = -1;
		channel = Mix_PlayChannel(channel, sound, n);
		if (channel < 0)
			channel = Mix_PlayChannel(-1, sound, n);
	}
	else if(music)
		Mix_PlayMusic(music, n);
}

void Audio::stop()
{
	if(sound)
	{
		if (channel >= 0 && Mix_GetChunk(channel) == sound)
			Mix_HaltChannel(channel);
		channel = -1;
	}
	else if(music)
		Mix_HaltMusic();
}

void Audio::setVolume(int volume)
{
	if (volume < 0)
		volume = 0;
	if (volume > MIX_MAX_VOLUME)
		volume = MIX_MAX_VOLUME;

	if (sound)
		Mix_VolumeChunk(sound, volume);
	else if (music)
		Mix_VolumeMusic(volume);
}

int Audio::getMusicVolume()
{
	return musicVolume;
}

int Audio::getSoundVolume()
{
	return soundVolume;
}

bool Audio::isMuted()
{
	return muted;
}

bool Audio::isCaptionVolumeActive()
{
	return captionActive;
}

void Audio::setMusicVolume(int volume)
{
	if (volume < 0)
		volume = 0;
	if (volume > MIX_MAX_VOLUME)
		volume = MIX_MAX_VOLUME;

	musicVolume = volume;
	if (muted && volume > 0)
		muted = false;

	applyVolumes();
	captionActive = true;
	refreshCaption();
}

void Audio::setSoundVolume(int volume)
{
	if (volume < 0)
		volume = 0;
	if (volume > MIX_MAX_VOLUME)
		volume = MIX_MAX_VOLUME;

	soundVolume = volume;
	if (muted && volume > 0)
		muted = false;

	applyVolumes();
	captionActive = true;
	refreshCaption();
}

void Audio::toggleMute()
{
	muted = !muted;
	applyVolumes();
	captionActive = true;
	refreshCaption();
}

void Audio::refreshCaption()
{
	std::string caption;

	if (muted)
		caption = std::string(GAME_NAME) + " | MUDO (M)";
	else
		caption = std::string(GAME_NAME) + " | Musica: " + std::to_string(musicVolume * 100 / MIX_MAX_VOLUME) + "% (+/-)" +
		          " | SFX: " + std::to_string(soundVolume * 100 / MIX_MAX_VOLUME) + "% (9/0)";

	SDL_WM_SetCaption(caption.c_str(), caption.c_str());
}

void Audio::applyVolumes()
{
	Mix_VolumeMusic(muted ? 0 : musicVolume);
	for(int i = 0; i < CHANNELS; ++i)
		Mix_Volume(i, muted ? 0 : (i < STEMS ? musicVolume : soundVolume));
}

void FlightScore::configureMixer()
{
	Mix_AllocateChannels(CHANNELS);
	Mix_ReserveChannels(STEMS);
	Audio::applyVolumes();
}

bool FlightScore::start()
{
	const char *paths[] = {"sfx/orbit.wav", "sfx/pursuit.wav", "sfx/surge.wav"};
	intensity = 0;
	hold = 0;
	gain = 1;
	volume = {{88,0,0}};
	// Carrega antes de tocar para evitar que o tempo de leitura separe os pulsos.
	for(int i = 0; i < STEMS; ++i)
	{
		layers[i].reset(new Audio(paths[i],AUDIOTYPE_SOUND));
		layers[i]->setVolume(volume[i]);
	}
	for(int i = 0; i < STEMS; ++i)
	{
		Audio &layer = *layers[i];
		if(!layer.sound || (layer.channel = Mix_PlayChannel(i,layer.sound,-1)) < 0)
		{
			stop();
			return false;
		}
	}
	return true;
}

void FlightScore::stop()
{
	for(auto &layer : layers) layer.reset();
}

void FlightScore::update(int dt, int danger, bool quiet)
{
	if(!layers[0]) return;
	// Sustenta os acentos entre salvas e faz a trilha recuar nas escolhas.
	if(!quiet)
	{
		if(danger >= intensity) hold = 1800;
		else hold = (std::max)(0,hold-dt);
		if(!hold || danger > intensity)
			intensity += (danger-intensity)*fminf(1,dt/(danger > intensity ? 450.f : 1800.f));
	}
	gain += ((quiet ? .28f : 1.f)-gain)*fminf(1,dt/180.f);
	float mix[] = {88-10*intensity, 86*fminf(1,intensity), 76*fmaxf(0,intensity-1)};
	for(int i = 0; i < STEMS; ++i)
	{
		int v = int(roundf(mix[i]*gain));
		if(v == volume[i]) continue;
		volume[i] = v;
		layers[i]->setVolume(v);
	}
}
