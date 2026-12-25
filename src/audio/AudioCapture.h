#pragma once

#include "audio/AudioAnalyzer.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

class AudioCapture {
public:
    enum class Source {
        UsbMic = 0,
        NetworkUdp
    };

    AudioCapture(std::string alsaDevice = "plughw:1,0", uint16_t udpPort = 5555);
    ~AudioCapture();

    AudioCapture(const AudioCapture&) = delete;
    AudioCapture& operator=(const AudioCapture&) = delete;

    void start();
    void stop();

    void setSource(Source source);
    Source source() const { return source_.load(); }
    bool hasSignal() const { return hasSignal_.load(); }

    std::array<float, AudioAnalyzer::kBands> getBands() const;

private:
    void workerLoop();
    void runAlsaLoop();
    void runUdpLoop();
    void publishBands(const std::array<float, AudioAnalyzer::kBands>& bands);
    void clearBands();

    std::string alsaDevice_;
    uint16_t udpPort_;

    std::atomic<Source> source_{Source::UsbMic};
    std::atomic<bool> running_{false};
    std::atomic<bool> hasSignal_{false};
    std::thread worker_;

    mutable std::mutex bandsMutex_;
    std::array<float, AudioAnalyzer::kBands> latestBands_{};
    AudioAnalyzer analyzer_;
};

