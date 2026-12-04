#include "startup.hpp"
#include "startup_bridge.hpp"
#include "ppu_recomp.h"
#include "startup_identity.hpp"
#include "ps3emu/endian.h"

#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

extern "C" {
std::uint8_t* vm_base = nullptr;
int vm_inline_ok = 0;
int vm_inline_st_ok = 0;
std::uint32_t ppu_vm_size = 0;
std::uint32_t ppu_hle_inject_base = 0;
std::uint32_t g_barrier_sync_watch = 0;
std::uint32_t g_null_sweep_hi = 0;
const unsigned char* g_spu_coh_bits = nullptr;
PPU_THREAD_LOCAL void (*g_trampoline_fn)(void*) = nullptr;
}

namespace {

constexpr std::uint64_t address_space_size = std::uint64_t{1} << 32;
constexpr std::uint32_t stack_top = 0x0ff00000;
constexpr std::uint32_t stack_size = 0x00100000;
constexpr std::uint32_t process_page_size = 0x00100000;
constexpr std::uint32_t tls_image_base = 0x10f00000;
constexpr std::uint32_t tls_image_size = 0x00100000;
constexpr std::uint32_t tls_thread_pointer_offset = 0x7000;
constexpr auto startup_timeout = std::chrono::seconds(15);

[[noreturn]] void stop_startup(const char* reason) {
    std::fprintf(stderr, "[startup] stopped: %s\n", reason);
    std::exit(2);
}

void release_arena(std::uint8_t* pointer) {
    if (pointer) {
        VirtualFree(pointer, 0, MEM_RELEASE);
    }
}

class GuestMemory;
GuestMemory* active_memory = nullptr;

class GuestMemory {
public:
    explicit GuestMemory(const fnr4::ElfImage& image)
        : arena_(static_cast<std::uint8_t*>(VirtualAlloc(
              nullptr, address_space_size, MEM_RESERVE, PAGE_NOACCESS)), release_arena) {
        if (!arena_) {
            throw std::runtime_error("Cannot reserve the guest address space");
        }
        for (const auto& segment : image.load_segments) {
            map(segment.address, segment.memory_size);
            std::memcpy(arena_.get() + segment.address, image.bytes.data() + segment.file_offset,
                        static_cast<std::size_t>(segment.file_size));
            const auto zero_size = segment.memory_size - segment.file_size;
            std::memset(arena_.get() + segment.address + segment.file_size, 0,
                        static_cast<std::size_t>(zero_size));
        }
        map(stack_top - stack_size, stack_size);
        if (image.tls && image.tls->memory_size != 0) {
            if (image.tls->memory_size > tls_image_size) {
                throw std::runtime_error("TLS template exceeds the diagnostic TLS region");
            }
            map(tls_image_base, tls_image_size);
            std::memcpy(arena_.get() + tls_image_base, image.bytes.data() + image.tls->file_offset,
                        static_cast<std::size_t>(image.tls->file_size));
        }
        vm_base = arena_.get();
        active_memory = this;
    }

    ~GuestMemory() {
        active_memory = nullptr;
        vm_base = nullptr;
    }

    GuestMemory(const GuestMemory&) = delete;
    GuestMemory& operator=(const GuestMemory&) = delete;

    std::uint8_t* checked_pointer(std::uint64_t address, std::size_t size) {
        for (const auto& range : ranges_) {
            if (address < range.address || address > range.end) {
                continue;
            }
            if (size <= range.end - address) {
                return arena_.get() + address;
            }
        }
        std::fprintf(stderr, "[startup] unmapped memory address=0x%llX size=%zu\n", address, size);
        stop_startup("unmapped guest memory");
    }

private:
    void map(std::uint64_t address, std::uint64_t size) {
        if (address > address_space_size || size > address_space_size - address) {
            throw std::runtime_error("Guest mapping exceeds the address space");
        }
        for (const auto& range : ranges_) {
            if (address < range.end && address + size > range.address) {
                throw std::runtime_error("Guest mapping overlaps an existing region");
            }
        }
        if (!VirtualAlloc(arena_.get() + address, static_cast<SIZE_T>(size), MEM_COMMIT, PAGE_READWRITE)) {
            throw std::runtime_error("Cannot commit guest memory");
        }
        ranges_.push_back({address, address + size});
    }

