#include "game_inputs.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace fnr4 {
namespace {

constexpr std::size_t elf_header_size = 64;
constexpr std::size_t elf_program_header_size = 56;
constexpr std::size_t sfo_header_size = 20;
constexpr std::size_t sfo_entry_size = 16;
constexpr std::uint16_t sfo_text_format = 0x0204;
constexpr std::uint16_t powerpc64_machine = 21;
constexpr std::uint16_t executable_type = 2;
constexpr std::uint32_t load_segment_type = 1;
constexpr std::uint32_t tls_segment_type = 7;
constexpr std::uint32_t executable_segment_flag = 1;
constexpr std::uint64_t guest_address_space_size = std::uint64_t{1} << 32;
constexpr std::size_t entry_descriptor_size = 8;
constexpr std::array<std::uint8_t, 7> elf_identity = {0x7f, 'E', 'L', 'F', 2, 2, 1};
constexpr std::array<std::uint8_t, 4> sfo_identity = {0, 'P', 'S', 'F'};

namespace elf_header {
constexpr std::size_t type = 16;
constexpr std::size_t machine = 18;
constexpr std::size_t version = 20;
constexpr std::size_t entry = 24;
constexpr std::size_t program_table = 32;
constexpr std::size_t size = 52;
constexpr std::size_t program_record_size = 54;
constexpr std::size_t program_record_count = 56;
}

namespace program_header {
constexpr std::size_t flags = 4;
constexpr std::size_t file_offset = 8;
constexpr std::size_t address = 16;
constexpr std::size_t file_size = 32;
constexpr std::size_t memory_size = 40;
}

namespace sfo_header {
constexpr std::size_t key_table = 8;
constexpr std::size_t value_table = 12;
constexpr std::size_t entry_count = 16;
}

namespace sfo_entry {
constexpr std::size_t format = 2;
constexpr std::size_t value_size = 4;
constexpr std::size_t value_capacity = 8;
constexpr std::size_t value_offset = 12;
}

enum class ByteOrder { little_endian, big_endian };

void require_range(std::uint64_t offset, std::uint64_t size, std::uint64_t limit) {
    if (offset > limit) {
        throw std::runtime_error("Binary range starts beyond its container");
    }
    const auto available_size = limit - offset;
    if (size > available_size) {
        throw std::runtime_error("Binary range exceeds its container");
    }
}

class BinaryView {
public:
    BinaryView(std::span<const std::uint8_t> bytes, ByteOrder order)
        : bytes_(bytes), order_(order) {}

    std::uint16_t u16(std::size_t offset) const { return read_unsigned<std::uint16_t>(offset); }
    std::uint32_t u32(std::size_t offset) const { return read_unsigned<std::uint32_t>(offset); }
    std::uint64_t u64(std::size_t offset) const { return read_unsigned<std::uint64_t>(offset); }

    std::string text(std::size_t offset, std::size_t capacity) const {
        require_range(offset, capacity, bytes_.size());
        std::string result;
        for (std::size_t index = 0; index < capacity; ++index) {
            const auto byte = bytes_[offset + index];
            if (byte == 0) {
                return result;
            }
            result.push_back(static_cast<char>(byte));
        }
        throw std::runtime_error("Binary text is not null-terminated within its bounds");
    }

private:
    template <typename Integer>
    Integer read_unsigned(std::size_t offset) const {
        require_range(offset, sizeof(Integer), bytes_.size());
        Integer result = 0;
        for (std::size_t index = 0; index < sizeof(Integer); ++index) {
            std::size_t byte_index = index;
            if (order_ == ByteOrder::little_endian) {
                byte_index = sizeof(Integer) - 1 - index;
            }
            const auto next_byte = bytes_[offset + byte_index];
            constexpr auto bits_per_byte = std::numeric_limits<std::uint8_t>::digits;
            result = static_cast<Integer>((result << bits_per_byte) | next_byte);
        }
        return result;
    }

