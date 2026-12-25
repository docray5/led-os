#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <numbers>

class AudioAnalyzer {
public:
    static constexpr std::size_t kFftSize = 1024;
    static constexpr std::size_t kHopSize = 512; // 50% overlap (~11.6 ms @ 44.1 kHz)
    static constexpr unsigned int kSampleRate = 44100;
    static constexpr std::size_t kBands = 8;

    AudioAnalyzer() {
        for (std::size_t i = 0; i < kFftSize; ++i) {
            const float phase = (2.0f * std::numbers::pi_v<float> * static_cast<float>(i)) /
                                static_cast<float>(kFftSize - 1);
            window_[i] = 0.5f * (1.0f - std::cos(phase));
        }
    }

    void reset() {
        ring_.fill(0.0f);
        agcPeak_ = 0.08f;
    }

    // Feed 512 new 16-bit mono PCM samples and compute 8 normalized [0..1] bands
    std::array<float, kBands> pushSamples(const int16_t* samples, std::size_t count) {
        if (count >= kFftSize) {
            for (std::size_t i = 0; i < kFftSize; ++i) {
                ring_[i] = static_cast<float>(samples[count - kFftSize + i]) / 32768.0f;
            }
        } else if (count > 0) {
            std::copy(ring_.begin() + static_cast<std::ptrdiff_t>(count), ring_.end(), ring_.begin());
            const std::size_t start = kFftSize - count;
            for (std::size_t i = 0; i < count; ++i) {
                ring_[start + i] = static_cast<float>(samples[i]) / 32768.0f;
            }
        }

        // Remove DC offset (cheap USB mics often have a slight DC bias)
        float mean = 0.0f;
        for (float s : ring_) mean += s;
        mean /= static_cast<float>(kFftSize);

        for (std::size_t i = 0; i < kFftSize; ++i) {
            fftBuf_[i] = std::complex<float>((ring_[i] - mean) * window_[i], 0.0f);
        }

        runFft(fftBuf_);

        // 8 logarithmic frequency bands @ 44.1 kHz (~43.07 Hz/bin):
        // Col 0: 43-129 Hz (sub/bass) ... Col 7: 4.2-8.2 kHz (treble)
        static constexpr std::array<std::size_t, kBands + 1> kBinEdges = {
            1, 3, 5, 9, 16, 29, 53, 97, 191
        };

        std::array<float, kBands> raw{};
        float frameMax = 0.0f;
        const float invScale = 2.0f / static_cast<float>(kFftSize);

        for (std::size_t b = 0; b < kBands; ++b) {
            float sumSq = 0.0f;
            const std::size_t lo = kBinEdges[b];
            const std::size_t hi = kBinEdges[b + 1];
            for (std::size_t k = lo; k < hi; ++k) {
                const float mag = std::abs(fftBuf_[k]) * invScale;
                sumSq += mag * mag;
            }
            const float rms = std::sqrt(sumSq / static_cast<float>(hi - lo));

            // Gentle pink-noise tilt compensation so treble isn't dwarfed by bass
            const float tilt = 1.0f + static_cast<float>(b) * 0.35f;
            // Noise gate suppresses quiet USB mic hiss
            const float gated = std::max(0.0f, rms * tilt - 0.0025f);
            raw[b] = gated;
            frameMax = std::max(frameMax, gated);
        }

        // Auto-Gain Control: fast upward tracking, slow downward release
        if (frameMax > agcPeak_) {
            agcPeak_ = agcPeak_ * 0.72f + frameMax * 0.28f;
        } else {
            agcPeak_ = std::max(0.035f, agcPeak_ * 0.992f);
        }

        std::array<float, kBands> out{};
        for (std::size_t b = 0; b < kBands; ++b) {
            const float norm = raw[b] / agcPeak_;
            // Log compression feels much more musical than linear bars
            out[b] = std::clamp(std::log1p(norm * 3.8f) / std::log1p(3.8f), 0.0f, 1.0f);
        }
        return out;
    }

private:
    static void runFft(std::array<std::complex<float>, kFftSize>& a) {
        // Bit-reversal permutation
        for (std::size_t i = 1, j = 0; i < kFftSize; ++i) {
            std::size_t bit = kFftSize >> 1;
            for (; (j & bit) != 0; bit >>= 1) {
                j ^= bit;
            }
            j ^= bit;
            if (i < j) std::swap(a[i], a[j]);
        }

        // Iterative Cooley-Tukey butterflies
        for (std::size_t len = 2; len <= kFftSize; len <<= 1) {
            const float angle = -2.0f * std::numbers::pi_v<float> / static_cast<float>(len);
            const std::complex<float> wlen(std::cos(angle), std::sin(angle));

            for (std::size_t i = 0; i < kFftSize; i += len) {
                std::complex<float> w(1.0f, 0.0f);
                const std::size_t half = len >> 1;
                for (std::size_t j = 0; j < half; ++j) {
                    const std::complex<float> u = a[i + j];
                    const std::complex<float> v = a[i + j + half] * w;
                    a[i + j]        = u + v;
                    a[i + j + half] = u - v;
                    w *= wlen;
                }
            }
        }
    }

    std::array<float, kFftSize> window_{};
    std::array<float, kFftSize> ring_{};
    std::array<std::complex<float>, kFftSize> fftBuf_{};
    float agcPeak_ = 0.08f;
};

