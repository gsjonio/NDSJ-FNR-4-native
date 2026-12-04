#pragma once

#include "game_inputs.hpp"

#include <memory>
#include <span>

namespace fnr4 {

class GuestMemory {
public:
    explicit GuestMemory(const ElfImage& image);
    GuestMemory(const GuestMemory&) = delete;
    GuestMemory& operator=(const GuestMemory&) = delete;

    std::uint8_t* base() const;
    std::span<std::uint8_t> view(std::uint64_t address, std::size_t size) const;
    void verify_image(const ElfImage& image) const;

private:
    void map(std::uint64_t address, std::uint64_t size);
    static void release_arena(std::uint8_t* pointer);

    struct Range { std::uint64_t address; std::uint64_t end; };
    std::unique_ptr<std::uint8_t, decltype(&release_arena)> arena_;
    std::vector<Range> ranges_;
};

}  // namespace fnr4
