#include "lightweight_mutex.hpp"
#include "ps3emu/error_codes.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <barrier>
#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

constexpr std::uint64_t image_address = 0x10000;
constexpr std::uint64_t mutex_address = image_address + 64;
constexpr std::uint64_t second_mutex_address = mutex_address + 32;
constexpr std::uint64_t attributes_address = image_address + 128;
constexpr std::size_t object_size = 24;
constexpr std::uint64_t waiter_offset = 4;
constexpr std::uint64_t recursion_offset = 12;
constexpr std::uint64_t queue_offset = 16;

void require(bool condition, std::string_view reason) {
    if (!condition) {
        throw std::runtime_error(std::string(reason));
    }
}

fnr4::ElfImage make_image() {
    return {{0}, {{0, image_address, 1, 512, 7}},
            image_address, image_address, image_address, std::nullopt};
}

std::uint32_t read_word(const fnr4::GuestMemory& memory, std::uint64_t address) {
    std::uint32_t result = 0;
    for (const auto byte : memory.view(address, sizeof(result))) {
        result = (result << 8) | byte;
    }
    return result;
}

struct Fixture {
    fnr4::GuestMemory memory{make_image()};
    fnr4::LightweightMutexRegistry mutexes{memory};

    void create(bool recursive = false, std::uint8_t protocol = 1,
                std::uint64_t address = mutex_address) {
        const auto attributes = memory.view(attributes_address, 16);
        std::fill(attributes.begin(), attributes.end(), 0);
        attributes[3] = protocol;
        attributes[7] = recursive ? 0x10 : 0x20;
        require(mutexes.create(address, attributes_address) == CELL_OK, "Fixture mutex creation failed");
    }

    void wait_for_waiters(std::uint32_t expected) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (std::chrono::steady_clock::now() < deadline) {
            const auto status = mutexes.inspect(mutex_address);
            if (status && status->waiter_count == expected) {
                return;
            }
            std::this_thread::yield();
        }
        throw std::runtime_error("Mutex waiter queue did not reach its expected state");
    }
};

void check_lifecycle() {
    Fixture fixture;
    const auto guarded = fixture.memory.view(mutex_address - 8, object_size + 16);
    std::fill(guarded.begin(), guarded.end(), 0x5a);
    fixture.create(true, 2);
    const auto first_queue = read_word(fixture.memory, mutex_address + queue_offset);
    require(fixture.mutexes.lock(mutex_address, 1, 0) == CELL_OK, "Initial acquisition failed");
    require(read_word(fixture.memory, mutex_address) == 1, "Owner ID is not big-endian");
    require(read_word(fixture.memory, mutex_address + recursion_offset) == 1, "Initial depth is incorrect");
    require(fixture.mutexes.lock(mutex_address, 1, 0) == CELL_OK, "Recursive acquisition failed");
    require(read_word(fixture.memory, mutex_address + recursion_offset) == 2, "Recursive depth is incorrect");
    const fnr4::FileBytes before_failure(guarded.begin(), guarded.end());
    require(fixture.mutexes.try_lock(mutex_address, 2) == CELL_EBUSY, "Try-lock acquired an owned mutex");
    require(fixture.mutexes.unlock(mutex_address, 2) == CELL_EPERM, "Foreign unlock was accepted");
    require(fixture.mutexes.destroy(mutex_address) == CELL_EBUSY, "Owned mutex was destroyed");
    require(fixture.mutexes.lock(mutex_address, 2, 1) == CELL_ENOSYS, "Priority contention was falsely implemented");
    require(std::equal(guarded.begin(), guarded.end(), before_failure.begin()), "Failed operations changed mutex bytes");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_OK, "Recursive unlock failed");
    require(fixture.mutexes.try_lock(mutex_address, 2) == CELL_EBUSY, "Partial unlock released ownership");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_OK, "Final unlock failed");
    require(read_word(fixture.memory, mutex_address) == 0, "Unlock retained ownership");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_EPERM, "Unlock of free mutex was accepted");
    require(fixture.mutexes.destroy(mutex_address) == CELL_OK, "Free mutex destruction failed");
    const auto cleared = fixture.memory.view(mutex_address, object_size);
    require(std::all_of(cleared.begin(), cleared.end(), [](auto byte) { return byte == 0; }), "Destroyed object was not cleared");
    require(!fixture.mutexes.inspect(mutex_address), "Destroyed resource remains registered");
    require(fixture.mutexes.try_lock(mutex_address, 1) == CELL_ESRCH, "Destroyed resource was acquired");
    fixture.create();
    require(read_word(fixture.memory, mutex_address + queue_offset) > first_queue, "Recreation reused a stale queue ID");
    require(fixture.mutexes.lock(mutex_address, 1, 0) == CELL_OK, "Recreated resource cannot be acquired");
    require(fixture.mutexes.lock(mutex_address, 1, 1) == CELL_EDEADLK, "Nonrecursive re-lock was accepted");
    require(fixture.mutexes.try_lock(mutex_address, 1) == CELL_EDEADLK, "Nonrecursive try-lock was accepted");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_OK, "Recreated resource cannot be released");
    require(guarded.front() == 0x5a && guarded.back() == 0x5a, "Synchronization overwrote adjacent bytes");
}

