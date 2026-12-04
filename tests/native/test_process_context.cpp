#include "process_context.hpp"
#include "startup_layout.hpp"
#include "lightweight_mutex.hpp"
#include "ps3emu/error_codes.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {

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
    throw std::runtime_error("Invalid process memory or context was accepted");
}

fnr4::ElfImage make_image() {
    fnr4::FileBytes bytes(16);
    for (std::size_t index = 0; index < bytes.size(); ++index) {
        bytes[index] = static_cast<std::uint8_t>(index + 1);
    }
    fnr4::LoadSegment segment{0, 0x10000, bytes.size(), 64, 7};
    fnr4::LoadSegment tls{4, 0x10004, 4, 12, 4};
    return {std::move(bytes), {segment}, 0x10008, 0x10000, 0x10010, tls};
}

std::uint64_t read_pointer(const fnr4::GuestMemory& memory, std::uint64_t address) {
    std::uint64_t value = 0;
    for (const auto byte : memory.view(address, sizeof(value))) {
        value = value * 256 + byte;
    }
    return value;
}

void check_arguments(fnr4::GuestMemory& memory, const fnr4::ElfImage& image) {
    const auto context = fnr4::prepare_process_context(memory, image);
    require(context.gpr[1] % 16 == 0, "Initial stack is not ABI-aligned");
    require(context.gpr[2] == image.entry_toc, "Initial TOC differs from the image");
    require(context.gpr[3] == 1, "Initial argc must contain the boot path");
    require(context.gpr[4] >= context.gpr[1] + fnr4::startup_layout::entry_frame_size,
            "Arguments overlap the process entry frame");
    const auto path_address = read_pointer(memory, context.gpr[4]);
    const auto path_bytes = memory.view(path_address, sizeof(fnr4::startup_layout::boot_path));
    const std::string_view actual_path(reinterpret_cast<const char*>(path_bytes.data()), path_bytes.size() - 1);
    require(actual_path == fnr4::startup_layout::boot_path, "Incorrect guest argv[0]");
    require(path_bytes.back() == 0, "Guest boot path lacks its terminator");
    require(read_pointer(memory, context.gpr[4] + 8) == 0, "Guest argv lacks its null pointer");
    require(read_pointer(memory, context.gpr[5]) == 0, "Guest envp lacks its null pointer");
    require(context.gpr[6] == 0, "Unexpected environment count");
    require(context.gpr[7] == context.thread_id, "Incorrect initial thread ID");
    require(context.gpr[8] == image.tls->address, "Incorrect initial TLS address");
    require(context.gpr[9] == image.tls->file_size, "Incorrect initial TLS file size");
    require(context.gpr[10] == image.tls->memory_size, "Incorrect initial TLS memory size");
    require(context.gpr[12] == fnr4::startup_layout::process_page_size, "Incorrect process page size");
}

void check_memory(fnr4::GuestMemory& memory, const fnr4::ElfImage& image) {
    memory.verify_image(image);
    expect_rejection([&] { memory.view(0, 1); });
    expect_rejection([&] { memory.view(0x1003f, 2); });
    expect_rejection([&] { memory.view(0x10040, 1); });
    auto bss = memory.view(0x10010, 1);
    bss[0] = 0xab;
    expect_rejection([&] { memory.verify_image(image); });
    bss[0] = 0;
    memory.verify_image(image);
}

void check_tls(fnr4::GuestMemory& memory, const fnr4::ElfImage& image) {
    auto context = fnr4::prepare_process_context(memory, image);
    context.gpr[3] = context.thread_id;
    context.gpr[4] = image.tls->address;
    context.gpr[5] = image.tls->file_size;
    context.gpr[6] = image.tls->memory_size;
    context.gpr[13] = 0;
    auto destination = memory.view(fnr4::startup_layout::tls_image_base,
                                   static_cast<std::size_t>(image.tls->memory_size));
    std::fill(destination.begin(), destination.end(), 0xff);
    ppu_context expected;
    std::memcpy(&expected, &context, sizeof(context));
    expected.gpr[3] = 0;
    expected.gpr[13] = fnr4::startup_layout::tls_image_base + fnr4::startup_layout::tls_thread_pointer_offset;
    fnr4::initialize_process_tls(memory, image, context);
    require(std::memcmp(&expected, &context, sizeof(context)) == 0, "TLS initialization changed unrelated context state");
    const auto source = memory.view(image.tls->address, static_cast<std::size_t>(image.tls->file_size));
    require(std::equal(source.begin(), source.end(), destination.begin()), "TLS template was not copied");
    require(std::all_of(destination.begin() + 4, destination.end(), [](auto byte) { return byte == 0; }),
            "TLS tail retains stale data");
    for (unsigned argument_register = 3; argument_register <= 6; ++argument_register) {
        auto invalid = expected;
        invalid.gpr[3] = invalid.thread_id;
        invalid.gpr[argument_register] += 1;
        expect_rejection([&] { fnr4::initialize_process_tls(memory, image, invalid); });
    }
    auto no_template = image;
    no_template.tls.reset();
    expect_rejection([&] { fnr4::initialize_process_tls(memory, no_template, context); });
}

