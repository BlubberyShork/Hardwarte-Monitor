#pragma once

#include "IHardwarePipelineWorker.h"
#include "../Storage/StorageLiveMetrics.h"

#include <memory>
#include <vector>

class StoragePipelineWorker final : public IHardwarePipelineWorker {
public:
    explicit StoragePipelineWorker(ClientQueue& queue);
    void initialize() override;
    void execute() override;
    std::string_view worker_name() const override { return "storage_loop"; }

private:
    std::vector<std::unique_ptr<StorageLiveMetrics>> devices_;
};
