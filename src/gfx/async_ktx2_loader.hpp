// @tag: GFX // ASYNC KTX2 LOADER
// @title: AsyncKtx2Loader & DecodedKtx2Payload
// @desc: Cross-platform KTX2 BasisU transcoder with jthread workers on native and non-blocking frame-budgeted fallback on single-threaded Emscripten WASM.
#pragma once

#include <ktx.h>
#include <allegro5/allegro.h>
#include <entt/entt.hpp>
#include <vector>
#include <string>
#include <deque>
#include <cstring>
#include "gfx/material_surface.hpp"

#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
  #define KTX2_LOADER_SINGLE_THREADED 1
#else
  #define KTX2_LOADER_SINGLE_THREADED 0
  #include <mutex>
  #include <condition_variable>
  #include <stop_token>
  #include <thread>
#endif

struct Ktx2LoadRequest {
    entt::entity target_entity = entt::null;
    std::string file_path;
    float uv_scale_x = 1.0f;
    float uv_scale_y = 1.0f;
    bool tile_wrap   = false;
};

struct DecodedKtx2Payload {
    entt::entity target_entity = entt::null;
    bool ok = false;
    uint32_t width  = 0;
    uint32_t height = 0;
    float uv_scale_x = 1.0f;
    float uv_scale_y = 1.0f;
    bool tile_wrap   = false;
    std::vector<uint8_t> rgba;
};

/// Uploads a CPU-decoded RGBA8 KTX2 payload into an `ALLEGRO_BITMAP` on the main render thread.
inline ALLEGRO_BITMAP* upload_decoded_ktx2_bitmap(const DecodedKtx2Payload& job) {
    if (!job.ok || job.width == 0 || job.height == 0) return nullptr;

    ALLEGRO_BITMAP* bmp = al_create_bitmap(static_cast<int>(job.width), static_cast<int>(job.height));
    if (!bmp) return nullptr;

    ALLEGRO_LOCKED_REGION* region = al_lock_bitmap(
        bmp, ALLEGRO_PIXEL_FORMAT_ABGR_8888_LE, ALLEGRO_LOCK_WRITEONLY);
    if (!region) {
        al_destroy_bitmap(bmp);
        return nullptr;
    }

    const size_t row_bytes = static_cast<size_t>(job.width) * 4u;
    const uint8_t* src = job.rgba.data();
    uint8_t* dst = static_cast<uint8_t*>(region->data);
    for (uint32_t y = 0; y < job.height; ++y) {
        std::memcpy(dst + static_cast<ptrdiff_t>(y) * region->pitch,
                    src + static_cast<size_t>(y) * row_bytes,
                    row_bytes);
    }
    al_unlock_bitmap(bmp);
    return bmp;
}

class AsyncKtx2Loader {
public:
    ~AsyncKtx2Loader() { stop(); }

    void start(unsigned int worker_count = 1) {
#if KTX2_LOADER_SINGLE_THREADED
        (void)worker_count;
#else
        stop();
        workers_.reserve(worker_count);
        for (unsigned int i = 0; i < worker_count; ++i) {
            workers_.emplace_back([this](std::stop_token st) { worker_loop(st); });
        }
#endif
    }

    void stop() {
#if !KTX2_LOADER_SINGLE_THREADED
        {
            std::lock_guard lock(mtx_);
            for (auto& w : workers_) w.request_stop();
        }
        cv_.notify_all();
        workers_.clear();
#else
        pending_.clear();
#endif
    }

    void enqueue_file(entt::entity target, std::string path,
                      float uv_sx = 1.0f, float uv_sy = 1.0f, bool tile_wrap = false) {
#if KTX2_LOADER_SINGLE_THREADED
        pending_.push_back(Ktx2LoadRequest{ target, std::move(path), uv_sx, uv_sy, tile_wrap });
#else
        {
            std::lock_guard lock(mtx_);
            pending_.push_back(Ktx2LoadRequest{ target, std::move(path), uv_sx, uv_sy, tile_wrap });
        }
        cv_.notify_one();
#endif
    }

    /// Drains up to `max_per_frame` completed KTX2 jobs (or decodes incrementally on single-threaded WASM).
    void pump(entt::dispatcher& dispatcher, size_t max_per_frame = 2) {
#if KTX2_LOADER_SINGLE_THREADED
        for (size_t i = 0; i < max_per_frame && !pending_.empty(); ++i) {
            Ktx2LoadRequest req = std::move(pending_.front());
            pending_.pop_front();
            dispatcher.trigger(decode_request(req));
        }
#else
        for (size_t i = 0; i < max_per_frame; ++i) {
            DecodedKtx2Payload job;
            {
                std::lock_guard lock(mtx_);
                if (completed_.empty()) break;
                job = std::move(completed_.front());
                completed_.pop_front();
            }
            dispatcher.trigger(job);
        }
#endif
    }

private:
    static DecodedKtx2Payload decode_request(const Ktx2LoadRequest& req) {
        DecodedKtx2Payload out{};
        out.target_entity = req.target_entity;
        out.uv_scale_x    = req.uv_scale_x;
        out.uv_scale_y    = req.uv_scale_y;
        out.tile_wrap     = req.tile_wrap;

        ktxTexture2* ktex = nullptr;
        if (ktxTexture2_CreateFromNamedFile(req.file_path.c_str(),
                                            KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT,
                                            &ktex) == KTX_SUCCESS && ktex) {
            bool ready = true;
            if (ktxTexture2_NeedsTranscoding(ktex)) {
                ready = (ktxTexture2_TranscodeBasis(ktex, KTX_TTF_RGBA32, 0) == KTX_SUCCESS);
            }
            if (ready) {
                ktx_size_t offset = 0;
                ktxTexture_GetImageOffset(ktxTexture(ktex), 0, 0, 0, &offset);
                out.width  = ktex->baseWidth;
                out.height = ktex->baseHeight;
                const size_t bytes = static_cast<size_t>(out.width) * out.height * 4u;
                out.rgba.resize(bytes);
                std::memcpy(out.rgba.data(), ktxTexture_GetData(ktxTexture(ktex)) + offset, bytes);
                out.ok = true;
            }
            ktxTexture_Destroy(ktxTexture(ktex));
        }
        return out;
    }

#if !KTX2_LOADER_SINGLE_THREADED
    void worker_loop(std::stop_token st) {
        while (!st.stop_requested()) {
            Ktx2LoadRequest req;
            {
                std::unique_lock lock(mtx_);
                cv_.wait(lock, [&] { return st.stop_requested() || !pending_.empty(); });
                if (st.stop_requested()) return;
                req = std::move(pending_.front());
                pending_.pop_front();
            }

            DecodedKtx2Payload out = decode_request(req);

            {
                std::lock_guard lock(mtx_);
                completed_.push_back(std::move(out));
            }
        }
    }

    std::mutex mtx_;
    std::condition_variable cv_;
    std::deque<DecodedKtx2Payload> completed_;
    std::vector<std::jthread> workers_;
#endif

    std::deque<Ktx2LoadRequest> pending_;
};
