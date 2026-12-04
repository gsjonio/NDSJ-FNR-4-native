#include "ppu_memory.hpp"
#include "ppu_recomp.h"
#include "reservation_cases.hpp"

#include <algorithm>
#include <barrier>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

namespace {

constexpr std::uint64_t data_address = 0x10000;
constexpr std::size_t data_size = 512;
fnr4::PpuMemory* test_memory = nullptr;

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
    throw std::runtime_error("Invalid PPU memory access was accepted");
}

void check_reservations(fnr4::PpuMemory& memory) {
    int first_context = 0;
    int second_context = 0;
    memory.write(data_address, 4, 0x11223344);
    require(memory.load_reserve(&first_context, data_address, 4) == 0x11223344, "Incorrect reserved word");
    require(memory.store_conditional(&first_context, data_address, 4, 0xaabbccdd), "Valid store failed");
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Store reused a consumed reservation");
    memory.load_reserve(&first_context, data_address, 4);
    memory.write(data_address, 4, 0xaabbccdd);
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Same-value write preserved reservation");
    memory.load_reserve(&first_context, data_address, 4);
    memory.write(data_address, 4, 0);
    memory.write(data_address, 4, 0xaabbccdd);
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "ABA write preserved reservation");
    memory.load_reserve(&first_context, data_address, 4);
    memory.write(data_address + 127, 2, 0);
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Overlapping line write preserved reservation");
    memory.load_reserve(&first_context, data_address, 4);
    memory.write(data_address + 128, 4, 0);
    require(memory.store_conditional(&first_context, data_address, 4, 7), "Unrelated line invalidated reservation");
    memory.load_reserve(&first_context, data_address, 4);
    memory.load_reserve(&second_context, data_address + 8, 8);
    require(memory.store_conditional(&second_context, data_address + 8, 8, 0x123456789abcdef0ull), "Doubleword store failed");
    require(memory.read(data_address + 8, 8) == 0x123456789abcdef0ull, "Incorrect doubleword endian conversion");
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Other context write did not invalidate line");
    memory.load_reserve(&first_context, data_address, 4);
    memory.load_reserve(&first_context, data_address + 128, 4);
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Context retained its previous reservation");
    require(!memory.store_conditional(&first_context, data_address + 128, 4, 0), "Failed attempt retained reservation");
    memory.load_reserve(&first_context, data_address, 8);
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Mismatched reservation size accepted");
    memory.load_reserve(&first_context, data_address, 4);
    memory.invalidate_reservations();
    require(!memory.store_conditional(&first_context, data_address, 4, 0), "Import boundary retained reservation");
    expect_rejection([&] { memory.load_reserve(nullptr, data_address, 4); });
    expect_rejection([&] { memory.load_reserve(&first_context, data_address + 1, 4); });
    expect_rejection([&] { memory.store_conditional(&first_context, data_address + 1, 4, 0); });
    expect_rejection([&] { memory.load_reserve(&first_context, data_address, 2); });
    expect_rejection([&] { memory.load_reserve(&first_context, data_address + data_size, 4); });
    expect_rejection([&] { memory.write(data_address, 3, 0); });
    expect_rejection([&] { memory.read(data_address + data_size - 1, 8); });
}

void check_concurrency(fnr4::PpuMemory& memory) {
    memory.write(data_address, 4, 0);
    std::barrier both_reserved(2);
    auto increment = [&](int identity) {
        for (unsigned iteration = 0; iteration < 1000; ++iteration) {
            auto previous = memory.load_reserve(&identity, data_address, 4);
            if (iteration == 0) {
                both_reserved.arrive_and_wait();
            }
            while (!memory.store_conditional(&identity, data_address, 4, previous + 1)) {
                previous = memory.load_reserve(&identity, data_address, 4);
            }
        }
    };
    std::thread first(increment, 1);
    std::thread second(increment, 2);
    first.join();
    second.join();
    require(memory.read(data_address, 4) == 2000, "Concurrent reserved increments lost an update");
}

void check_generated_instructions(fnr4::PpuMemory& memory) {
    ppu_context context{};
    context.gpr[0] = 0xfeedface;
    context.gpr[4] = data_address;
    context.gpr[6] = 0xaabbccdd;
    context.cr = 0xabcdef12;
    context.xer = 0x80000000;
    memory.write(data_address, 4, 0x11223344);
    synthetic_lwarx(&context);
    require(context.gpr[3] == 0x11223344, "Generated lwarx used GPR zero as its base");
    synthetic_stwcx(&context);
    require(memory.read(data_address, 4) == 0xaabbccdd, "Generated stwcx did not store");
    require(context.cr == 0x3bcdef12, "Successful store did not preserve CR fields and XER summary overflow");
    synthetic_stwcx(&context);
    require(context.cr == 0x1bcdef12, "Failed store did not clear CR0 equality");
    context.gpr[5] = data_address;
    context.gpr[4] = 8;
    context.gpr[6] = 0x123456789abcdef0ull;
    context.xer = 0;
    memory.write(data_address + 8, 8, 0x8877665544332211ull);
    synthetic_ldarx(&context);
    require(context.gpr[3] == 0x8877665544332211ull, "Generated ldarx has incorrect indexed addressing");
    synthetic_stdcx(&context);
    require(memory.read(data_address + 8, 8) == context.gpr[6], "Generated stdcx did not store");
    require(context.cr == 0x2bcdef12, "Doubleword store did not copy cleared summary overflow");
}

}  // namespace

extern "C" std::uint64_t fnr4_load_reserve(ppu_context* context, std::uint64_t address, std::uint32_t size) {
    return test_memory->load_reserve(context, address, size);
}

extern "C" int fnr4_store_conditional(
    ppu_context* context, std::uint64_t address, std::uint32_t size, std::uint64_t value) {
    return test_memory->store_conditional(context, address, size, value) ? 1 : 0;
}

int main() {
    try {
        fnr4::ElfImage image{{0xa5}, {{0, data_address, 1, data_size, 7}},
                              data_address, data_address, data_address, std::nullopt};
        fnr4::GuestMemory guest(image);
        fnr4::PpuMemory memory(guest);
        test_memory = &memory;
        check_reservations(memory);
        check_concurrency(memory);
        check_generated_instructions(memory);
        const auto encoded = guest.view(data_address + 8, 8);
        require(encoded.front() == 0x12 && encoded.back() == 0xf0, "Guest bytes are not big-endian");
        std::cout << "PPU reservation, coherence and generated instruction checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
