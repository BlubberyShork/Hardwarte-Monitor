#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2ipdef.h>
#include <iphlpapi.h>
#include <netioapi.h>

#include "NetworkPipelineWorker.h"

#include "../../../OPC_UA/ClientQueue.h"

#include <iostream>

NetworkPipelineWorker::NetworkPipelineWorker(ClientQueue& queue)
    : IHardwarePipelineWorker(queue) {}

void NetworkPipelineWorker::initialize() {
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR || !table) {
        std::cerr << "[NetworkPipelineWorker] GetIfTable2 failed\n";
        return;
    }

    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const MIB_IF_ROW2& row = table->Table[i];

        if (row.Type == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        if (row.OperStatus != IfOperStatusUp) continue;

        std::wstring walias(row.Alias);
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, walias.c_str(),
            static_cast<int>(walias.size()), nullptr, 0, nullptr, nullptr);
        
        std::string alias(size_needed, '\0');
        WideCharToMultiByte(CP_UTF8, 0, walias.c_str(),
            static_cast<int>(walias.size()), alias.data(), size_needed, nullptr, nullptr);

        if (alias.empty()) {
            alias = "Interface " + std::to_string(row.InterfaceIndex);
        }

        std::cout << "[NetworkPipelineWorker] Found active interface: " << alias << "\n";
        devices_.push_back(std::make_unique<NetworkLiveMetrics>(
            row.InterfaceLuid.Value, std::move(alias)));
    }

    FreeMibTable(table);

    for (auto& device : devices_) {
        device->fetchMetrics();
    }
}

void NetworkPipelineWorker::execute() {
    for (auto& device : devices_) {
        device->fetchMetrics();
        queue_.push(device->snapshot());
    }
}
