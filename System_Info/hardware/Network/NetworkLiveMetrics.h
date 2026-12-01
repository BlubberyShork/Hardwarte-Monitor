#pragma once

#include "../HardwareDevice.h"

#include <chrono>
#include <cstdint>

class NetworkLiveMetrics : public A_HardwareDevice {
public:
    NetworkLiveMetrics(uint64_t luid_value, std::string interface_name);
    void fetchMetrics() override;

private:
    uint64_t luid_value_;

    bool valid_ = false;
    uint64_t prev_in_octets_ = 0;
    uint64_t prev_out_octets_ = 0;
    std::chrono::steady_clock::time_point prev_time_;
};
