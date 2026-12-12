#include "core/gpu_slab_pool.hpp"
#include <algorithm>

namespace {
constexpr size_t slab_index(SlabKind kind) noexcept {
    const auto idx = static_cast<size_t>(kind);
    return (idx < static_cast<size_t>(SlabKind::Count)) ? idx : 0u;
}
} // namespace

size_t GpuSlabPool::used_bytes(SlabKind kind) const noexcept {
    const size_t i = slab_index(kind);
    return std::min(used_bytes_[i], capacity_bytes_[i]);
}

size_t GpuSlabPool::capacity_bytes(SlabKind kind) const noexcept {
    return capacity_bytes_[slab_index(kind)];
}

size_t GpuSlabPool::free_bytes(SlabKind kind) const noexcept {
    const size_t cap  = capacity_bytes(kind);
    const size_t used = used_bytes(kind);
    return (cap > used) ? (cap - used) : 0u;
}

float GpuSlabPool::utilization(SlabKind kind) const noexcept {
    const size_t cap = capacity_bytes(kind);
    if (cap == 0u) return 0.0f;
    return std::clamp(static_cast<float>(used_bytes(kind)) / static_cast<float>(cap), 0.0f, 1.0f);
}

bool GpuSlabPool::has_headroom(SlabKind kind, size_t required_bytes) const noexcept {
    return required_bytes <= free_bytes(kind);
}

SlabUsageReport GpuSlabPool::usage_report(SlabKind kind) const noexcept {
    const size_t i    = slab_index(kind);
    const size_t used = used_bytes(kind);
    const size_t cap  = capacity_bytes(kind);
    const size_t free = (cap > used) ? (cap - used) : 0u;
    return SlabUsageReport{
        .used_bytes     = used,
        .capacity_bytes = cap,
        .free_bytes     = free,
        .active_items   = active_items_[i],
        .utilization    = utilization(kind)
    };
}

size_t GpuSlabPool::transform_slots_used() const noexcept {
    return std::min(transform_used_slots_, transform_capacity_slots_);
}

size_t GpuSlabPool::transform_slots_capacity() const noexcept {
    return transform_capacity_slots_;
}

size_t GpuSlabPool::transform_slots_free() const noexcept {
    const size_t cap  = transform_slots_capacity();
    const size_t used = transform_slots_used();
    return (cap > used) ? (cap - used) : 0u;
}

size_t GpuSlabPool::transform_used_bytes() const noexcept {
    return transform_slots_used() * transform_stride_bytes_;
}

size_t GpuSlabPool::transform_capacity_bytes() const noexcept {
    return transform_capacity_slots_ * transform_stride_bytes_;
}

size_t GpuSlabPool::transform_free_bytes() const noexcept {
    const size_t cap  = transform_capacity_bytes();
    const size_t used = transform_used_bytes();
    return (cap > used) ? (cap - used) : 0u;
}

bool GpuSlabPool::has_transform_headroom(size_t extra_slots) const noexcept {
    return extra_slots <= transform_slots_free();
}

void GpuSlabPool::reset_slabs_after_idle() noexcept {
    for (size_t i = 0; i < kSlabCount; ++i) {
        used_bytes_[i]   = 0u;
        active_items_[i] = 0u;
    }
    transform_used_slots_ = 0u;
}