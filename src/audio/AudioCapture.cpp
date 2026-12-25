#include "audio/AudioCapture.h"

#include <arpa/inet.h>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#ifdef ENABLE_ALSA
#include <alsa/asoundlib.h>
#endif

AudioCapture::AudioCapture(std::string alsaDevice, uint16_t udpPort)
    : alsaDevice_(std::move(alsaDevice)), udpPort_(udpPort) {}

AudioCapture::~AudioCapture() {
    stop();
}

void AudioCapture::start() {
    if (running_.exchange(true)) return;
    worker_ = std::thread(&AudioCapture::workerLoop, this);
}

void AudioCapture::stop() {
    if (!running_.exchange(false)) return;
    if (worker_.joinable()) {
        worker_.join();
    }
    hasSignal_.store(false);
    clearBands();
}

void AudioCapture::setSource(Source source) {
    source_.store(source);
}

std::array<float, AudioAnalyzer::kBands> AudioCapture::getBands() const {
    std::lock_guard<std::mutex> lock(bandsMutex_);
    return latestBands_;
}

void AudioCapture::publishBands(const std::array<float, AudioAnalyzer::kBands>& bands) {
    std::lock_guard<std::mutex> lock(bandsMutex_);
    latestBands_ = bands;
}

void AudioCapture::clearBands() {
    std::lock_guard<std::mutex> lock(bandsMutex_);
    latestBands_.fill(0.0f);
}

void AudioCapture::workerLoop() {
    while (running_.load()) {
        analyzer_.reset();
        clearBands();
        hasSignal_.store(false);

        if (source_.load() == Source::UsbMic) {
            runAlsaLoop();
        } else {
            runUdpLoop();
        }
    }
}

void AudioCapture::runAlsaLoop() {
#ifdef ENABLE_ALSA
    while (running_.load() && source_.load() == Source::UsbMic) {
        snd_pcm_t* pcm = nullptr;
        if (snd_pcm_open(&pcm, alsaDevice_.c_str(), SND_PCM_STREAM_CAPTURE, 0) < 0) {
            hasSignal_.store(false);
            clearBands();
            for (int i = 0; i < 10 && running_.load() && source_.load() == Source::UsbMic; ++i) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            continue;
        }

        snd_pcm_hw_params_t* params = nullptr;
        if (snd_pcm_hw_params_malloc(&params) < 0) {
            snd_pcm_close(pcm);
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }

        snd_pcm_hw_params_any(pcm, params);
        snd_pcm_hw_params_set_access(pcm, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        snd_pcm_hw_params_set_format(pcm, params, SND_PCM_FORMAT_S16_LE);
        snd_pcm_hw_params_set_channels(pcm, params, 1);

        unsigned int rate = AudioAnalyzer::kSampleRate;
        snd_pcm_hw_params_set_rate_near(pcm, params, &rate, nullptr);

        snd_pcm_uframes_t period = AudioAnalyzer::kHopSize;
        snd_pcm_hw_params_set_period_size_near(pcm, params, &period, nullptr);

        const int hwErr = snd_pcm_hw_params(pcm, params);
        snd_pcm_hw_params_free(params);

        if (hwErr < 0 || snd_pcm_prepare(pcm) < 0) {
            snd_pcm_close(pcm);
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }

        hasSignal_.store(true);
        std::array<int16_t, AudioAnalyzer::kHopSize> chunk{};

        while (running_.load() && source_.load() == Source::UsbMic) {
            // Capture streams stay in PREPARED until explicitly started
            if (snd_pcm_state(pcm) == SND_PCM_STATE_PREPARED) {
                if (snd_pcm_start(pcm) < 0) break;
            }

            const int ready = snd_pcm_wait(pcm, 50);
            if (ready == 0) continue;
            if (ready < 0) {
                if (snd_pcm_recover(pcm, ready, 1) < 0) break;
                continue;
            }

            const snd_pcm_sframes_t frames = snd_pcm_readi(pcm, chunk.data(), AudioAnalyzer::kHopSize);
            if (frames < 0) {
                if (snd_pcm_recover(pcm, static_cast<int>(frames), 1) < 0) {
                    break;
                }
                continue;
            }
            if (frames > 0) {
                publishBands(analyzer_.pushSamples(chunk.data(), static_cast<std::size_t>(frames)));
            }
        }

        snd_pcm_close(pcm);
    }
#else
    while (running_.load() && source_.load() == Source::UsbMic) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
#endif
}

void AudioCapture::runUdpLoop() {
    const int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        return;
    }

    int reuse = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(udpPort_);

    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        close(sock);
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        return;
    }

    // 512 mono S16_LE samples = 1024 bytes (fits cleanly inside one 1500-byte Ethernet/Wi-Fi MTU)
    std::array<int16_t, AudioAnalyzer::kHopSize> packet{};
    auto lastPacket = std::chrono::steady_clock::now();

    while (running_.load() && source_.load() == Source::NetworkUdp) {
        pollfd pfd{};
        pfd.fd = sock;
        pfd.events = POLLIN;

        const int ret = poll(&pfd, 1, 50);
        if (ret > 0 && (pfd.revents & POLLIN)) {
            const ssize_t bytes = recv(sock, packet.data(), packet.size() * sizeof(int16_t), 0);
            if (bytes >= static_cast<ssize_t>(sizeof(int16_t))) {
                const std::size_t sampleCount = static_cast<std::size_t>(bytes) / sizeof(int16_t);
                publishBands(analyzer_.pushSamples(packet.data(), sampleCount));
                hasSignal_.store(true);
                lastPacket = std::chrono::steady_clock::now();
            }
        } else {
            // Decay cleanly to silence if sender pauses/disconnects (>300 ms without packets)
            const auto idle = std::chrono::steady_clock::now() - lastPacket;
            if (idle > std::chrono::milliseconds(300)) {
                hasSignal_.store(false);
                clearBands();
            }
        }
    }

    close(sock);
}

