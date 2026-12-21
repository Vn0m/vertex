#pragma once

#include <memory>
#include <string>
#include <vector>

namespace vertex {

float distanceAttenuation(float distance, float fullVolumeDist, float maxDist);

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool init();
    void shutdown();
    bool available() const;
    bool loadSound(const std::string& soundName, const std::string& filepath,
                   bool stream = false);
    bool hasSound(const std::string& soundName) const;
    bool isPlaying(const std::string& soundName) const;
    void play(const std::string& soundName);
    void playAfter(const std::string& soundName, float delaySeconds);
    void playDelay(const std::string& soundName, float delaySeconds);
    void stop(const std::string& soundName);
    void stopAll();
    void setLooping(const std::string& soundName, bool loop);
    void setVolume(const std::string& soundName, float volume);
    void setMaxDuration(const std::string& soundName, float maxSeconds);
    void defineGroup(const std::string& groupName,
                     const std::vector<std::string>& soundNames);
    void playNext(const std::string& groupName);
    void updateSpatialLoop(const std::string& soundName, float distance,
                           float fullVolumeDist, float maxDist, float maxVolume);
    float getDuration(const std::string& soundName) const;

private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};

}
