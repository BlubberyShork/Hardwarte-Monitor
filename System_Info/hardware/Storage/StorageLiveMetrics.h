#pragma once

#include "../HardwareDevice.h"

#include <windows.h>
#include <chrono>
#include <string>

class StorageLiveMetrics : public A_HardwareDevice {
public:
    explicit StorageLiveMetrics(DWORD drive_number);
    ~StorageLiveMetrics() override;

    StorageLiveMetrics(const StorageLiveMetrics&) = delete;
    StorageLiveMetrics& operator=(const StorageLiveMetrics&) = delete;

    void fetchMetrics() override;
    bool isValid() const { return handle_ != INVALID_HANDLE_VALUE; }

private:
    struct DriveIdentity {
        std::string vendor;
        std::string model;
    };
    static DriveIdentity queryDriveIdentity(HANDLE handle, DWORD drive_number);

    HANDLE handle_ = INVALID_HANDLE_VALUE;
    DWORD drive_number_;

    bool valid_ = false;
    LARGE_INTEGER prev_bytes_read_{};
    LARGE_INTEGER prev_bytes_written_{};
    std::chrono::steady_clock::time_point prev_time_;
};
