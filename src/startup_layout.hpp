#pragma once

#include <cstdint>

namespace fnr4::startup_layout {
inline constexpr std::uint64_t address_space_size = std::uint64_t{1} << 32;
inline constexpr std::uint32_t stack_top = 0x0ff00000;
inline constexpr std::uint32_t stack_size = 0x00100000;
inline constexpr std::uint32_t process_page_size = 0x00100000;
inline constexpr std::uint32_t tls_image_base = 0x10f00000;
inline constexpr std::uint32_t tls_image_size = 0x00100000;
inline constexpr std::uint32_t tls_thread_pointer_offset = 0x7000;
inline constexpr std::uint32_t entry_frame_size = 0x80;
inline constexpr std::uint32_t caller_toc_offset = 0x28;
inline constexpr std::uint32_t stack_alignment = 32;
inline constexpr std::uint32_t argument_pointer_size = sizeof(std::uint64_t);
inline constexpr std::uint32_t argument_pointer_count = 3;
inline constexpr char boot_path[] = "/dev_bdvd/PS3_GAME/USRDIR/EBOOT.BIN";
}
