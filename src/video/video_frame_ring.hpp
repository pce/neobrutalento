// src/video/video_frame_ring.hpp
// VideoFrameRing: Thread-safe ring buffer for video frames
// Emscripten compatible (no std::stop_token, no std::jthread)

#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <thread>
#include <vector>

struct DecodedVideoFrameView {
    uint32_t width  = 0;
    uint32_t height = 0;
    uint64_t pts_ms = 0;
    bool     eof    = false;
};

// Pluggable decoder callback (FFmpeg, raw sequence, or procedural frame generator).
// Writes RGBA8 pixels into `scratch_rgba` and populates `out_info`. Return false on error.
using FrameDecodeFn = std::function<bool(
    uint64_t requested_pts_ms,
    std::vector<uint8_t>& scratch_rgba,
    DecodedVideoFrameView& out_info
)>;

class VideoDecoderFeeder {
public:
    VideoDecoderFeeder() = default;
    ~VideoDecoderFeeder() noexcept { stop(); }

    VideoDecoderFeeder(const VideoDecoderFeeder&) = delete;
    VideoDecoderFeeder& operator=(const VideoDecoderFeeder&) = delete;

    bool start(VideoFrameRing& ring,
               FrameDecodeFn decode_fn,
               float target_fps = 30.0f,
               bool loop = true) {
        stop();
        if (!decode_fn || target_fps <= 0.0f) return false;

        ring_       = &ring;
        decode_fn_  = std::move(decode_fn);
        frame_step_ = std::chrono::microseconds(
            static_cast<int64_t>(1'000'000.0 / static_cast<double>(target_fps)));
        loop_.store(loop, std::memory_order_relaxed);
        paused_.store(false, std::memory_order_relaxed);
        seek_request_ms_.store(UINT64_MAX, std::memory_order_relaxed);
        running_.store(true, std::memory_order_relaxed);

        worker_ = std::thread([this]() { run_loop(); });
        return true;
    }

    void stop() noexcept {
        running_.store(false, std::memory_order_release);
        if (worker_.joinable()) {
            worker_.join();
        }
        ring_      = nullptr;
        decode_fn_ = nullptr;
    }

    void set_paused(bool paused) noexcept {
        paused_.store(paused, std::memory_order_release);
    }

    [[nodiscard]] bool is_paused() const noexcept {
        return paused_.load(std::memory_order_acquire);
    }

    void set_loop(bool loop) noexcept {
        loop_.store(loop, std::memory_order_release);
    }

    void request_seek_ms(uint64_t target_ms) noexcept {
        seek_request_ms_.store(target_ms, std::memory_order_release);
    }

    [[nodiscard]] uint64_t get_frame_timestamp() const {
        return frame_timestamp_.load(std::memory_order_acquire);
    }

    [[nodiscard]] bool is_playing() const noexcept {
        return running_.load(std::memory_order_acquire) && !paused_.load(std::memory_order_acquire);
    }

    [[nodiscard]] uint32_t get_frame_number() const {
        return frame_number_.load(std::memory_order_acquire);
    }

    [[nodiscard]] float get_duration() const {
        return duration_;
    }

    [[nodiscard]] float get_current_time() const {
        return current_time_;
    }

    [[nodiscard]] uint32_t get_width() const {
        return width_;
    }

    [[nodiscard]] uint32_t get_height() const {
        return height_;
    }

    [[nodiscard]] const std::string& get_title() const {
        return title_;
    }

    [[nodiscard]] ALLEGRO_BITMAP* get_current_frame() const {
        return current_frame_;
    }

private:
    void run_loop() {
        std::vector<uint8_t> scratch;
        uint64_t cursor_pts_ms = 0;

        while (running_.load(std::memory_order_acquire)) {
            const uint64_t pending_seek = seek_request_ms_.exchange(UINT64_MAX, std::memory_order_acq_rel);
            if (pending_seek != UINT64_MAX) {
                cursor_pts_ms = pending_seek;
            }

            if (paused_.load(std::memory_order_acquire)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }

            const auto tick_start = std::chrono::steady_clock::now();

            DecodedVideoFrameView info{};
            if (decode_fn_(cursor_pts_ms, scratch, info)) {
                if (info.eof) {
                    if (loop_.load(std::memory_order_acquire)) {
                        cursor_pts_ms = 0;
                        continue;
                    }
                    paused_.store(true, std::memory_order_release);
                    continue;
                }

                if (ring_ && info.width > 0 && info.height > 0 && !scratch.empty()) {
                    const uint32_t slot = ring_->acquire_write_slot();
                    const uint64_t stamp = (info.pts_ms > 0) ? info.pts_ms : (cursor_pts_ms + 1u);
                    ring_->publish_frame(slot, info.width, info.height, stamp, scratch);
                }

                const uint64_t step_ms = static_cast<uint64_t>(
                    std::max<int64_t>(1, frame_step_.count() / 1000));
                cursor_pts_ms += step_ms;
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }

            const auto elapsed = std::chrono::steady_clock::now() - tick_start;
            if (elapsed < frame_step_) {
                std::this_thread::sleep_for(frame_step_ - elapsed);
            }
        }
    }

    VideoFrameRing*            ring_       = nullptr;
    FrameDecodeFn              decode_fn_{};
    std::chrono::microseconds  frame_step_{33'333};
    std::atomic<bool>          paused_{false};
    std::atomic<bool>          loop_{true};
    std::atomic<uint64_t>      seek_request_ms_{UINT64_MAX};
    std::atomic<uint64_t>      frame_timestamp_{0};
    std::atomic<uint32_t>      frame_number_{0};
    float                     duration_ = 0.0f;
    float                     current_time_ = 0.0f;
    uint32_t                   width_ = 0;
    uint32_t                   height_ = 0;
    std::string               title_;
    ALLEGRO_BITMAP*           current_frame_ = nullptr;
    std::thread               worker_{};
};
