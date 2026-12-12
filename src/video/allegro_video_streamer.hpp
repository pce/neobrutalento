// @tag: VIDEO // ALLEGRO GPU STREAMER
// @title: VideoFrameRing & AllegroVideoStreamer
// @desc: Lock-free 3-slot RGBA8 ring buffer and non-blocking ALLEGRO_BITMAP texture uploader.
#pragma once

#include <allegro5/allegro.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>
#include "gfx/material_surface.hpp"

/// Triple-buffered RGBA8 frame ring (producer writes on worker thread, consumer grabs latest on render thread).
struct VideoFrameRing {
    static constexpr uint32_t kSlotCount = 3;

    struct Slot {
        uint32_t width  = 0;
        uint32_t height = 0;
        uint64_t pts_ms = 0;
        std::atomic<uint64_t> seq{0};
        std::vector<uint8_t> rgba;
    };

    std::array<Slot, kSlotCount> slots{};
    std::atomic<uint32_t> write_cursor{0};
    std::atomic<uint64_t> published_seq{0};

    void configure(uint32_t max_w, uint32_t max_h, size_t reserve_bytes = 0) {
        size_t bytes = (reserve_bytes > 0) ? reserve_bytes : (size_t(max_w) * max_h * 4u);
        for (auto& s : slots) {
            s.width = max_w;
            s.height = max_h;
            s.seq.store(0, std::memory_order_relaxed);
            s.rgba.resize(bytes);
        }
        write_cursor.store(0, std::memory_order_relaxed);
        published_seq.store(0, std::memory_order_relaxed);
    }

    uint32_t acquire_write_slot() noexcept {
        return write_cursor.fetch_add(1u, std::memory_order_relaxed) % kSlotCount;
    }

    void publish_frame(uint32_t slot_idx, uint32_t w, uint32_t h, uint64_t pts_ms, const std::vector<uint8_t>& src_rgba) {
        Slot& s = slots[slot_idx % kSlotCount];
        s.width  = w;
        s.height = h;
        s.pts_ms = pts_ms;
        if (s.rgba.size() < src_rgba.size()) s.rgba.resize(src_rgba.size());
        std::memcpy(s.rgba.data(), src_rgba.data(), src_rgba.size());

        uint64_t next_seq = published_seq.fetch_add(1u, std::memory_order_acq_rel) + 1u;
        s.seq.store(next_seq, std::memory_order_release);
    }
};

/// Uploads the newest completed frame from `VideoFrameRing` into an `ALLEGRO_BITMAP` without stalling.
class AllegroVideoStreamer {
public:
    bool init(uint32_t width, uint32_t height) {
        shutdown();
        return ensure_bitmap_size(width, height);
    }

    void shutdown() noexcept {
        if (bitmap_) {
            al_destroy_bitmap(bitmap_);
            bitmap_ = nullptr;
        }
        tex_w_ = 0;
        tex_h_ = 0;
        last_seq_ = 0;
    }

    /// Grabs only the newest published slot and uploads via `al_lock_bitmap` (`ALLEGRO_LOCK_WRITEONLY`).
    bool pump_upload(VideoFrameRing& ring, MaterialSurface& io_target, PlaybackComponent* io_pb = nullptr) {
        uint64_t newest = ring.published_seq.load(std::memory_order_acquire);
        if (newest == 0 || newest == last_seq_) return false;

        // Find slot matching `newest`
        const VideoFrameRing::Slot* best = nullptr;
        for (const auto& s : ring.slots) {
            if (s.seq.load(std::memory_order_acquire) == newest) {
                best = &s;
                break;
            }
        }
        if (!best || best->width == 0 || best->height == 0) return false;
        if (!ensure_bitmap_size(best->width, best->height)) return false;

        // Lock texture write-only (avoids GPU->CPU readback stall)
        ALLEGRO_LOCKED_REGION* region = al_lock_bitmap(
            bitmap_, ALLEGRO_PIXEL_FORMAT_ABGR_8888_LE, ALLEGRO_LOCK_WRITEONLY);
        if (!region) return false;

        const size_t row_bytes = static_cast<size_t>(best->width) * 4u;
        const uint8_t* src = best->rgba.data();
        uint8_t* dst = static_cast<uint8_t*>(region->data);

        for (uint32_t y = 0; y < best->height; ++y) {
            std::memcpy(dst + static_cast<ptrdiff_t>(y) * region->pitch,
                        src + static_cast<size_t>(y) * row_bytes,
                        row_bytes);
        }
        al_unlock_bitmap(bitmap_);

        last_seq_ = newest;
        io_target.bitmap = bitmap_;
        io_target.kind   = SurfaceSourceKind::VideoStream;
        if (io_pb) io_pb->current_pts_ms = best->pts_ms;
        return true;
    }

    [[nodiscard]] ALLEGRO_BITMAP* bitmap() const noexcept { return bitmap_; }

private:
    bool ensure_bitmap_size(uint32_t w, uint32_t h) {
        if (bitmap_ && tex_w_ == w && tex_h_ == h) return true;
        if (bitmap_) al_destroy_bitmap(bitmap_);

        int prev_flags = al_get_new_bitmap_flags();
        // ALLEGRO_NO_PRESERVE_TEXTURE avoids keeping a duplicate RAM backup on mobile/WebGL
        al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP | ALLEGRO_NO_PRESERVE_TEXTURE);
        bitmap_ = al_create_bitmap(static_cast<int>(w), static_cast<int>(h));
        al_set_new_bitmap_flags(prev_flags);

        if (!bitmap_) return false;
        tex_w_ = w;
        tex_h_ = h;
        return true;
    }

    ALLEGRO_BITMAP* bitmap_ = nullptr;
    uint32_t tex_w_ = 0;
    uint32_t tex_h_ = 0;
    uint64_t last_seq_ = 0;
};
