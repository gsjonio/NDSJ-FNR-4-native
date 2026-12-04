#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace fnr4 {

using FileBytes = std::vector<std::uint8_t>;

struct GameIdentity {
    std::string title_id;
    std::string application_version;
};

struct LoadSegment {
    std::uint64_t file_offset;
    std::uint64_t address;
    std::uint64_t file_size;
    std::uint64_t memory_size;
    std::uint32_t flags;
};

struct ElfImage {
    FileBytes bytes;
    std::vector<LoadSegment> load_segments;
    std::uint32_t entry_descriptor;
    std::uint32_t entry_code;
    std::uint32_t entry_toc;
    std::optional<LoadSegment> tls;
};

struct GameInputs {
    GameIdentity identity;
    ElfImage executable;
};

FileBytes read_file(const std::filesystem::path& path);
GameIdentity inspect_metadata(std::span<const std::uint8_t> bytes);
ElfImage inspect_executable(FileBytes bytes);
GameInputs inspect_game_inputs(const std::filesystem::path& game_directory,
                              const std::filesystem::path& elf_path);

}  // namespace fnr4