    std::span<const std::uint8_t> bytes_;
    ByteOrder order_;
};

bool contains_memory(const LoadSegment& segment, std::uint64_t address, std::uint64_t size) {
    if (address < segment.address) {
        return false;
    }
    const auto segment_offset = address - segment.address;
    if (segment_offset > segment.memory_size) {
        return false;
    }
    return size <= segment.memory_size - segment_offset;
}

std::size_t file_offset_for(const ElfImage& image, std::uint64_t address, std::size_t size) {
    for (const auto& segment : image.load_segments) {
        if (!contains_memory(segment, address, size)) {
            continue;
        }
        const auto segment_offset = address - segment.address;
        require_range(segment_offset, size, segment.file_size);
        return static_cast<std::size_t>(segment.file_offset + segment_offset);
    }
    throw std::runtime_error("ELF entry descriptor is outside initialized load segments");
}

void inspect_entry(ElfImage& image) {
    if (image.entry_descriptor % alignof(std::uint32_t) != 0) {
        throw std::runtime_error("ELF entry descriptor is not word-aligned");
    }
    const auto descriptor_offset = file_offset_for(image, image.entry_descriptor, entry_descriptor_size);
    const BinaryView reader(image.bytes, ByteOrder::big_endian);
    image.entry_code = reader.u32(descriptor_offset);
    image.entry_toc = reader.u32(descriptor_offset + sizeof(std::uint32_t));
    if (image.entry_code % alignof(std::uint32_t) != 0) {
        throw std::runtime_error("ELF entry code is not word-aligned");
    }
    file_offset_for(image, image.entry_code, sizeof(std::uint32_t));
    bool code_is_executable = false;
    bool toc_is_mapped = false;
    for (const auto& segment : image.load_segments) {
        if (contains_memory(segment, image.entry_code, sizeof(std::uint32_t))) {
            code_is_executable = (segment.flags & executable_segment_flag) != 0;
        }
        if (contains_memory(segment, image.entry_toc, 1)) {
            toc_is_mapped = true;
        }
    }
    if (!code_is_executable) {
        throw std::runtime_error("ELF entry code is outside executable memory");
    }
    if (!toc_is_mapped) {
        throw std::runtime_error("ELF entry TOC is outside mapped memory");
    }
}

}  // namespace

FileBytes read_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) {
        throw std::runtime_error("Cannot open required game file");
    }
    const auto file_size = input.tellg();
    if (file_size < 0) {
        throw std::runtime_error("Cannot determine game file size");
    }
    FileBytes bytes(static_cast<std::size_t>(file_size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) {
        throw std::runtime_error("Cannot read complete game file");
    }
    return bytes;
}

GameIdentity inspect_metadata(std::span<const std::uint8_t> bytes) {
    require_range(0, sfo_header_size, bytes.size());
    if (!std::equal(sfo_identity.begin(), sfo_identity.end(), bytes.begin())) {
        throw std::runtime_error("Invalid PARAM.SFO signature");
    }
    const BinaryView reader(bytes, ByteOrder::little_endian);
    const auto keys_offset = reader.u32(sfo_header::key_table);
    const auto values_offset = reader.u32(sfo_header::value_table);
    const auto entry_count = reader.u32(sfo_header::entry_count);
    const auto entries_size = std::uint64_t{entry_count} * sfo_entry_size;
    require_range(sfo_header_size, entries_size, keys_offset);
    require_range(keys_offset, 0, values_offset);
    require_range(values_offset, 0, bytes.size());

    GameIdentity identity;
    for (std::uint32_t index = 0; index < entry_count; ++index) {
        const auto entry_offset = sfo_header_size + index * sfo_entry_size;
        const auto key_offset = std::uint64_t{keys_offset} + reader.u16(entry_offset);
        require_range(key_offset, 1, values_offset);
        const auto field_name = reader.text(static_cast<std::size_t>(key_offset), values_offset - key_offset);
        if (field_name != "TITLE_ID" && field_name != "APP_VER") {
            continue;
        }
        const auto format = reader.u16(entry_offset + sfo_entry::format);
        const auto value_size = reader.u32(entry_offset + sfo_entry::value_size);
        const auto value_capacity = reader.u32(entry_offset + sfo_entry::value_capacity);
        const auto relative_value_offset = reader.u32(entry_offset + sfo_entry::value_offset);
        const auto value_offset = std::uint64_t{values_offset} + relative_value_offset;
        if (format != sfo_text_format) {
            throw std::runtime_error("Required PARAM.SFO field is not text");
        }
        if (value_size > value_capacity) {
            throw std::runtime_error("PARAM.SFO value exceeds its capacity");
        }
        const auto value = reader.text(static_cast<std::size_t>(value_offset), value_size);
        if (field_name == "TITLE_ID") {
            if (!identity.title_id.empty()) {
                throw std::runtime_error("Duplicate TITLE_ID in PARAM.SFO");
            }
            identity.title_id = value;
        } else {
            if (!identity.application_version.empty()) {
                throw std::runtime_error("Duplicate APP_VER in PARAM.SFO");
            }
            identity.application_version = value;
        }
    }
    if (identity.title_id != "BLUS30285") {
        throw std::runtime_error("This prototype requires BLUS30285");
    }
    if (identity.application_version != "01.00") {
        throw std::runtime_error("This prototype requires application version 01.00");
    }
    return identity;
}

