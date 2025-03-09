#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"
#include <SDL_mixer.h>

class SoundSystem
{
public:
    // ensures only ONE sound system instance exists throughout the game
    static SoundSystem& getInstance();

    // initialization & cleanup
    bool init();
    void cleanup();

    // load & unload sounds
    bool loadSoundEffect(const std::string& sound_id, const std::string& file_path);
    bool loadMusic(const std::string& music_id, const std::string& file_path);

    // play sounds
    // music plays indefinitely when loops = -1
    void playSoundEffect(const std::string& sound_id, int loops = 0);
    void playMusic(const std::string& musicID, int loops = -1);

    // stop sounds
    void stopSoundEffect(const std::string& sound_id, int fadeout_time = 250);
    void stopMusic(const std::string& music_id);

    // check which sounds are active
    bool isSoundEffectPlaying(const std::string& sound_id);

    // set volume
    void SoundSystem::setMusicVolume(int volume);
    void SoundSystem::setSoundEffectVolume(const std::string& sound_id, int volume);

private:
    SoundSystem() = default;
    ~SoundSystem() = default;

    // store sounds and music data
    std::unordered_map<std::string, Mix_Chunk*> sound_effects;
    std::unordered_map<std::string, Mix_Music*> music_tracks;
    std::unordered_map<std::string, int> sound_channels;
    std::unordered_map<std::string, int> active_channels;
}; 