void check_invalid_state() {
    Fixture fixture;
    fixture.create();
    require(fixture.mutexes.lock(0, 1, 0) == CELL_EFAULT, "Null mutex accepted");
    require(fixture.mutexes.unlock(mutex_address + 1, 1) == CELL_EALIGN, "Misaligned mutex accepted");
    require(fixture.mutexes.destroy(image_address + 512) == CELL_EFAULT, "Unmapped mutex accepted");
    require(fixture.mutexes.try_lock(second_mutex_address, 1) == CELL_ESRCH, "Unregistered mutex accepted");
    require(fixture.mutexes.lock(mutex_address, 0, 0) == CELL_ESRCH, "Zero thread ID accepted");
    require(fixture.mutexes.lock(mutex_address, 0x100000001ull, 0) == CELL_ESRCH, "Truncated thread ID accepted");
    auto queue_bytes = fixture.memory.view(mutex_address + queue_offset, 4);
    queue_bytes.back() ^= 1;
    require(fixture.mutexes.try_lock(mutex_address, 1) == CELL_ESTAT, "Modified queue ID accepted");
    require(fixture.mutexes.destroy(mutex_address) == CELL_ESTAT, "Modified resource destroyed");
    queue_bytes.back() ^= 1;
    require(fixture.mutexes.try_lock(mutex_address, 1) == CELL_OK, "Rejected operation corrupted host state");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_OK, "Cleanup failed");
}

void check_fifo() {
    Fixture fixture;
    fixture.create();
    require(fixture.mutexes.lock(mutex_address, 1, 0) == CELL_OK, "Owner acquisition failed");
    std::array<std::uint32_t, 2> results{};
    std::vector<unsigned> order;
    auto waiter = [&](unsigned index) {
        const auto identity = index + 2;
        results[index] = fixture.mutexes.lock(mutex_address, identity, 0);
        if (results[index] == CELL_OK) {
            order.push_back(identity);
            results[index] = fixture.mutexes.unlock(mutex_address, identity);
        }
    };
    std::jthread first(waiter, 0);
    fixture.wait_for_waiters(1);
    std::jthread second(waiter, 1);
    fixture.wait_for_waiters(2);
    require(read_word(fixture.memory, mutex_address + waiter_offset) == 2, "Incorrect guest waiter count");
    require(fixture.mutexes.try_lock(mutex_address, 4) == CELL_EBUSY, "Try-lock bypassed waiters");
    require(fixture.mutexes.destroy(mutex_address) == CELL_EBUSY, "Waiting resource was destroyed");
    fixture.create(false, 1, second_mutex_address);
    require(fixture.mutexes.lock(second_mutex_address, 5, 0) == CELL_OK, "Wait blocked the entire mutex registry");
    require(fixture.mutexes.unlock(second_mutex_address, 5) == CELL_OK, "Independent mutex release failed");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_OK, "Owner release failed");
    first.join();
    second.join();
    require(results[0] == CELL_OK && results[1] == CELL_OK, "FIFO wait failed");
    require(order == std::vector<unsigned>{2, 3}, "Waiters acquired out of FIFO order");
    require(read_word(fixture.memory, mutex_address + waiter_offset) == 0, "Completed waiters remain in guest state");
}

void check_timeout() {
    Fixture fixture;
    fixture.create();
    require(fixture.mutexes.lock(mutex_address, 1, 0) == CELL_OK, "Owner acquisition failed");
    std::uint32_t timed_result = CELL_OK;
    std::uint32_t long_result = CELL_OK;
    const auto started = std::chrono::steady_clock::now();
    std::jthread timed([&] { timed_result = fixture.mutexes.lock(mutex_address, 2, 20000); });
    std::jthread long_wait([&] {
        long_result = fixture.mutexes.lock(mutex_address, 3, std::numeric_limits<std::uint64_t>::max());
        if (long_result == CELL_OK) {
            long_result = fixture.mutexes.unlock(mutex_address, 3);
        }
    });
    timed.join();
    require(timed_result == CELL_ETIMEDOUT, "Contended wait did not time out");
    require(std::chrono::steady_clock::now() - started >= std::chrono::milliseconds(20), "Wait expired early");
    fixture.wait_for_waiters(1);
    const auto status = fixture.mutexes.inspect(mutex_address);
    require(status && status->owner == 1 && status->waiter_count == 1, "Timeout corrupted ownership or remaining waiter");
    require(fixture.mutexes.unlock(mutex_address, 1) == CELL_OK, "Owner release failed");
    long_wait.join();
    require(long_result == CELL_OK, "Large timeout overflowed or timed out early");
}

void check_exclusion() {
    Fixture fixture;
    fixture.create();
    std::barrier start(2);
    std::atomic<std::uint32_t> failure = CELL_OK;
    unsigned counter = 0;
    auto worker = [&](unsigned identity) {
        start.arrive_and_wait();
        for (unsigned iteration = 0; iteration < 1000; ++iteration) {
            const auto result = fixture.mutexes.lock(mutex_address, identity, 0);
            if (result != CELL_OK) {
                failure = result;
                return;
            }
            const auto previous = counter;
            std::this_thread::yield();
            counter = previous + 1;
            const auto unlock_result = fixture.mutexes.unlock(mutex_address, identity);
            if (unlock_result != CELL_OK) {
                failure = unlock_result;
                return;
            }
        }
    };
    std::jthread first(worker, 1);
    std::jthread second(worker, 2);
    first.join();
    second.join();
    require(failure == CELL_OK && counter == 2000, "Mutex failed to exclude concurrent updates");
    require(fixture.mutexes.destroy(mutex_address) == CELL_OK, "Completed mutex remains busy");
}

}  // namespace

int main() {
    try {
        check_lifecycle();
        check_invalid_state();
        check_fifo();
        check_timeout();
        check_exclusion();
        std::cout << "Lightweight mutex ownership, waiting, timeout and lifecycle checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
