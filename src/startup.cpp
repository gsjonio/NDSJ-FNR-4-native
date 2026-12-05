#include "startup.hpp"
#include "startup_bridge.hpp"
#include "ppu_recomp.h"
#include "startup_identity.hpp"
#include "ps3emu/nid.h"
#include "ps3emu/error_codes.h"
#include "process_context.hpp"
#include "lightweight_mutex.hpp"
#include "user_memory.hpp"
#include "monotonic_time.hpp"
#include "offline_network.hpp"
#include "offline_network_control.hpp"
#include "ppu_memory.hpp"
#include "semaphore.hpp"
#include "startup_layout.hpp"
#include "system/cellSysmodule.h"

#include <windows.h>
#include <bcrypt.h>

#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>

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

constexpr auto startup_timeout = std::chrono::seconds(15);

[[noreturn]] void stop_startup(const char* reason) {
    std::fprintf(stderr, "[startup] stopped: %s\n", reason);
    std::exit(2);
}

fnr4::GuestMemory* active_memory = nullptr;
const fnr4::ElfImage* active_image = nullptr;
fnr4::LightweightMutexRegistry* active_mutexes = nullptr;
fnr4::UserMemory* active_user_memory = nullptr;
fnr4::PpuMemory* active_ppu_memory = nullptr;
fnr4::OfflineNetworkControl* active_network_control = nullptr;
fnr4::OfflineNetwork* active_network = nullptr;
fnr4::SemaphoreRegistry* active_semaphores = nullptr;

class ActiveGuest {
public:
    ActiveGuest(fnr4::GuestMemory& memory, const fnr4::ElfImage& image,
                fnr4::LightweightMutexRegistry& mutexes, fnr4::UserMemory& user_memory)
        : ppu_memory_(memory), network_control_(ppu_memory_), network_(memory, network_control_),
          semaphores_(memory) {
        active_memory = &memory;
        active_image = &image;
        active_mutexes = &mutexes;
        active_user_memory = &user_memory;
        active_ppu_memory = &ppu_memory_;
        active_network_control = &network_control_;
        active_network = &network_;
        active_semaphores = &semaphores_;
        vm_base = memory.base();
    }
    ~ActiveGuest() {
        active_memory = nullptr;
        active_image = nullptr;
        active_mutexes = nullptr;
        active_user_memory = nullptr;
        active_ppu_memory = nullptr;
        active_network_control = nullptr;
        active_network = nullptr;
        active_semaphores = nullptr;
        vm_base = nullptr;
    }
    ActiveGuest(const ActiveGuest&) = delete;
    ActiveGuest& operator=(const ActiveGuest&) = delete;
private:
    fnr4::PpuMemory ppu_memory_;
    fnr4::OfflineNetworkControl network_control_;
    fnr4::OfflineNetwork network_;
    fnr4::SemaphoreRegistry semaphores_;
};

fnr4::PpuMemory& ppu_memory() {
    if (!active_ppu_memory) {
        stop_startup("guest memory is not initialized");
    }
    return *active_ppu_memory;
}

[[noreturn]] void report_memory_failure(std::uint64_t address, std::size_t size, const std::exception& error) {
    std::fprintf(stderr, "[startup] memory address=0x%llX size=%zu: %s\n", address, size, error.what());
    stop_startup("unmapped guest memory");
}

template <typename Integer>
Integer load_integer(std::uint64_t address) {
    try {
        return static_cast<Integer>(ppu_memory().read(address, sizeof(Integer)));
    } catch (const std::exception& error) {
        report_memory_failure(address, sizeof(Integer), error);
    }
}

template <typename Integer>
void store_integer(std::uint64_t address, Integer value) {
    try {
        ppu_memory().write(address, sizeof(Integer), value);
    } catch (const std::exception& error) {
        report_memory_failure(address, sizeof(Integer), error);
    }
}

void show_context(const ppu_context& context) {
    std::fprintf(stderr, "[startup] pc=0x%llX lr=0x%llX sp=0x%llX toc=0x%llX\n",
                 context.cia, context.lr, context.gpr[1], context.gpr[2]);
    for (unsigned index = 3; index <= 10; ++index) {
        std::fprintf(stderr, "[startup] r%u=0x%llX\n", index, context.gpr[index]);
    }
}

void set_status_return(ppu_context& context, std::uint32_t result) {
    const auto signed_result = static_cast<std::int32_t>(result);
    context.gpr[3] = static_cast<std::uint64_t>(static_cast<std::int64_t>(signed_result));
}

void complete_status_import(ppu_context& context, const char* name, std::uint32_t result) {
    std::fprintf(stderr, "[startup] %s result=0x%08X\n", name, result);
    set_status_return(context, result);
}