void check_mutex_creation(fnr4::GuestMemory& memory) {
    constexpr std::uint64_t mutex_address = 0x10010;
    constexpr std::uint64_t attributes_address = 0x10028;
    const auto attributes = memory.view(attributes_address, 16);
    std::fill(attributes.begin(), attributes.end(), 0);
    attributes[3] = 2;
    attributes[7] = 0x20;
    const auto prefix = memory.view(mutex_address - 8, 8);
    const fnr4::FileBytes prefix_before(prefix.begin(), prefix.end());
    fnr4::LightweightMutexRegistry mutexes(memory);
    require(mutexes.create(mutex_address, attributes_address) == CELL_OK, "Host mutex creation failed");
    const std::array<std::uint8_t, 24> expected = {
        0, 0, 0, 0, 0, 0, 0, 0,  // owner and waiter
        0, 0, 0, 0x22,            // protocol and recursion attributes
        0, 0, 0, 0,               // recursion count
        0, 0, 0, 1,               // opaque queue ID
        0, 0, 0, 0,               // padding
    };
    const auto actual = memory.view(mutex_address, expected.size());
    require(std::equal(actual.begin(), actual.end(), expected.begin()), "Incorrect mutex ABI bytes");
    require(std::equal(prefix.begin(), prefix.end(), prefix_before.begin()), "Mutex creation overwrote adjacent bytes");
    require(attributes[3] == 2 && attributes[7] == 0x20, "Mutex creation overwrote its attributes");
    require(mutexes.create(mutex_address, attributes_address) == CELL_EBUSY, "Duplicate mutex was accepted");
    require(mutexes.create(0, attributes_address) == CELL_EFAULT, "Null mutex pointer was accepted");
    require(mutexes.create(mutex_address + 1, attributes_address) == CELL_EALIGN, "Misaligned mutex was accepted");
    require(mutexes.create(0x10038, attributes_address) == CELL_EFAULT, "Out-of-range mutex was accepted");
    attributes[7] = 0x99;
    require(mutexes.create(mutex_address, attributes_address) == CELL_EINVAL, "Invalid recursion flags were accepted");
    attributes[7] = 0x20;
    attributes[3] = 3;
    require(mutexes.create(mutex_address, attributes_address) == CELL_ENOSYS, "Priority inheritance was falsely accepted");
    attributes[3] = 2;
    require(std::equal(actual.begin(), actual.end(), expected.begin()), "Failed creation changed existing mutex bytes");

    fnr4::LightweightMutexRegistry concurrent_registry(memory);
    std::array<std::uint32_t, 2> results{};
    std::jthread first([&] { results[0] = concurrent_registry.create(mutex_address, attributes_address); });
    std::jthread second([&] { results[1] = concurrent_registry.create(mutex_address, attributes_address); });
    first.join();
    second.join();
    std::sort(results.begin(), results.end());
    require(results[0] == CELL_OK && results[1] == CELL_EBUSY, "Concurrent creation allocated duplicate mutexes");
}

void check_thread_id(fnr4::GuestMemory& memory, const fnr4::ElfImage& image) {
    constexpr std::uint64_t output_address = 0x10020;
    const auto guarded = memory.view(output_address - 8, 24);
    std::fill(guarded.begin(), guarded.end(), 0xcc);
    auto context = fnr4::prepare_process_context(memory, image);
    context.thread_id = 0x1122334455667788ull;
    ppu_context expected;
    std::memcpy(&expected, &context, sizeof(context));
    require(fnr4::query_thread_id(memory, context, output_address) == CELL_OK, "Thread identity query failed");
    require(read_pointer(memory, output_address) == context.thread_id, "Thread identity was truncated or has incorrect endianness");
    require(std::memcmp(&context, &expected, sizeof(context)) == 0, "Identity query changed unrelated context state");
    require(guarded.front() == 0xcc && guarded.back() == 0xcc, "Identity query changed adjacent bytes");
    const fnr4::FileBytes before_failure(guarded.begin(), guarded.end());
    require(fnr4::query_thread_id(memory, context, 0) == CELL_EFAULT, "Null identity output accepted");
    require(fnr4::query_thread_id(memory, context, output_address + 1) == CELL_EALIGN, "Misaligned identity output accepted");
    require(fnr4::query_thread_id(memory, context, 0x10040) == CELL_EFAULT, "Unmapped identity output accepted");
    require(fnr4::query_thread_id(memory, context, 0x100000000ull + output_address) == CELL_EFAULT,
            "Identity output pointer was truncated");
    context.thread_id = 0;
    require(fnr4::query_thread_id(memory, context, output_address) == CELL_ESRCH, "Zero thread identity accepted");
    require(std::equal(guarded.begin(), guarded.end(), before_failure.begin()), "Failed query changed output bytes");
}

}  // namespace

int main() {
    try {
        const auto image = make_image();
        fnr4::GuestMemory memory(image);
        check_memory(memory, image);
        check_arguments(memory, image);
        check_tls(memory, image);
        check_thread_id(memory, image);
        check_mutex_creation(memory);
        std::cout << "Process memory, arguments, TLS, identity and mutex creation verified\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
