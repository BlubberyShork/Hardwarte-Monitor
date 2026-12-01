#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <netioapi.h>

#include "NetworkLiveMetrics.h"

#include <iostream>

NetworkLiveMetrics::NetworkLiveMetrics(uint64_t luid_value, std::string interface_name)
    : A_HardwareDevice(Vendor::GENERIC, HardwareType::NETWORK, std::move(interface_name))
    , luid_value_(luid_value)
{
}

void NetworkLiveMetrics::fetchMetrics() {
    MIB_IF_ROW2 row{};
    row.InterfaceLuid.Value = luid_value_;

    if (GetIfEntry2(&row) != NO_ERROR) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();

    if (valid_) {
        const double elapsed_s = std::chrono::duration<double>(now - prev_time_).count();
        if (elapsed_s > 0.0) {
            const double recv_bytes = static_cast<double>(row.InOctets - prev_in_octets_);
            const double send_bytes = static_cast<double>(row.OutOctets - prev_out_octets_);

            const auto recv_mbs = static_cast<float>(recv_bytes / (1024.0 * 1024.0 * elapsed_s));
            const auto send_mbs = static_cast<float>(send_bytes / (1024.0 * 1024.0 * elapsed_s));

            addSensor<Sensors::SensorType::DATA_RATE>("Receive Rate", recv_mbs);
            addSensor<Sensors::SensorType::DATA_RATE>("Send Rate", send_mbs);
        }
    }

    prev_in_octets_ = row.InOctets;
    prev_out_octets_ = row.OutOctets;
    prev_time_ = now;
    valid_ = true;
}
