// SPDX-License-Identifier: MIT
// Copyright (c) 2021 Paul Ferrand

#include "synth.h"

Synth::Synth(int blockSize)
: blockSize_(blockSize) 
{
    buffers_[0].resize(blockSize);
    buffers_[1].resize(blockSize);
    sfizz_set_samples_per_block(synth_.get(), blockSize);
    playSample_.test_and_set();
    playSampleOff_.test_and_set();
    playWave_.test_and_set();
    playWaveOff_.test_and_set();
}

void Synth::callback(float* output, int frameCount)
{
    std::unique_lock<std::mutex> lock { callbackLock_, std::try_to_lock };
    if (!lock.owns_lock())
        return;

    float* audioBuffer[2] { buffers_[0].data(), buffers_[1].data() };
    int renderIdx { 0 };
    
    if (!playSample_.test_and_set())
        sfizz_send_note_on(synth_.get(), 0, sampleNote_, 127);

    if (!playSampleOff_.test_and_set())
        sfizz_send_note_off(synth_.get(), 1, sampleNote_, 127);

    if (!playWave_.test_and_set())
        sfizz_send_note_on(synth_.get(), 0, waveNote_, 127);

    if (!playWaveOff_.test_and_set())
        sfizz_send_note_off(synth_.get(), 1, waveNote_, 127);

    while (frameCount > 0) {
        int frames = std::min(frameCount, blockSize_);
        sfizz_render_block(synth_.get(), audioBuffer, 2, frames);
        for (int i = 0; i < frames; i++) {
            output[renderIdx + 2 * i] = buffers_[0][i];
            output[renderIdx + 2 * i + 1] = buffers_[1][i];
        }
        renderIdx += 2 * frames;
        frameCount -= frames;
    }
}

void Synth::loadString(std::string_view sfz)
{
    std::lock_guard<std::mutex> lock { callbackLock_ };
    sfizz_load_string(synth_.get(), sfzPath_.string().c_str(), std::string(sfz).c_str());
}
