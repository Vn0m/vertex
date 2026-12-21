#include <vertex/Audio.h>

#include <miniaudio.h>

#include <chrono>
#include <cstddef>
#include <iostream>
#include <unordered_map>

namespace vertex {

namespace {

using Clock = std::chrono::steady_clock;

struct Sound {
    ma_sound sound;
    Clock::time_point lastPlay{};
    bool hasPlayed{false};
    float maxDuration{0.0f};
};

struct SoundGroup {
    std::vector<std::string> members;
    std::size_t nextIndex{0};
};

void startSound(ma_engine& engine, Sound& sound, float startDelaySeconds = 0.0f) {
    ma_sound_stop(&sound.sound);
    ma_sound_seek_to_pcm_frame(&sound.sound, 0);

    const ma_uint64 nowMs = ma_engine_get_time_in_milliseconds(&engine);
    const ma_uint64 delayMs = startDelaySeconds > 0.0f
                                  ? static_cast<ma_uint64>(startDelaySeconds * 1000.0f)
                                  : 0;
    const ma_uint64 startMs = nowMs + delayMs;

    if (delayMs > 0) {
        ma_sound_set_start_time_in_milliseconds(&sound.sound, startMs);
    } else {
        ma_sound_reset_start_time(&sound.sound);
    }

    if (sound.maxDuration > 0.0f) {
        const auto durationMs = static_cast<ma_uint64>(sound.maxDuration * 1000.0f);
        ma_sound_set_stop_time_in_milliseconds(&sound.sound, startMs + durationMs);
    } else {
        ma_sound_reset_stop_time(&sound.sound);
    }

    ma_sound_start(&sound.sound);
    sound.lastPlay = Clock::now();
    sound.hasPlayed = true;
}

void stopAndRewind(Sound& sound) {
    ma_sound_stop(&sound.sound);
    ma_sound_reset_start_time(&sound.sound);
    ma_sound_reset_stop_time(&sound.sound);
    ma_sound_seek_to_pcm_frame(&sound.sound, 0);
}

}

float distanceAttenuation(float distance, float fullVolumeDist, float maxDist) {
    if (distance >= maxDist) {
        return 0.0f;
    }
    if (distance <= fullVolumeDist) {
        return 1.0f;
    }
    const float t = (maxDist - distance) / (maxDist - fullVolumeDist);
    return t * t;
}

struct Audio::Impl {
    ma_engine engine;
    bool initialized{false};
    std::unordered_map<std::string, std::unique_ptr<Sound>> sounds;
    std::unordered_map<std::string, SoundGroup> groups;

    Sound* find(const std::string& soundName) {
        auto it = sounds.find(soundName);
        return it == sounds.end() ? nullptr : it->second.get();
    }

