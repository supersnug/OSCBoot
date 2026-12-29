#pragma once
#include "openosc/storage/block_device.hpp"
#include "openosc/storage/directories.hpp"

namespace openosc {
class Filesystem {
public:
    explicit Filesystem(BlockDevice& disk) : disk_(disk) {}
    bool mount(bool count = true);
    bool unmount();
    bool prepareDirectories(storage::DirectorySet directories = storage::DirectorySet::Complete);
    // `mounted` runs after f_mount for boot timing, even when the mount fails.
    bool mountPrepared(storage::DirectorySet directories = storage::DirectorySet::Complete, void (*mounted)() = nullptr) {
        const bool ok = mount(false);
        if (mounted) mounted();
        return ok && (disk_.readOnly() || prepareDirectories(directories));
    }
    bool mounted() const { return mounted_; }
    uint32_t freeBytes() const { return freeBytes_; }
    FRESULT result() const { return result_; }
    bool refreshFree();
private:
    BlockDevice& disk_;
    FATFS fs_{};
    uint32_t freeBytes_ = 0;
    FRESULT result_ = FR_NOT_READY;
    bool mounted_ = false;
};
}

