#include <iostream>
#include "world_init.hpp"
#include <sound_system.hpp>
#include <SDL.h>

SoundSystem& SoundSystem::getInstance() {
	// only one instance exists throughout game lifetime
	static SoundSystem instance;
	return instance;
}

bool SoundSystem::init() {
	// print an error message if initialization fails
	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		std::cout << "ERROR: Failed to initialize SDL Audio" << std::endl;
		return false;
	}

	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1) {
		std::cout << "Failed to open audio device" << std::endl;
		return false;
	}

	return true;
}

void SoundSystem::cleanup() {
	// free sounds
	for (auto& sfx : sound_effects) {
		Mix_FreeChunk(sfx.second);
	}

	// free music
	for (auto& music : music_tracks) {
		Mix_FreeMusic(music.second);
	}

	// clear maps
	sound_effects.clear();
	music_tracks.clear();
	sound_channels.clear();
	active_channels.clear();

	// close audio system
	Mix_CloseAudio();
}

bool SoundSystem::loadSoundEffect(const std::string& sound_id, const std::string& file_path) {
	Mix_Chunk* sfx = Mix_LoadWAV(audio_path(file_path).c_str());

	// check if sfx is loaded w/o errors
	if (sfx == nullptr) {
		std::cout << "Failed to load sound " << sound_id << ", make sure the data directory is present" << std:: endl;
		return false;
	}

	// put sound effect in map
	sound_effects[sound_id] = sfx;
	return true;
}

bool SoundSystem::loadMusic(const std::string& music_id, const std::string& file_path) {
	Mix_Music* track = Mix_LoadMUS(audio_path(file_path).c_str());

	// check if sfx is loaded w/o errors
	if (track == nullptr) {
		std::cout << "Failed to load music " << music_id << ", make sure the data directory is present" << std::endl;
		return false;
	}

	// put music track in map
	music_tracks[music_id] = track;
	return true;
}

void SoundSystem::playSoundEffect(const std::string& sound_id, int loops) {
	// check if sfx exists in map and play
	auto it = sound_effects.find(sound_id);
	if (it != sound_effects.end()) {
		// create and store dedicated channel (if it doesn't exist)
		int channel = Mix_PlayChannel(-1, it->second, loops);
		if (channel != -1) {
			sound_channels[sound_id] = channel;
			active_channels[sound_id] = channel;
		}
	} 
	else {
		std::cout << "ERROR: Could not find " << sound_id << " in sound_effects" << std::endl;
	}
}

void SoundSystem::playMusic(const std::string& music_id, int loops) {
	// check if track exists in map and play
	auto it = music_tracks.find(music_id);
	if (it != music_tracks.end()) {
		Mix_PlayMusic(it->second, loops);
	} 
	else {
		std::cout << "ERROR: Could not find " << music_id << " in music_tracks" << std::endl;
	}
}

void SoundSystem::stopSoundEffect(const std::string& sound_id, int fadeout_time) {
	// find and stop sfx
	if (active_channels.count(sound_id) > 0) {
		int channel = active_channels[sound_id];
		Mix_FadeOutChannel(channel, fadeout_time); // Smoothly fades out over 'fadeOutTime' ms
		active_channels.erase(sound_id);
	}
}

void SoundSystem::stopMusic(const std::string& music_id) {
	// find and stop music track
	auto it = music_tracks.find(music_id);
	if (it != music_tracks.end() && Mix_PlayingMusic()) {
		Mix_HaltMusic();
	}
}

bool SoundSystem::isSoundEffectPlaying(const std::string& sound_id) {
	if (active_channels.count(sound_id) > 0) {
		int channel = active_channels[sound_id];
		return Mix_Playing(channel) != 0;
	}
	return false;
}

void SoundSystem::setMusicVolume(int volume) {
	Mix_VolumeMusic(volume);
}

void SoundSystem::setSoundEffectVolume(const std::string& sound_id, int volume) {
	auto it = sound_effects.find(sound_id);
	if (it != sound_effects.end()) {
		Mix_VolumeChunk(it->second, volume);
	}
}