    struct Range { std::uint64_t address; std::uint64_t end; };
    std::unique_ptr<std::uint8_t, decltype(&release_arena)> arena_;
    std::vector<Range> ranges_;
};

std::uint8_t* checked_memory(std::uint64_t address, std::size_t size) {
    if (!active_memory) {
        stop_startup("guest memory is not initialized");
    }
    return active_memory->checked_pointer(address, size);
}

template <typename Integer>
Integer load_integer(std::uint64_t address) {
    Integer value;
    std::memcpy(&value, checked_memory(address, sizeof(Integer)), sizeof(Integer));
    if constexpr (sizeof(Integer) == 1) {
        return value;
    } else {
        return ps3::endian::byte_swap<Integer>(value);
    }
}

template <typename Integer>
void store_integer(std::uint64_t address, Integer value) {
    if constexpr (sizeof(Integer) != 1) {
        value = ps3::endian::byte_swap<Integer>(value);
    }
    std::memcpy(checked_memory(address, sizeof(Integer)), &value, sizeof(Integer));
}

void show_context(const ppu_context& context) {
    std::fprintf(stderr, "[startup] pc=0x%llX lr=0x%llX sp=0x%llX toc=0x%llX\n",
                 context.cia, context.lr, context.gpr[1], context.gpr[2]);
    for (unsigned index = 3; index <= 10; ++index) {
        std::fprintf(stderr, "[startup] r%u=0x%llX\n", index, context.gpr[index]);
    }
}

std::string hash_bytes(const fnr4::FileBytes& bytes) {
    if (bytes.size() > std::numeric_limits<ULONG>::max()) {
        throw std::runtime_error("ELF is too large for the integrity check");
    }
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) {
        throw std::runtime_error("Cannot initialize the ELF integrity check");
    }
    std::array<std::uint8_t, 32> digest{};
    const auto status = BCryptHash(algorithm, nullptr, 0, const_cast<PUCHAR>(bytes.data()),
                                  static_cast<ULONG>(bytes.size()), digest.data(),
                                  static_cast<ULONG>(digest.size()));
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (status < 0) {
        throw std::runtime_error("Cannot hash the ELF image");
    }
    constexpr char hexadecimal_digits[] = "0123456789abcdef";
    std::string result;
    for (const auto byte : digest) {
        result.push_back(hexadecimal_digits[byte >> 4]);
        result.push_back(hexadecimal_digits[byte & 0x0f]);
    }
    return result;
}

void dispatch(ppu_context* context, std::uint32_t address) {
    for (std::uint64_t index = 0; index < function_table_count; ++index) {
        if (function_table[index].addr == address) {
            function_table[index].func(context);
            while (g_trampoline_fn) {
                const auto continuation = g_trampoline_fn;
                g_trampoline_fn = nullptr;
                continuation(context);
            }
            return;
        }
    }
    fnr4_missing_target(context, address);
}

}  // namespace

extern "C" {
std::uint8_t vm_read8(std::uint64_t address) { return load_integer<std::uint8_t>(address); }
std::uint16_t vm_read16(std::uint64_t address) { return load_integer<std::uint16_t>(address); }
std::uint32_t vm_read32(std::uint64_t address) { return load_integer<std::uint32_t>(address); }
std::uint64_t vm_read64(std::uint64_t address) { return load_integer<std::uint64_t>(address); }
void vm_write8(std::uint64_t address, std::uint8_t value) { store_integer(address, value); }
void vm_write16(std::uint64_t address, std::uint16_t value) { store_integer(address, value); }
void vm_write32(std::uint64_t address, std::uint32_t value) { store_integer(address, value); }
void vm_write64(std::uint64_t address, std::uint64_t value) { store_integer(address, value); }

void fnr4_trace_function(ppu_context* context) {
    std::fprintf(stderr, "[startup] native function 0x%llX\n", context->cia);
}

[[noreturn]] void fnr4_missing_instruction(ppu_context* context, std::uint32_t address) {
    context->cia = address;
    show_context(*context);
    stop_startup("unsupported instruction");
}

[[noreturn]] void fnr4_missing_target(ppu_context* context, std::uint32_t address) {
    std::fprintf(stderr, "[startup] uncompiled target 0x%X\n", address);
    show_context(*context);
    stop_startup("uncompiled target");
}

void ps3_hle_call(unsigned int nid, ppu_context* context) {
    std::fprintf(stderr, "[startup] unsupported import 0x%08X\n", nid);
    show_context(*context);
    stop_startup("unsupported firmware import");
}

void ps3_indirect_call(ppu_context* context) { dispatch(context, static_cast<std::uint32_t>(context->ctr)); }
void ps3_indirect_call_to(ppu_context* context, std::uint32_t target) { dispatch(context, target); }
void lv2_syscall(ppu_context* context) {
    std::fprintf(stderr, "[startup] unsupported syscall %llu\n", context->gpr[11]);
    show_context(*context);
    stop_startup("unsupported syscall");
}
}

namespace fnr4 {

void trace_startup(const ElfImage& image) {
    if (hash_bytes(image.bytes) != startup_elf_sha256) {
        throw std::runtime_error("ELF differs from the image used for native code generation");
    }
    GuestMemory memory(image);
    ppu_context context{};
    context.gpr[1] = stack_top;
    context.gpr[2] = image.entry_toc;
    context.gpr[7] = 1;
    if (image.tls) {
        context.gpr[8] = image.tls->address;
        context.gpr[9] = image.tls->file_size;
        context.gpr[10] = image.tls->memory_size;
        context.gpr[13] = tls_image_base + tls_thread_pointer_offset;
    }
    context.gpr[12] = process_page_size;
    context.thread_id = 1;
    std::jthread watchdog([](std::stop_token stop_token) {
        std::mutex mutex;
        std::condition_variable_any condition;
        std::unique_lock lock(mutex);
        condition.wait_for(lock, stop_token, startup_timeout, [] { return false; });
        if (!stop_token.stop_requested()) {
            std::fprintf(stderr, "[startup] diagnostic timeout\n");
            std::_Exit(124);
        }
    });
    std::fprintf(stderr, "[startup] bounded native execution; no guest CPU interpreter linked\n");
    dispatch(&context, image.entry_code);
    throw std::runtime_error("Bounded startup returned before reaching its required boundary");
}

}  // namespace fnr4
