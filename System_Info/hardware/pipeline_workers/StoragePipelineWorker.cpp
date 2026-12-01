#include "StoragePipelineWorker.h"

#include "../../../OPC_UA/ClientQueue.h"

#include <iostream>

static constexpr DWORD kMaxDrivesToProbe = 16;

StoragePipelineWorker::StoragePipelineWorker(ClientQueue& queue)
    : IHardwarePipelineWorker(queue) {}

void StoragePipelineWorker::initialize() {
    for (DWORD i = 0; i < kMaxDrivesToProbe; ++i) {
        auto device = std::make_unique<StorageLiveMetrics>(i);
        if (!device->isValid()) continue;

        std::cout << "[StoragePipelineWorker] Found drive: " << device->getName() << "\n";

        // Prime the first reading so the first execute() can compute a delta
        device->fetchMetrics();
        devices_.push_back(std::move(device));
    }
}

void StoragePipelineWorker::execute() {
    for (auto& device : devices_) {
        device->fetchMetrics();
        queue_.push(device->snapshot());
    }
}