void complete_mutex_operation(ppu_context& context, const char* name, std::uint32_t result) {
    if (result == CELL_ENOSYS) {
        std::fprintf(stderr, "[startup] %s result=0x%08X\n", name, result);
        show_context(context);
        stop_startup("unsupported mutex scheduling");
    }
    complete_status_import(context, name, result);
}

void handle_module_import(ppu_context& context, bool load) {
    const auto module_id = static_cast<std::uint16_t>(context.gpr[3]);
    if (module_id == CELL_SYSMODULE_NETCTL) {
        if (load) {
            complete_status_import(context, "cellSysmoduleLoadModule NETCTL", active_network_control->load());
        } else {
            complete_status_import(context, "cellSysmoduleUnloadModule NETCTL", active_network_control->unload());
        }
        return;
    }
    if (module_id == CELL_SYSMODULE_NET) {
        if (load) {
            complete_status_import(context, "cellSysmoduleLoadModule NET", active_network->load());
        } else {
            complete_status_import(context, "cellSysmoduleUnloadModule NET", active_network->unload());
        }
        return;
    }
    std::fprintf(stderr, "[startup] unsupported module 0x%04X\n",
                 static_cast<unsigned int>(module_id));
    show_context(context);
    stop_startup("unsupported firmware module");
}

bool dispatch_network_import(unsigned int nid, ppu_context& context) {
    if (!active_network || !active_network_control) {
        return false;
    }
    static const auto load_module_nid = ps3_compute_nid("cellSysmoduleLoadModule");
    static const auto unload_module_nid = ps3_compute_nid("cellSysmoduleUnloadModule");
    static const auto initialize_network_nid = ps3_compute_nid("sys_net_initialize_network_ex");
    static const auto finalize_network_nid = ps3_compute_nid("sys_net_finalize_network");
    static const auto initialize_nid = ps3_compute_nid("cellNetCtlInit");
    static const auto terminate_nid = ps3_compute_nid("cellNetCtlTerm");
    static const auto get_state_nid = ps3_compute_nid("cellNetCtlGetState");

    if (nid == load_module_nid || nid == unload_module_nid) {
        handle_module_import(context, nid == load_module_nid);
        return true;
    }
    if (nid == initialize_network_nid) {
        active_network->initialize(context.gpr[3]);
        complete_status_import(context, "sys_net_initialize_network_ex", CELL_OK);
        return true;
    }
    if (nid == finalize_network_nid) {
        active_network->finalize();
        complete_status_import(context, "sys_net_finalize_network", CELL_OK);
        return true;
    }
    auto& control = *active_network_control;
    if (nid == initialize_nid) {
        complete_status_import(context, "cellNetCtlInit", control.initialize());
        return true;
    }
    if (nid == terminate_nid) {
        control.terminate();
        std::fprintf(stderr, "[startup] cellNetCtlTerm completed\n");
        return true;
    }
    if (nid == get_state_nid) {
        complete_status_import(context, "cellNetCtlGetState", control.get_state(context.gpr[3]));
        return true;
    }
    return false;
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
std::uint64_t ppu_timebase_now() {
    try {
        static std::once_flag first_read;
        std::call_once(first_read, [] {
            std::fprintf(stderr, "[startup] PPU timebase frequency=%llu Hz\n", fnr4::timebase_frequency_hz);
        });
        return fnr4::monotonic_timebase();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "[startup] timebase failed: %s\n", error.what());
        stop_startup("native clock failed");
    }
}

std::uint64_t fnr4_load_reserve(ppu_context* context, std::uint64_t address, std::uint32_t size) {
    try {
        return ppu_memory().load_reserve(context, address, size);
    } catch (const std::exception& error) {
        report_memory_failure(address, size, error);
    }
}