    Sound* lookup(const std::string& soundName) {
        Sound* sound = find(soundName);
        if (!sound && initialized) {
            std::cerr << "audio: no sound named '" << soundName << "'\n";
        }
        return sound;
    }
};

Audio::Audio() : mImpl(std::make_unique<Impl>()) {}

Audio::~Audio() {
    shutdown();
}

bool Audio::init() {
    if (mImpl->initialized) {
        return true;
    }

    ma_result result = ma_engine_init(nullptr, &mImpl->engine);
    if (result != MA_SUCCESS) {
        std::cerr << "audio: no audio device (" << result
                  << "), continuing without sound\n";
        return false;
    }

    mImpl->initialized = true;
    return true;
}

void Audio::shutdown() {
    for (auto& [name, sound] : mImpl->sounds) {
        ma_sound_uninit(&sound->sound);
    }
    mImpl->sounds.clear();
    mImpl->groups.clear();

    if (mImpl->initialized) {
        ma_engine_uninit(&mImpl->engine);
        mImpl->initialized = false;
    }
}

bool Audio::available() const {
    return mImpl->initialized;
}

bool Audio::loadSound(const std::string& soundName, const std::string& filepath,
                      bool stream) {
    if (!available()) {
        std::cerr << "audio: sound '" << soundName << "' not loaded (no audio device)\n";
        return false;
    }
    if (hasSound(soundName)) {
        return true;
    }

    auto sound = std::make_unique<Sound>();
    const ma_uint32 flags = stream ? MA_SOUND_FLAG_STREAM : 0;
    ma_result result = ma_sound_init_from_file(&mImpl->engine, filepath.c_str(), flags,
                                               nullptr, nullptr, &sound->sound);
    if (result != MA_SUCCESS) {
        std::cerr << "audio: sound '" << soundName << "' not loaded from '" << filepath
                  << "' (" << result << ")\n";
        return false;
    }

    mImpl->sounds.emplace(soundName, std::move(sound));
    return true;
}

bool Audio::hasSound(const std::string& soundName) const {
    return mImpl->find(soundName) != nullptr;
}

bool Audio::isPlaying(const std::string& soundName) const {
    const Sound* sound = mImpl->find(soundName);
    return sound != nullptr && ma_sound_is_playing(&sound->sound) == MA_TRUE;
}

void Audio::play(const std::string& soundName) {
    if (Sound* sound = mImpl->lookup(soundName)) {
        startSound(mImpl->engine, *sound);
    }
}

void Audio::playAfter(const std::string& soundName, float delaySeconds) {
    if (Sound* sound = mImpl->lookup(soundName)) {
        startSound(mImpl->engine, *sound, delaySeconds);
    }
}

void Audio::playDelay(const std::string& soundName, float delaySeconds) {
    Sound* sound = mImpl->lookup(soundName);
    if (!sound) {
        return;
    }

    if (sound->hasPlayed) {
        const std::chrono::duration<float> elapsed = Clock::now() - sound->lastPlay;
        if (elapsed.count() < delaySeconds) {
            return;
        }
    }
    startSound(mImpl->engine, *sound);
}

void Audio::stop(const std::string& soundName) {
    if (Sound* sound = mImpl->lookup(soundName)) {
        stopAndRewind(*sound);
    }
}

void Audio::stopAll() {
    for (auto& [name, sound] : mImpl->sounds) {
        stopAndRewind(*sound);
    }
}

void Audio::setLooping(const std::string& soundName, bool loop) {
    if (Sound* sound = mImpl->lookup(soundName)) {
        ma_sound_set_looping(&sound->sound, loop ? MA_TRUE : MA_FALSE);
    }
}

void Audio::setVolume(const std::string& soundName, float volume) {
    if (Sound* sound = mImpl->lookup(soundName)) {
        ma_sound_set_volume(&sound->sound, volume);
    }
}

void Audio::setMaxDuration(const std::string& soundName, float maxSeconds) {
    if (Sound* sound = mImpl->lookup(soundName)) {
        sound->maxDuration = maxSeconds > 0.0f ? maxSeconds : 0.0f;
    }
}

void Audio::defineGroup(const std::string& groupName,
                        const std::vector<std::string>& soundNames) {
    if (!available() || soundNames.empty()) {
        return;
    }
    mImpl->groups[groupName] = SoundGroup{soundNames, 0};
}

void Audio::playNext(const std::string& groupName) {
    if (!available()) {
        return;
    }
    auto it = mImpl->groups.find(groupName);
    if (it == mImpl->groups.end() || it->second.members.empty()) {
        std::cerr << "audio: no sound group named '" << groupName << "'\n";
        return;
    }
    SoundGroup& group = it->second;
    const std::string& name = group.members[group.nextIndex];
    group.nextIndex = (group.nextIndex + 1) % group.members.size();
    play(name);
}

void Audio::updateSpatialLoop(const std::string& soundName, float distance,
                              float fullVolumeDist, float maxDist, float maxVolume) {
    Sound* sound = mImpl->lookup(soundName);
    if (!sound) {
        return;
    }
    const float gain = distanceAttenuation(distance, fullVolumeDist, maxDist);
    if (gain <= 0.0f) {
        if (ma_sound_is_playing(&sound->sound) == MA_TRUE) {
            stopAndRewind(*sound);
        }
        return;
    }
    ma_sound_set_volume(&sound->sound, gain * maxVolume);
    if (ma_sound_is_playing(&sound->sound) != MA_TRUE) {
        startSound(mImpl->engine, *sound);
    }
}

float Audio::getDuration(const std::string& soundName) const {
    float durationSeconds = 0.0f;
    if (Sound* sound = mImpl->lookup(soundName)) {
        ma_sound_get_length_in_seconds(&sound->sound, &durationSeconds);
    }
    return durationSeconds;
}

}
