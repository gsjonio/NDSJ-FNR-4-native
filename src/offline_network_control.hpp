#pragma once

#include <cstdint>
#include <mutex>

namespace fnr4 {

class PpuMemory;
class OfflineNetwork;

class OfflineNetworkControl {
public:
    explicit OfflineNetworkControl(PpuMemory& memory);
    std::uint32_t load();
    std::uint32_t unload();
    std::uint32_t initialize();
    void terminate();
    std::uint32_t get_state(std::uint64_t output_address);

private:
    friend class OfflineNetwork;
    void set_network_dependency(bool required);
    bool is_loaded() const;
    void reset_if_unloaded();

    PpuMemory& memory_;
    std::mutex mutex_;
    std::uint32_t load_count_ = 0;
    bool network_dependency_ = false;
    bool initialized_ = false;
};

}  // namespace fnr4