int fnr4_store_conditional(ppu_context* context, std::uint64_t address, std::uint32_t size, std::uint64_t value) {
    try {
        return ppu_memory().store_conditional(context, address, size, value) ? 1 : 0;
    } catch (const std::exception& error) {
        report_memory_failure(address, size, error);
    }
}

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
    static const auto initialize_tls_nid = ps3_compute_nid("sys_initialize_tls");
    static const auto create_mutex_nid = ps3_compute_nid("sys_lwmutex_create");
    static const auto lock_mutex_nid = ps3_compute_nid("sys_lwmutex_lock");
    static const auto try_mutex_nid = ps3_compute_nid("sys_lwmutex_trylock");
    static const auto unlock_mutex_nid = ps3_compute_nid("sys_lwmutex_unlock");
    static const auto destroy_mutex_nid = ps3_compute_nid("sys_lwmutex_destroy");
    static const auto system_time_nid = ps3_compute_nid("sys_time_get_system_time");
    static const auto thread_id_nid = ps3_compute_nid("sys_ppu_thread_get_id");
    const auto caller_toc = context->gpr[2];
    const auto caller_stack = context->gpr[1];
    if (active_ppu_memory) {
        active_ppu_memory->invalidate_reservations();
    }
    try {
        if (nid == initialize_tls_nid && active_memory && active_image) {
            fnr4::initialize_process_tls(*active_memory, *active_image, *context);
            std::fprintf(stderr, "[startup] sys_initialize_tls completed; template and zero-fill verified\n");
        } else if (nid == create_mutex_nid && active_mutexes) {
            const auto result = active_mutexes->create(context->gpr[3], context->gpr[4]);
            complete_mutex_operation(*context, "sys_lwmutex_create", result);
        } else if (nid == lock_mutex_nid && active_mutexes) {
            const auto result = active_mutexes->lock(context->gpr[3], context->thread_id, context->gpr[4]);
            complete_mutex_operation(*context, "sys_lwmutex_lock", result);
        } else if (nid == try_mutex_nid && active_mutexes) {
            const auto result = active_mutexes->try_lock(context->gpr[3], context->thread_id);
            complete_mutex_operation(*context, "sys_lwmutex_trylock", result);
        } else if (nid == unlock_mutex_nid && active_mutexes) {
            const auto result = active_mutexes->unlock(context->gpr[3], context->thread_id);
            complete_mutex_operation(*context, "sys_lwmutex_unlock", result);
        } else if (nid == destroy_mutex_nid && active_mutexes) {
            const auto result = active_mutexes->destroy(context->gpr[3]);
            complete_mutex_operation(*context, "sys_lwmutex_destroy", result);
        } else if (nid == system_time_nid) {
            context->gpr[3] = fnr4::monotonic_microseconds();
            std::fprintf(stderr, "[startup] sys_time_get_system_time completed\n");
        } else if (nid == thread_id_nid && active_memory) {
            const auto result = fnr4::query_thread_id(*active_memory, *context, context->gpr[3]);
            complete_status_import(*context, "sys_ppu_thread_get_id", result);
        } else if (!dispatch_network_import(nid, *context)) {
            std::fprintf(stderr, "[startup] unsupported import 0x%08X\n", nid);
            show_context(*context);
            stop_startup("unsupported firmware import");
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "[startup] import failed: %s\n", error.what());
        show_context(*context);
        stop_startup("firmware import implementation failed");
    }
    context->gpr[2] = caller_toc;
    vm_write64(caller_stack + fnr4::startup_layout::caller_toc_offset, caller_toc);
}

void ps3_indirect_call(ppu_context* context) { dispatch(context, static_cast<std::uint32_t>(context->ctr)); }
void ps3_indirect_call_to(ppu_context* context, std::uint32_t target) { dispatch(context, target); }
void lv2_syscall(ppu_context* context) {
    if (active_ppu_memory) {
        active_ppu_memory->invalidate_reservations();
    }
    const auto syscall = context->gpr[11];
    std::uint32_t result;
    try {
        if (syscall == fnr4::user_memory_layout::allocate_syscall && active_user_memory) {
            result = active_user_memory->allocate(context->gpr[3], context->gpr[4], context->gpr[5]);
        } else if (syscall == fnr4::user_memory_layout::free_syscall && active_user_memory) {
            result = active_user_memory->release(context->gpr[3]);
        } else if (syscall == fnr4::user_memory_layout::query_syscall && active_user_memory) {
            result = active_user_memory->query(context->gpr[3]);
        } else if (syscall == fnr4::semaphore_layout::create_syscall && active_semaphores) {
            const auto initial_count = static_cast<std::int32_t>(context->gpr[5]);
            const auto maximum_count = static_cast<std::int32_t>(context->gpr[6]);
            result = active_semaphores->create(context->gpr[3], context->gpr[4], initial_count, maximum_count);
            if (result == CELL_ENOSYS) {
                show_context(*context);
                stop_startup("unsupported semaphore sharing");
            }
        } else {
            std::fprintf(stderr, "[startup] unsupported syscall %llu\n", syscall);
            show_context(*context);
            stop_startup("unsupported syscall");
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "[startup] syscall failed: %s\n", error.what());
        show_context(*context);
        stop_startup("syscall implementation failed");
    }
    set_status_return(*context, result);
    std::fprintf(stderr, "[startup] syscall %llu result=0x%08X\n", syscall, result);
}
}

namespace fnr4 {

void trace_startup(const ElfImage& image) {
    if (hash_bytes(image.bytes) != startup_elf_sha256) {
        throw std::runtime_error("ELF differs from the image used for native code generation");
    }
    GuestMemory memory(image);
    LightweightMutexRegistry mutexes(memory);
    UserMemory user_memory(memory);
    ActiveGuest binding(memory, image, mutexes, user_memory);
    auto context = prepare_process_context(memory, image);
    std::fprintf(stderr, "[startup] image bytes/BSS and process arguments initialized\n");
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
