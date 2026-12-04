#include "game_inputs.hpp"

#include <algorithm>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {

void write_integer(fnr4::FileBytes& bytes, std::size_t offset, std::uint64_t value,
                   std::size_t size, bool big_endian) {
    for (std::size_t index = 0; index < size; ++index) {
        const auto destination = big_endian ? size - 1 - index : index;
        bytes.at(offset + destination) = static_cast<std::uint8_t>(value & 0xff);
        value >>= 8;
    }
}

void write_text(fnr4::FileBytes& bytes, std::size_t offset, std::string_view text) {
    std::copy(text.begin(), text.end(), bytes.begin() + static_cast<std::ptrdiff_t>(offset));
    bytes.at(offset + text.size()) = 0;
}

fnr4::FileBytes make_elf() {
    fnr4::FileBytes bytes(0x300, 0);
    write_integer(bytes, 0, 0x7f454c46, 4, true);
    bytes[4] = 2;
    bytes[5] = 2;
    bytes[6] = 1;
    write_integer(bytes, 16, 2, 2, true);
    write_integer(bytes, 18, 21, 2, true);
    write_integer(bytes, 20, 1, 4, true);
    write_integer(bytes, 24, 0x1010, 8, true);
    write_integer(bytes, 32, 64, 8, true);
    write_integer(bytes, 52, 64, 2, true);
    write_integer(bytes, 54, 56, 2, true);
    write_integer(bytes, 56, 1, 2, true);
    write_integer(bytes, 64, 1, 4, true);
    write_integer(bytes, 68, 7, 4, true);
    write_integer(bytes, 72, 0x100, 8, true);
    write_integer(bytes, 80, 0x1000, 8, true);
    write_integer(bytes, 96, 0x200, 8, true);
    write_integer(bytes, 104, 0x300, 8, true);
    write_integer(bytes, 0x110, 0x1000, 4, true);
    write_integer(bytes, 0x114, 0x1100, 4, true);
    return bytes;
}

fnr4::FileBytes make_sfo() {
    fnr4::FileBytes bytes(85, 0);
    write_integer(bytes, 0, 0x46535000, 4, false);
    write_integer(bytes, 4, 0x101, 4, false);
    write_integer(bytes, 8, 52, 4, false);
    write_integer(bytes, 12, 69, 4, false);
    write_integer(bytes, 16, 2, 4, false);
    write_integer(bytes, 22, 0x204, 2, false);
    write_integer(bytes, 24, 10, 4, false);
    write_integer(bytes, 28, 10, 4, false);
    write_integer(bytes, 36, 9, 2, false);
    write_integer(bytes, 38, 0x204, 2, false);
    write_integer(bytes, 40, 6, 4, false);
    write_integer(bytes, 44, 6, 4, false);
    write_integer(bytes, 48, 10, 4, false);
    write_text(bytes, 52, "TITLE_ID");
    write_text(bytes, 61, "APP_VER");
    write_text(bytes, 69, "BLUS30285");
    write_text(bytes, 79, "01.00");
    return bytes;
}

void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(std::string(message));
    }
}

void expect_rejection(const std::function<void()>& action, std::string_view name) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Malformed binary was accepted: " + std::string(name));
}

