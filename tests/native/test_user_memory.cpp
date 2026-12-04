#include "user_memory.hpp"
#include "startup_layout.hpp"
#include "ps3emu/error_codes.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

namespace {

constexpr std::uint32_t output_address = 0x10000;
constexpr std::uint32_t query_address = output_address + 16;
constexpr std::uint32_t small_page = 64 * 1024;
constexpr std::uint32_t large_page = 1024 * 1024;
constexpr std::uint32_t budget = 213 * large_page;

void require(bool condition, std::string_view reason) {
    if (!condition) {
        throw std::runtime_error(std::string(reason));
    }
}

void expect_rejection(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Invalid guest memory operation was accepted");
}

fnr4::ElfImage make_image() {
    fnr4::FileBytes bytes(32, 0xa5);
    fnr4::LoadSegment segment{0, output_address, bytes.size(), 64, 7};
    return {std::move(bytes), {segment}, output_address, output_address, output_address, std::nullopt};
}

std::uint32_t read_word(const fnr4::GuestMemory& memory, std::uint64_t address) {
    std::uint32_t value = 0;
    for (const auto byte : memory.view(address, sizeof(value))) {
        value = value * 256 + byte;
    }
    return value;
}

void check_query(fnr4::GuestMemory& memory, fnr4::UserMemory& pool, std::uint32_t available) {
    auto buffer = memory.view(query_address - 1, 10);
    std::fill(buffer.begin(), buffer.end(), 0xcc);
    require(pool.query(query_address) == CELL_OK, "Memory size query failed");
    require(read_word(memory, query_address) == budget, "Incorrect total memory budget");
    require(read_word(memory, query_address + 4) == available, "Incorrect available memory accounting");
    require(buffer.front() == 0xcc && buffer.back() == 0xcc, "Memory query overwrote adjacent bytes");
}

void check_allocations(fnr4::GuestMemory& memory, fnr4::UserMemory& pool) {
    check_query(memory, pool, budget);
    require(pool.allocate(1, 0x200, output_address) == CELL_OK, "Small allocation failed");
    const auto first = read_word(memory, output_address);
    require(first % small_page == 0, "Small allocation is misaligned");
    auto contents = memory.view(first, small_page);
    require(std::all_of(contents.begin(), contents.end(), [](auto byte) { return byte == 0; }),
            "Allocated memory was not zero-filled");
    std::fill(contents.begin(), contents.end(), 0xdd);
    check_query(memory, pool, budget - small_page);
    require(pool.allocate(large_page + 1, 0x400, output_address) == CELL_OK, "Large allocation failed");
    const auto second = read_word(memory, output_address);
    require(second % large_page == 0, "Large allocation is misaligned");
    require(second >= static_cast<std::uint64_t>(first) + small_page, "Live allocations overlap");
    memory.view(second, 2 * large_page).back() = 0x12;
    check_query(memory, pool, budget - small_page - 2 * large_page);
    require(pool.release(first) == CELL_OK, "Allocation release failed");
    expect_rejection([&] { memory.view(first, 1); });
    MEMORY_BASIC_INFORMATION state{};
    require(VirtualQuery(memory.base() + first, &state, sizeof(state)) != 0, "Cannot inspect host memory");
    require(state.State == MEM_RESERVE, "Released memory remains committed on the host");
    require(pool.release(first) == CELL_EINVAL, "Double release was accepted");
    require(pool.allocate(small_page, 0x200, output_address) == CELL_OK, "Hole reuse failed");
    require(read_word(memory, output_address) == first, "Freed allocation was not reused");
    contents = memory.view(first, small_page);
    require(std::all_of(contents.begin(), contents.end(), [](auto byte) { return byte == 0; }),
            "Reused allocation exposed stale contents");
    require(pool.release(first) == CELL_OK && pool.release(second) == CELL_OK, "Cleanup failed");
    check_query(memory, pool, budget);
}

void check_errors(fnr4::GuestMemory& memory, fnr4::UserMemory& pool) {
    const auto original_output = read_word(memory, output_address);
    require(pool.allocate(0, 0x200, output_address) == CELL_EINVAL, "Empty allocation accepted");
    require(pool.allocate(0x100000000ull, 0x200, output_address) == CELL_EINVAL, "Oversized allocation accepted");
    require(pool.allocate(0xffffffff, 0x400, output_address) == CELL_EINVAL, "Rounded size overflow accepted");
    require(pool.allocate(1, 0x600, output_address) == CELL_EINVAL, "Combined page flags accepted");
    require(pool.allocate(1, 0, output_address) == CELL_EINVAL, "Missing page flag accepted");
    require(pool.allocate(1, 0x200, 0) == CELL_EFAULT, "Null output pointer accepted");
    require(pool.allocate(1, 0x200, output_address + 1) == CELL_EALIGN, "Misaligned output accepted");
    require(pool.allocate(1, 0x200, output_address + 64) == CELL_EFAULT, "Unmapped output accepted");
    require(pool.allocate(1, 0x200, 0x100000000ull + output_address) == CELL_EFAULT, "Truncated output pointer");
    require(pool.allocate(budget + 1, 0x200, output_address) == CELL_ENOMEM, "Budget overflow accepted");
    require(read_word(memory, output_address) == original_output, "Failed allocation changed the output pointer");
    require(pool.query(0) == CELL_EFAULT, "Null query accepted");
    require(pool.query(query_address + 1) == CELL_EALIGN, "Misaligned query accepted");
    require(pool.query(output_address + 60) == CELL_EFAULT, "Truncated query buffer accepted");
    require(pool.release(0) == CELL_EINVAL, "Null release accepted");
    require(pool.release(output_address) == CELL_EINVAL, "Image memory release accepted");
    require(pool.release(fnr4::startup_layout::stack_top - fnr4::startup_layout::stack_size) == CELL_EINVAL,
            "Stack release accepted");
    expect_rejection([&] { memory.release_region(output_address, 64); });
    check_query(memory, pool, budget);
}

void check_exhaustion(fnr4::GuestMemory& memory, fnr4::UserMemory& pool) {
    require(pool.allocate(budget, 0x400, output_address) == CELL_OK, "Full budget allocation failed");
    const auto address = read_word(memory, output_address);
    memory.view(address, budget).back() = 0x42;
    check_query(memory, pool, 0);
    require(pool.allocate(1, 0x200, output_address) == CELL_ENOMEM, "Exhausted pool allowed allocation");
    require(read_word(memory, output_address) == address, "Failed allocation changed the output pointer");
    require(pool.release(address + small_page) == CELL_EINVAL, "Interior pointer release accepted");
    require(pool.release(0x100000000ull + address) == CELL_EINVAL, "Truncated release pointer");
    check_query(memory, pool, 0);
    require(pool.release(address) == CELL_OK, "Full budget release failed");
    check_query(memory, pool, budget);
}

void check_concurrency(fnr4::GuestMemory& memory, fnr4::UserMemory& pool) {
    std::array<std::uint32_t, 2> results{};
    std::thread first([&] { results[0] = pool.allocate(1, 0x200, output_address); });
    std::thread second([&] { results[1] = pool.allocate(1, 0x200, output_address + 4); });
    first.join();
    second.join();
    require(results[0] == CELL_OK && results[1] == CELL_OK, "Concurrent allocation failed");
    const auto first_address = read_word(memory, output_address);
    const auto second_address = read_word(memory, output_address + 4);
    require(first_address != second_address, "Concurrent allocations overlap");
    check_query(memory, pool, budget - 2 * small_page);
    require(pool.release(first_address) == CELL_OK && pool.release(second_address) == CELL_OK,
            "Concurrent allocation cleanup failed");
    check_query(memory, pool, budget);
}

}  // namespace

int main() {
    try {
        const auto image = make_image();
        fnr4::GuestMemory memory(image);
        fnr4::UserMemory pool(memory);
        check_allocations(memory, pool);
        check_errors(memory, pool);
        check_exhaustion(memory, pool);
        check_concurrency(memory, pool);
        auto conflicting_image = make_image();
        conflicting_image.load_segments[0].address = fnr4::user_memory_layout::pool_base;
        fnr4::GuestMemory conflicting_memory(conflicting_image);
        expect_rejection([&] { fnr4::UserMemory rejected_pool(conflicting_memory); });
        std::cout << "User memory allocation, accounting and release checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
