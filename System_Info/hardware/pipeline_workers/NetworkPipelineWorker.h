#pragma once

#include "IHardwarePipelineWorker.h"
#include "../Network/NetworkLiveMetrics.h"

#include <memory>
#include <vector>

class NetworkPipelineWorker final : public IHardwarePipelineWorker {
public:
    explicit NetworkPipelineWorker(ClientQueue& queue);
    void initialize() override;
    void execute() override;
    std::string_view worker_name() const override { return "network_loop"; }

private:
    std::vector<std::unique_ptr<NetworkLiveMetrics>> devices_;
};
