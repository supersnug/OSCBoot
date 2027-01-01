// Linux host test: run the actual loader reader and installer against a file
// in memory and simulated erased/programmed sectors. No device is accessed.
#include "openosc/update/loader_update.hpp"
#include "openosc/update/internal_flash.hpp"
#include "openosc/update/crc32.hpp"
#include "ff.h"
#include <sys/mman.h>
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

using namespace openosc;
namespace {
std::vector<uint8_t> file;
size_t cursor, operations, failAt;
uint32_t corruptWrite = 0;
bool incompleteErase = false;
const char* lastStage = "";
uint32_t lastDone, lastTotal;
bool sawChecking, sawWriting, sawVerifying;
constexpr uint32_t ChipBytes = 0x3c0000;
auto* const chip = reinterpret_cast<uint8_t*>(loader::ResetBase);
bool injectedFailure() { return ++operations == failAt; }
}
extern "C" FRESULT f_open(FIL* f, const char*, BYTE) {
    cursor = 0;
    f->obj.objsize = file.size();
    return FR_OK;
}
extern "C" FRESULT f_read(FIL*, void* dst, UINT size, UINT* count) {
    *count = std::min<size_t>(size, file.size() - cursor);
    std::memcpy(dst, file.data() + cursor, *count);
    cursor += *count;
    return FR_OK;
}
extern "C" FRESULT f_close(FIL*) { return FR_OK; }
void Display::progress(const char* stage, uint32_t done, uint32_t total) {
    assert(total && done <= total);
    if (!std::strcmp(stage, "CHECKING FILE") && !done) lastStage = "";
    if (!std::strcmp(stage, lastStage)) assert(done >= lastDone && total == lastTotal);
    if (!std::strcmp(stage, "CHECKING FILE")) sawChecking |= done > 0 && done < total;
    if (!std::strcmp(stage, "WRITING BOOTLOADER")) sawWriting |= done > 0 && done < total;
    if (!std::strcmp(stage, "VERIFYING FLASH")) sawVerifying |= done > total / 2 && done < total;
    lastStage = stage;
    lastDone = done;
    lastTotal = total;
}
void InternalFlash::lock() {}
bool InternalFlash::eraseSector(uint32_t address) {
    assert(region_ == Region::Loader && loader::writable(address, layout::SectorBytes));
    assert(address % layout::SectorBytes == 0);
    if (injectedFailure()) { error_ = "erase"; return false; }
    std::memset(chip + (address - loader::ResetBase), 0xff, layout::SectorBytes);
    if (incompleteErase && address == loader::ResetBase) chip[4] = 0x55;
    return true;
}
bool InternalFlash::program(uint32_t address, const void* src, size_t size) {
    assert(region_ == Region::Loader && loader::writable(address, size));
    assert(!(address % 16) && !(size % 16));
    if (injectedFailure()) { error_ = "program"; return false; }
    uint8_t* dst = chip + (address - loader::ResetBase);
    assert(std::all_of(dst, dst + size, [](uint8_t b) { return b == 0xff; }));
    std::memcpy(dst, src, size);
    if (address == corruptWrite) dst[0] ^= 1; // Programming reported success.
    return true;
}
int main(int argc, char** argv) {
    assert(argc >= 2);
    Display screen;
    std::ifstream input(argv[1], std::ios::binary);
    const std::vector<uint8_t> original{std::istreambuf_iterator<char>(input), {}};
    assert(original.size() > sizeof(loader::Header));
    assert(mmap(chip, ChipBytes, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == chip);
    // Optional remaining arguments are genuine packages for other models / MCUs.
    for (int i = 2; i < argc; ++i) {
        std::ifstream other(argv[i], std::ios::binary);
        file.assign(std::istreambuf_iterator<char>(other), {});
        const char* error = loader::stage("file", screen);
        assert(error && !std::strcmp(error, "WRONG BOOTLOADER BOARD"));
        assert(loader::install(screen) && !operations);
    }
    for (size_t pos : {size_t(0), size_t(8), size_t(31), original.size() - 1}) {
        file = original;
        file[pos] ^= 1;
        if (pos == 8) { // A well-formed header with the wrong board.
            const uint32_t crc = Crc32::compute(file.data(), 28);
            std::memcpy(file.data() + 28, &crc, sizeof crc);
        }
        assert(loader::stage("file", screen) && loader::install(screen) && !operations);
    }
    file = original;
    file.pop_back();
    assert(loader::stage("file", screen) && loader::install(screen) && !operations);
    file = original;
    loader::Header h;
    std::memcpy(&h, file.data(), sizeof h);
    const auto bootOffset = sizeof h + (layout::LoaderBase == loader::ResetBase ? 0 : h.resetBytes);
    const auto recordOffset = bootOffset + 171 * sizeof(uint32_t) + sizeof h;
    const auto bootBytes = layout::LoaderBase == loader::ResetBase ? h.resetBytes : h.bodyBytes;
    const bool fitsVersion = recordOffset + sizeof(loader::VersionRecord) <= bootOffset + bootBytes;
    // The selected package supplies the version, independently of the running installer.
    if (fitsVersion) {
        for (const char* expected : {"5.4.3", "UNKNOWN"}) {
            loader::VersionRecord record{"OSCVER1", "5.4.3"};
            if (!std::strcmp(expected, "UNKNOWN")) std::memset(record.version, '9', sizeof record.version);
            std::memcpy(file.data() + recordOffset, &record, sizeof record);
            loader::Header modified = h;
            modified.resetCrc = Crc32::compute(file.data() + sizeof h, h.resetBytes);
            modified.bodyCrc = Crc32::compute(file.data() + sizeof h + h.resetBytes, h.bodyBytes);
            modified.headerCrc = Crc32::compute(&modified, offsetof(loader::Header, headerCrc));
            std::memcpy(file.data(), &modified, sizeof modified);
            assert(!loader::stage("renamed.obl", screen));
            assert(!std::strcmp(loader::stagedInfo().version, expected));
        }
        file = original;
    }
    std::memset(chip, 0x55, ChipBytes);
    assert(!loader::stage("file", screen));
    const auto& info = loader::stagedInfo();
    assert(info.bytes == original.size() - sizeof h);
    assert(info.crc == Crc32::compute(original.data() + sizeof h, info.bytes));
    if (!fitsVersion || std::memcmp(original.data() + recordOffset, "OSCVER1", 8))
        assert(!std::strcmp(info.version, "UNKNOWN"));
    assert(!loader::install(screen));
    assert(sawChecking && sawWriting && sawVerifying);
    assert(!std::strcmp(lastStage, "UPDATE VERIFIED") && lastDone == lastTotal);
    assert(!std::memcmp(chip, original.data() + sizeof h, h.resetBytes));
    assert(!std::memcmp(chip + (loader::BodyBase - loader::ResetBase),
                        original.data() + sizeof h + h.resetBytes, h.bodyBytes));
    const size_t steps = operations;
    // Older .obl files remain installable. New builds carry a boot-time record after the vectors.
    const uint32_t stampOffset = layout::LoaderBase - loader::ResetBase + 171 * sizeof(uint32_t);
    const bool stamped = !std::memcmp(chip + stampOffset, "OSCBCRC1", 8);
    assert(loader::installedIntact() == stamped);
    if (stamped) {
        const uint32_t bodyOffset = loader::BodyBase - loader::ResetBase;
        for (uint32_t pos : {0U, h.resetBytes - 1, bodyOffset, bodyOffset + h.bodyBytes - 1,
                             stampOffset, stampOffset + 28}) {
            chip[pos] ^= 1;
            assert(!loader::installedIntact());
            chip[pos] ^= 1;
        }
        chip[layout::CalibrationBase - loader::ResetBase] ^= 1;
        chip[layout::ApplicationBase - loader::ResetBase] ^= 1;
        assert(loader::installedIntact()); // Neither belongs to OSCBoot.
        // A consistent record CRC must not allow lengths outside the owned flash.
        loader::Header stamp;
        std::memcpy(&stamp, chip + stampOffset, sizeof stamp);
        stamp.bodyBytes = UINT32_MAX - 15;
        stamp.headerCrc = Crc32::compute(&stamp, offsetof(loader::Header, headerCrc));
        std::memcpy(chip + stampOffset, &stamp, sizeof stamp);
        assert(!loader::installedIntact());
    }
    incompleteErase = true;
    operations = 0;
    assert(!loader::stage("file", screen));
    const char* eraseError = loader::install(screen);
    assert(eraseError && !std::strcmp(eraseError, "BOOTLOADER ERASE VERIFY FAILED") && operations == 1);
    incompleteErase = false;
    for (const auto address : {loader::BodyBase, loader::ResetBase + layout::ProgramBytes, loader::ResetBase}) {
        corruptWrite = address;
        std::memset(chip, 0x55, ChipBytes);
        assert(!loader::stage("file", screen));
        const char* error = loader::install(screen);
        assert(error && !std::strcmp(error, "BOOTLOADER READBACK FAILED"));
        assert(!std::strcmp(lastStage, "VERIFYING FLASH") && lastDone < lastTotal);
        if (address != loader::ResetBase)
            assert(std::all_of(chip, chip + layout::ProgramBytes, [](uint8_t b) { return b == 0xff; }));
        assert(!loader::installedIntact());
    }
    corruptWrite = 0;
    for (failAt = 1; failAt <= steps; ++failAt) {
        operations = 0;
        std::memset(chip, 0x55, ChipBytes);
        assert(!loader::stage("file", screen) && loader::install(screen));
        assert(operations == failAt && loader::install(screen));
        // Failure before the first erase leaves the old reset vector; all other
        // simulated failures precede publication of the new one.
        assert(chip[0] == (failAt == 1 ? 0x55 : 0xff));
        assert(chip[layout::CalibrationBase - loader::ResetBase] == 0x55);
        assert(chip[layout::ApplicationBase - loader::ResetBase] == 0x55);
    }
#ifndef OPENOSC_GD32H737
    // Optional private input; never check a unit's factory data into the repo.
    if (const auto* path = std::getenv("OSCBOOT_FACTORY_BACKUP")) {
        std::ifstream stream(path, std::ios::binary);
        file.assign(std::istreambuf_iterator<char>(stream), {});
        assert(file.size() == layout::FactoryBytes);
        const auto backup = file;
        std::memset(chip, 0x55, ChipBytes);
        std::memcpy(chip + loader::ResetBytes, file.data() + loader::ResetBytes,
                    layout::FactoryBytes - loader::ResetBytes);
        operations = failAt = 0;
        for (const auto pos : {0u, 4u, 7u * 4, loader::ResetBytes}) {
            file[pos] ^= 1;
            assert(loader::stage("backup.BIN", screen));
            assert(loader::install(screen) && !operations);
            file = backup;
        }
        constexpr char prefix[] = "update_gen_";
        auto marker = std::search(file.begin(), file.end(), prefix, prefix + sizeof prefix - 1);
        assert(marker != file.end());
        *marker = 'X';
        assert(loader::stage("backup.BIN", screen) && loader::install(screen) && !operations);
        file = backup;
        assert(!loader::stage("backup.BIN", screen) && loader::stagedInfo().stock);
        assert(!loader::install(screen));
        assert(!std::memcmp(chip, backup.data(), layout::FactoryBytes));
        assert(chip[layout::ApplicationBase - loader::ResetBase] == 0x55);
        assert(chip[loader::BodyBase - loader::ResetBase] == 0xff);
        // A build with different non-vector bytes is recognized by structure.
        file[loader::ResetBytes - 1] ^= 1;
        assert(!loader::stage("different-revision.bin", screen));
    }
#endif
}