void check_elf() {
    const auto valid = make_elf();
    const auto image = fnr4::inspect_executable(valid);
    require(image.entry_code == 0x1000, "Incorrect entry code");
    require(image.entry_toc == 0x1100, "Incorrect entry TOC");
    require(image.load_segments.size() == 1, "Incorrect load segment count");
    for (std::size_t length = 0; length < 64; ++length) {
        const fnr4::FileBytes truncated(valid.begin(), valid.begin() + static_cast<std::ptrdiff_t>(length));
        expect_rejection([&] { fnr4::inspect_executable(truncated); }, "truncated ELF header");
    }
    struct Mutation { std::size_t offset; std::uint64_t value; std::size_t size; };
    const Mutation mutations[] = {
        {4, 1, 1}, {5, 1, 1}, {16, 3, 2}, {18, 62, 2}, {20, 2, 4},
        {32, std::numeric_limits<std::uint64_t>::max(), 8}, {52, 63, 2},
        {54, 55, 2}, {56, 0, 2}, {72, std::numeric_limits<std::uint64_t>::max(), 8},
        {80, 0xfffffff0, 8}, {96, 0x301, 8}, {104, 0x100, 8},
        {24, 0x1200, 8}, {24, 0x1011, 8}, {68, 6, 4},
        {0x110, 0x5000, 4}, {0x110, 0x1200, 4}, {0x114, 0x5000, 4},
    };
    for (const auto& mutation : mutations) {
        auto malformed = valid;
        write_integer(malformed, mutation.offset, mutation.value, mutation.size, true);
        expect_rejection([&] { fnr4::inspect_executable(malformed); }, "invalid ELF field");
    }
    auto overlapping = valid;
    std::copy_n(valid.begin() + 64, 56, overlapping.begin() + 120);
    write_integer(overlapping, 56, 2, 2, true);
    expect_rejection([&] { fnr4::inspect_executable(overlapping); }, "overlapping segments");
    auto empty_segment = valid;
    write_integer(empty_segment, 56, 2, 2, true);
    write_integer(empty_segment, 120, 1, 4, true);
    write_integer(empty_segment, 128, empty_segment.size(), 8, true);
    require(fnr4::inspect_executable(empty_segment).load_segments.size() == 1,
            "Empty segments must not be counted as mapped memory");
}

void check_metadata() {
    const auto valid = make_sfo();
    const auto identity = fnr4::inspect_metadata(valid);
    require(identity.title_id == "BLUS30285", "Incorrect title identity");
    for (std::size_t length = 0; length < valid.size(); ++length) {
        const fnr4::FileBytes truncated(valid.begin(), valid.begin() + static_cast<std::ptrdiff_t>(length));
        expect_rejection([&] { fnr4::inspect_metadata(truncated); }, "truncated metadata");
    }
    auto wrong_title = valid;
    wrong_title[69] = 'X';
    expect_rejection([&] { fnr4::inspect_metadata(wrong_title); }, "wrong title");
    auto wrong_version = valid;
    wrong_version[83] = '1';
    expect_rejection([&] { fnr4::inspect_metadata(wrong_version); }, "wrong version");
    auto invalid_capacity = valid;
    write_integer(invalid_capacity, 28, 9, 4, false);
    expect_rejection([&] { fnr4::inspect_metadata(invalid_capacity); }, "invalid value capacity");
    auto invalid_keys = valid;
    write_integer(invalid_keys, 8, 20, 4, false);
    expect_rejection([&] { fnr4::inspect_metadata(invalid_keys); }, "overlapping metadata tables");
}

void check_tls() {
    auto valid = make_elf();
    write_integer(valid, 56, 2, 2, true);
    constexpr std::size_t tls_record = 120;
    write_integer(valid, tls_record, 7, 4, true);
    write_integer(valid, tls_record + 8, 0x180, 8, true);
    write_integer(valid, tls_record + 16, 0x1080, 8, true);
    write_integer(valid, tls_record + 32, 8, 8, true);
    write_integer(valid, tls_record + 40, 0x201, 8, true);
    const auto image = fnr4::inspect_executable(valid);
    require(image.tls.has_value(), "TLS template was not identified");
    require(image.tls->file_size == 8, "Incorrect TLS initialized size");
    require(image.tls->memory_size == 0x201, "Incorrect TLS zero-fill extent");
    auto duplicate = valid;
    std::copy_n(valid.begin() + tls_record, 56, duplicate.begin() + tls_record + 56);
    write_integer(duplicate, 56, 3, 2, true);
    expect_rejection([&] { fnr4::inspect_executable(duplicate); }, "duplicate TLS template");
    auto wrong_mapping = valid;
    write_integer(wrong_mapping, tls_record + 8, 0x188, 8, true);
    expect_rejection([&] { fnr4::inspect_executable(wrong_mapping); }, "TLS file mapping mismatch");
    auto too_small = valid;
    write_integer(too_small, tls_record + 40, 4, 8, true);
    expect_rejection([&] { fnr4::inspect_executable(too_small); }, "TLS file size exceeds memory");
}

}  // namespace

int main() {
    try {
        check_elf();
        check_metadata();
        check_tls();
        std::cout << "Native game input checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
