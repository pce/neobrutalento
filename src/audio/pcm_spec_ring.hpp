// src/audio/pcm_spsc_ring.hpp
#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <span>
#include <vector>

// Lock-free Single-Producer (audio callback) / Single-Consumer (render/main thread)
// ring buffer for float PCM samples. Uses power-of-two capacity for fast index wrapping.
class PcmSpscRing {
public:
    PcmSpscRing() = default;

    explicit PcmSpscRing(size_t capacity_samples) {
        configure(capacity_samples);
    }

    // Call before starting the audio callback or render loop (not concurrently)
    void configure(size_t min_capacity_samples) {
        size_t cap = 1024u;
        while (cap < std::max<size_t>(min_capacity_samples, 64u)) {
            if (cap > (SIZE_MAX >> 1)) break;
            cap <<= 1u;
        }
        buffer_.assign(cap, 0.0f);
        mask_ = cap - 1u;
        head_.store(0u, std::memory_order_relaxed);
        tail_.store(0u, std::memory_order_relaxed);
    }

    [[nodiscard]] size_t capacity() const noexcept {
        return buffer_.empty() ? 0u : (mask_ + 1u);
    }

    // Producer (real-time audio callback): lock-free, allocation-free.
    // Returns number of samples actually pushed (drops excess if full to avoid blocking).
    size_t push_samples(std::span<const float> samples) noexcept {
        if (buffer_.empty() || samples.empty()) return 0u;

        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t tail = tail_.load(std::memory_order_acquire);
        const size_t used = head - tail;
        const size_t cap  = mask_ + 1u;
        const size_t free_slots = (used < cap) ? (cap - used) : 0u;

        const size_t to_write = std::min(samples.size(), free_slots);
        if (to_write == 0u) return 0u;

        const size_t start_idx = head & mask_;
        const size_t first_chunk = std::min(to_write, cap - start_idx);

        std::copy_n(samples.data(), first_chunk, buffer_.data() + start_idx);
        if (to_write > first_chunk) {
            std::copy_n(samples.data() + first_chunk, to_write - first_chunk, buffer_.data());
        }

        head_.store(head + to_write, std::memory_order_release);
        return to_write;
    }

    // Consumer (render/main thread): drains up to `max_samples` into `out_samples`.
    // Reuses `out_samples` capacity to avoid per-frame allocations.
    size_t pop_into(std::vector<float>& out_samples, size_t max_samples = 4096u) noexcept {
        out_samples.clear();
        if (buffer_.empty() || max_samples == 0u) return 0u;

        const size_t head = head_.load(std::memory_order_acquire);
        const size_t tail = tail_.load(std::memory_order_relaxed);
        const size_t available = head - tail;
        if (available == 0u) return 0u;

        const size_t to_read = std::min({available, max_samples, mask_ + 1u});
        if (out_samples.capacity() < to_read) {
            // Note: avoid calling reserve() on a real-time audio thread; fine on render thread.
            // Better yet, pre-reserve `out_samples` once during init!
        }

        const size_t start_idx = tail & mask_;
        const size_t first_chunk = std::min(to_read, (mask_ + 1u) - start_idx);

        out_samples.insert(out_samples.end(),
                           buffer_.data() + start_idx,
                           buffer_.data() + start_idx + first_chunk);
        if (to_read > first_chunk) {
            out_samples.insert(out_samples.end(),
                               buffer_.data(),
                               buffer_.data() + (to_read - first_chunk));
        }

        tail_.store(tail + to_read, std::memory_order_release);
        return to_read;
    }

    // Consumer (render/main thread): discards buffered samples so only fresh audio is analyzed
    void clear_consumer() noexcept {
        const size_t head = head_.load(std::memory_order_acquire);
        tail_.store(head, std::memory_order_release);
    }

private:
    std::vector<float> buffer_{};
    size_t             mask_ = 0u;

    // Align atomics to separate cache lines to prevent false sharing between audio & render threads
    alignas(64) std::atomic<size_t> head_{0u};
    alignas(64) std::atomic<size_t> tail_{0u};
};