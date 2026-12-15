// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace Libraries::AudioOut {

// Keeps interleaved stereo within full scale. The audio is delayed by a short window, and the gain is
// brought down ahead of a peak so that it arrives already turned down, with no clipping and no step in
// the gain; it recovers slowly afterwards.
class StereoLimiter {
public:
    static constexpr unsigned Window = 96;

    void Process(float* samples, unsigned frames) {
        for (unsigned i = 0; i < frames; i++) {
            const float left = samples[i * 2];
            const float right = samples[i * 2 + 1];
            const float peak = std::max(std::abs(left), std::abs(right));
            targets[position] = peak > 1.0f ? 1.0f / peak : 1.0f;
            audio[position * 2] = left;
            audio[position * 2 + 1] = right;
            position = (position + 1) % Window;

            // The lowest gain wanted by anything in the window, which the oldest frame leaves next.
            float wanted = 1.0f;
            for (unsigned j = 0; j < Window; j++) {
                wanted = std::min(wanted, targets[j]);
            }
            gain += (wanted - gain) * (wanted < gain ? Attack : Release);
            if (!std::isfinite(gain)) {
                gain = 1.0f;
            }
            samples[i * 2] = std::clamp(audio[position * 2] * gain, -1.0f, 1.0f);
            samples[i * 2 + 1] = std::clamp(audio[position * 2 + 1] * gain, -1.0f, 1.0f);
        }
    }

private:
    static constexpr float Attack = 5.0f / Window;
    static constexpr float Release = 0.0008f;

    std::array<float, Window * 2> audio{};
    std::array<float, Window> targets = [] {
        std::array<float, Window> ones{};
        ones.fill(1.0f);
        return ones;
    }();
    unsigned position = 0;
    float gain = 1.0f;
};

} // namespace Libraries::AudioOut
