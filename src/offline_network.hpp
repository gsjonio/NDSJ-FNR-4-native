#pragma once

#include <cstdint>
#include <mutex>
#include <optional>

namespace fnr4 {

class GuestMemory;
class OfflineNetworkControl;

struct NetworkPool {
    std::uint32_t address;
    std::uint32_t size;
};

class OfflineNetwork {
public:
    OfflineNetwork(GuestMemory& memory, OfflineNetworkControl& control);
    ~OfflineNetwork();

    std::uint32_t load();
    std::uint32_t unload();
    void initialize(std::uint64_t parameters_address);
    void finalize();
    std::optional<NetworkPool> pool() const;

private:
    void release_winsock();

    GuestMemory& memory_;
    OfflineNetworkControl& control_;
    mutable std::mutex mutex_;
    std::uint32_t load_count_ = 0;
    std::optional<NetworkPool> pool_;
};

}  // namespace fnr4
