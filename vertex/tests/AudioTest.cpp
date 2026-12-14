#include <vertex/Audio.h>

#include <cmath>
#include <cstdio>

#include "Check.h"

namespace {

bool near(float a, float b) {
    return std::abs(a - b) < 1e-5f;
}

bool deviceAvailable() {
    vertex::Audio audio;
    return audio.init();
}

void callsBeforeInitAreNoOps() {
    vertex::Audio audio;

    CHECK(!audio.available());
    CHECK(!audio.loadSound("hit", "does/not/exist.wav"));
    CHECK(!audio.hasSound("hit"));
    CHECK(!audio.isPlaying("hit"));
    CHECK(audio.getDuration("hit") == 0.0f);

    audio.play("hit");
    audio.playAfter("hit", 1.0f);
    audio.playDelay("hit", 0.1f);
    audio.stop("hit");
    audio.stopAll();
    audio.setLooping("hit", true);
    audio.setVolume("hit", 0.5f);
    audio.setMaxDuration("hit", 0.3f);
    audio.defineGroup("steps", {"hit"});
    audio.playNext("steps");
    audio.updateSpatialLoop("hit", 50.0f, 10.0f, 100.0f, 0.5f);

    CHECK(!audio.available());
    CHECK(!audio.hasSound("hit"));
}

void initIsIdempotent(bool hasDevice) {
    vertex::Audio audio;

    CHECK(audio.init() == hasDevice);
    CHECK(audio.init() == hasDevice);
    CHECK(audio.available() == hasDevice);
}

void shutdownIsSafeWithoutInit() {
    vertex::Audio audio;

    audio.shutdown();
    CHECK(!audio.available());
}

void shutdownIsSafeToRepeatAndReinit(bool hasDevice) {
    vertex::Audio audio;
    audio.init();

    audio.shutdown();
    CHECK(!audio.available());

    audio.shutdown();
    CHECK(!audio.available());

    CHECK(audio.init() == hasDevice);
    CHECK(audio.available() == hasDevice);
}

void missingFileIsNotLoaded() {
    vertex::Audio audio;
    audio.init();

    CHECK(!audio.loadSound("missing", "does/not/exist.wav"));
    CHECK(!audio.hasSound("missing"));
    CHECK(audio.getDuration("missing") == 0.0f);
}

void unknownNamesAreNoOps() {
    vertex::Audio audio;
    audio.init();

    audio.play("nope");
    audio.playAfter("nope", 1.0f);
    audio.playDelay("nope", 0.1f);
    audio.stop("nope");
    audio.setLooping("nope", true);
    audio.setVolume("nope", 0.5f);
    audio.setMaxDuration("nope", 0.3f);
    audio.playNext("nope_group");
    audio.updateSpatialLoop("nope", 50.0f, 10.0f, 100.0f, 0.5f);

    CHECK(!audio.hasSound("nope"));
    CHECK(!audio.isPlaying("nope"));
    CHECK(audio.getDuration("nope") == 0.0f);
}

void distanceAttenuationCurve() {
    CHECK(near(vertex::distanceAttenuation(0.0f, 20.0f, 100.0f), 1.0f));
    CHECK(near(vertex::distanceAttenuation(20.0f, 20.0f, 100.0f), 1.0f));
    CHECK(near(vertex::distanceAttenuation(60.0f, 20.0f, 100.0f), 0.25f));
    CHECK(near(vertex::distanceAttenuation(100.0f, 20.0f, 100.0f), 0.0f));
    CHECK(near(vertex::distanceAttenuation(150.0f, 20.0f, 100.0f), 0.0f));
    CHECK(near(vertex::distanceAttenuation(0.0f, 0.0f, 100.0f), 1.0f));
    CHECK(near(vertex::distanceAttenuation(50.0f, 0.0f, 100.0f), 0.25f));
    CHECK(near(vertex::distanceAttenuation(10.0f, 50.0f, 50.0f), 1.0f));
    CHECK(near(vertex::distanceAttenuation(50.0f, 50.0f, 50.0f), 0.0f));
}

}

int main() {
    const bool hasDevice = deviceAvailable();

    callsBeforeInitAreNoOps();
    initIsIdempotent(hasDevice);
    shutdownIsSafeWithoutInit();
    shutdownIsSafeToRepeatAndReinit(hasDevice);
    missingFileIsNotLoaded();
    unknownNamesAreNoOps();
    distanceAttenuationCurve();

    std::printf("Audio: all tests passed (%s)\n",
                hasDevice ? "with device" : "no device");
    return 0;
}