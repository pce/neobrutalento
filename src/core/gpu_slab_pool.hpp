#pragma once
#include <cstddef>
#include <cstdint>

enum class SlabKind : uint8_t {
    Vertex = 0,
    Index  = 1,
    Count  = 2
};

struct SlabUsageReport {
    size_t used_bytes     = 0;
    size_t capacity_bytes = 0;
    size_t free_bytes     = 0;
    size_t active_items   = 0;
    float  utilization    = 0.0f; // [0.0, 1.0]
};

class GpuSlabPool {
public:
    // Byte-level helpers for vertex and index slabs
    [[nodiscard]] size_t used_bytes(SlabKind kind) const noexcept;
    [[nodiscard]] size_t capacity_bytes(SlabKind kind) const noexcept;
    [[nodiscard]] size_t free_bytes(SlabKind kind) const noexcept;
    [[nodiscard]] float  utilization(SlabKind kind) const noexcept;
    [[nodiscard]] bool   has_headroom(SlabKind kind, size_t required_bytes) const noexcept;
    [[nodiscard]] SlabUsageReport usage_report(SlabKind kind) const noexcept;

    // Transform slab helpers (tracked by GpuTransform slot count + byte size)
    [[nodiscard]] size_t transform_slots_used() const noexcept;
    [[nodiscard]] size_t transform_slots_capacity() const noexcept;
    [[nodiscard]] size_t transform_slots_free() const noexcept;
    [[nodiscard]] size_t transform_used_bytes() const noexcept;
    [[nodiscard]] size_t transform_capacity_bytes() const noexcept;
    [[nodiscard]] size_t transform_free_bytes() const noexcept;
    [[nodiscard]] bool   has_transform_headroom(size_t extra_slots = 1) const noexcept;

    // Resets bump offsets/counters once in-flight GPU work has drained
    void reset_slabs_after_idle() noexcept;

private:
    static constexpr size_t kSlabCount = static_cast<size_t>(SlabKind::Count);

    size_t used_bytes_[kSlabCount]{};
    size_t capacity_bytes_[kSlabCount]{};
    size_t active_items_[kSlabCount]{};

    size_t transform_used_slots_     = 0;
    size_t transform_capacity_slots_ = 0;
    size_t transform_stride_bytes_   = 0;
};