ElfImage inspect_executable(FileBytes bytes) {
    require_range(0, elf_header_size, bytes.size());
    if (!std::equal(elf_identity.begin(), elf_identity.end(), bytes.begin())) {
        throw std::runtime_error("Expected a big-endian ELF64 version 1 executable");
    }
    const BinaryView reader(bytes, ByteOrder::big_endian);
    if (reader.u16(elf_header::type) != executable_type) {
        throw std::runtime_error("Expected an ELF executable image");
    }
    if (reader.u16(elf_header::machine) != powerpc64_machine) {
        throw std::runtime_error("Expected the PowerPC64 machine type");
    }
    if (reader.u32(elf_header::version) != 1) {
        throw std::runtime_error("Invalid ELF header version");
    }
    if (reader.u16(elf_header::size) != elf_header_size) {
        throw std::runtime_error("Invalid ELF header size");
    }
    const auto entry = reader.u64(elf_header::entry);
    require_range(entry, entry_descriptor_size, guest_address_space_size);
    const auto table_offset = reader.u64(elf_header::program_table);
    const auto record_size = reader.u16(elf_header::program_record_size);
    const auto record_count = reader.u16(elf_header::program_record_count);
    if (record_size != elf_program_header_size) {
        throw std::runtime_error("Unsupported ELF program header size");
    }
    const auto table_size = std::uint64_t{record_size} * record_count;
    require_range(table_offset, table_size, bytes.size());
    std::vector<LoadSegment> segments;
    std::optional<LoadSegment> tls;
    for (std::uint16_t index = 0; index < record_count; ++index) {
        const auto record_offset = static_cast<std::size_t>(table_offset + index * record_size);
        const auto segment_type = reader.u32(record_offset);
        if (segment_type != load_segment_type && segment_type != tls_segment_type) {
            continue;
        }
        LoadSegment segment{
            reader.u64(record_offset + program_header::file_offset),
            reader.u64(record_offset + program_header::address),
            reader.u64(record_offset + program_header::file_size),
            reader.u64(record_offset + program_header::memory_size),
            reader.u32(record_offset + program_header::flags),
        };
        require_range(segment.file_offset, segment.file_size, bytes.size());
        require_range(segment.address, segment.memory_size, guest_address_space_size);
        if (segment.file_size > segment.memory_size) {
            throw std::runtime_error("ELF load segment file size exceeds memory size");
        }
        if (segment_type == tls_segment_type) {
            if (tls) {
                throw std::runtime_error("ELF contains multiple TLS templates");
            }
            tls = segment;
            continue;
        }
        if (segment.memory_size == 0) {
            continue;
        }
        for (const auto& previous : segments) {
            const bool starts_before_previous_end = segment.address < previous.address + previous.memory_size;
            const bool ends_after_previous_start = segment.address + segment.memory_size > previous.address;
            if (starts_before_previous_end && ends_after_previous_start) {
                throw std::runtime_error("ELF load segments overlap in memory");
            }
        }
        segments.push_back(segment);
    }
    if (segments.empty()) {
        throw std::runtime_error("ELF contains no load segments");
    }
    ElfImage image{std::move(bytes), std::move(segments), static_cast<std::uint32_t>(entry), 0, 0, tls};
    inspect_entry(image);
    if (tls && tls->file_size != 0) {
        const auto template_offset = file_offset_for(image, tls->address, static_cast<std::size_t>(tls->file_size));
        if (template_offset != tls->file_offset) {
            throw std::runtime_error("TLS template differs from the initialized load image");
        }
    }
    return image;
}

GameInputs inspect_game_inputs(const std::filesystem::path& game_directory,
                              const std::filesystem::path& elf_path) {
    if (!std::filesystem::is_directory(game_directory / "USRDIR")) {
        throw std::runtime_error("Game directory must contain USRDIR");
    }
    auto identity = inspect_metadata(read_file(game_directory / "PARAM.SFO"));
    auto executable = inspect_executable(read_file(elf_path));
    return {std::move(identity), std::move(executable)};
}

}  // namespace fnr4
