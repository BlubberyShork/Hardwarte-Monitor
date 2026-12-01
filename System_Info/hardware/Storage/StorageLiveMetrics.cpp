#include "StorageLiveMetrics.h"

#include <winioctl.h>
#include <ntddstor.h>
#include <iostream>
#include <string>

StorageLiveMetrics::StorageLiveMetrics(DWORD drive_number)
    : A_HardwareDevice(Vendor::GENERIC, HardwareType::STORAGE, "")
    , drive_number_(drive_number)
{
    std::wstring path = L"\\\\.\\PhysicalDrive" + std::to_wstring(drive_number);
    handle_ = CreateFileW(
        path.c_str(),
        0,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr
    );

    if (handle_ == INVALID_HANDLE_VALUE) {
        std::cerr << "[StorageLiveMetrics] Failed to open PhysicalDrive"
                  << drive_number << " (error " << GetLastError() << ")\n";
        return;
    }

    auto identity = queryDriveIdentity(handle_, drive_number);
    name = std::move(identity.model);
    vendor_override = std::move(identity.vendor);
}

StorageLiveMetrics::~StorageLiveMetrics() {
    if (handle_ != INVALID_HANDLE_VALUE) {
        CloseHandle(handle_);
    }
}

void StorageLiveMetrics::fetchMetrics() {
    if (handle_ == INVALID_HANDLE_VALUE) return;

    DISK_PERFORMANCE perf{};
    DWORD bytes_returned = 0;

    BOOL ok = DeviceIoControl(
        handle_,
        IOCTL_DISK_PERFORMANCE,
        nullptr, 0,
        &perf, sizeof(perf),
        &bytes_returned,
        nullptr
    );

    if (!ok) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();

    if (valid_) {
        const double elapsed_s = std::chrono::duration<double>(now - prev_time_).count();
        if (elapsed_s > 0.0) {
            const double read_bytes = static_cast<double>(
                perf.BytesRead.QuadPart - prev_bytes_read_.QuadPart);
            const double write_bytes = static_cast<double>(
                perf.BytesWritten.QuadPart - prev_bytes_written_.QuadPart);

            const auto read_mbs = static_cast<float>(read_bytes / (1024.0 * 1024.0 * elapsed_s));
            const auto write_mbs = static_cast<float>(write_bytes / (1024.0 * 1024.0 * elapsed_s));

            addSensor<Sensors::SensorType::DATA_RATE>("Read Rate", read_mbs);
            addSensor<Sensors::SensorType::DATA_RATE>("Write Rate", write_mbs);
        }
    }

    prev_bytes_read_ = perf.BytesRead;
    prev_bytes_written_ = perf.BytesWritten;
    prev_time_ = now;
    valid_ = true;
}

static std::string trimDescriptorField(const BYTE* buffer, DWORD offset, DWORD buffer_size) {
    if (offset == 0 || offset >= buffer_size) return {};
    std::string s(reinterpret_cast<const char*>(buffer + offset));
    while (!s.empty() && (s.back() == ' ' || s.back() == '\0')) {
        s.pop_back();
    }
    return s;
}

StorageLiveMetrics::DriveIdentity StorageLiveMetrics::queryDriveIdentity(HANDLE handle, DWORD drive_number) {
    DriveIdentity id;
    id.model = "Physical Drive " + std::to_string(drive_number);

    STORAGE_PROPERTY_QUERY query{};
    query.PropertyId = StorageDeviceProperty;
    query.QueryType = PropertyStandardQuery;

    BYTE buffer[1024]{};
    DWORD bytes_returned = 0;

    BOOL ok = DeviceIoControl(
        handle,
        IOCTL_STORAGE_QUERY_PROPERTY,
        &query, sizeof(query),
        buffer, sizeof(buffer),
        &bytes_returned,
        nullptr
    );

    if (!ok || bytes_returned < sizeof(STORAGE_DEVICE_DESCRIPTOR)) {
        return id;
    }

    const auto* desc = reinterpret_cast<const STORAGE_DEVICE_DESCRIPTOR*>(buffer);

    std::string vendor_raw = trimDescriptorField(buffer, desc->VendorIdOffset, bytes_returned);
    std::string product_raw = trimDescriptorField(buffer, desc->ProductIdOffset, bytes_returned);

    // NVMe drives often leave VendorId blank and embed the vendor in ProductId.
    // Fall back to the first token of ProductId when VendorId is empty or generic.
    if (vendor_raw.empty() || vendor_raw == "NVMe" || vendor_raw == "ATA") {
        auto space = product_raw.find(' ');
        if (space != std::string::npos) {
            id.vendor = product_raw.substr(0, space);
        }
    } else {
        id.vendor = std::move(vendor_raw);
    }

    if (!product_raw.empty()) {
        id.model = std::move(product_raw);
    }

    return id;
}
