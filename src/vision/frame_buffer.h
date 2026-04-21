#pragma once

#include "core/types.h"
#include <array>
#include <atomic>
#include <optional>

namespace sentinel {

// Lock-free single-producer single-consumer ring buffer for decoded frames.
// Capacity is fixed at compile time for zero-allocation operation on the hot path.
template <size_t Capacity = 8>
class FrameBuffer {
public:
    bool Push(FrameData frame) {
        auto write = write_pos_.load(std::memory_order_relaxed);
        auto next = (write + 1) % Capacity;
        if (next == read_pos_.load(std::memory_order_acquire)) {
            return false;  // buffer full, drop frame
        }
        buffer_[write] = std::move(frame);
        write_pos_.store(next, std::memory_order_release);
        return true;
    }

    std::optional<FrameData> Pop() {
        auto read = read_pos_.load(std::memory_order_relaxed);
        if (read == write_pos_.load(std::memory_order_acquire)) {
            return std::nullopt;  // buffer empty
        }
        FrameData frame = std::move(buffer_[read]);
        read_pos_.store((read + 1) % Capacity, std::memory_order_release);
        return frame;
    }

    size_t Size() const {
        auto w = write_pos_.load(std::memory_order_acquire);
        auto r = read_pos_.load(std::memory_order_acquire);
        return (w - r + Capacity) % Capacity;
    }

    bool Empty() const { return Size() == 0; }
    bool Full() const { return Size() == Capacity - 1; }

private:
    std::array<FrameData, Capacity> buffer_;
    std::atomic<size_t> read_pos_{0};
    std::atomic<size_t> write_pos_{0};
};

}  // namespace sentinel
