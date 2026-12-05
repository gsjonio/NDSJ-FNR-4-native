#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>

namespace fnr4 {

class GuestMemory;

namespace semaphore_layout {
inline constexpr std::uint64_t create_syscall = 90;
inline constexpr std::uint32_t capacity = 256;
}

class SemaphoreRegistry {
public:
    explicit SemaphoreRegistry(GuestMemory& memory);
    std::uint32_t create(std::uint64_t output_address, std::uint64_t attribute_address,
                         std::int32_t initial_count, std::int32_t maximum_count);

private:
    struct CloseSemaphore {
        void operator()(void* handle) const noexcept;
    };
    using NativeSemaphore = std::unique_ptr<void, CloseSemaphore>;

    static constexpr std::size_t name_size = 8;
    struct Semaphore {
        NativeSemaphore handle;
        std::uint32_t protocol;
        std::array<std::uint8_t, name_size> name;
    };

    GuestMemory& memory_;
    std::mutex mutex_;
    std::array<Semaphore, semaphore_layout::capacity> semaphores_{};
    std::uint32_t count_ = 0;
};

}  // namespace fnr4
