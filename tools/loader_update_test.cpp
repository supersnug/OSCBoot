// Linux host test: run the actual loader reader and installer against a file
// in memory and simulated erased/programmed sectors. No device is accessed.
#include "openosc/update/loader_update.hpp"
#include "openosc/update/internal_flash.hpp"
#include "openosc/update/crc32.hpp"
#include "openosc/platform/watchdog.hpp"
#include "ff.h"
#include <sys/mman.h>
#include <algorithm>
#include <cassert>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

using namespace openosc;
namespace {
std::vector<uint8_t> file;
size_t cursor, operations, failAt;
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
void Watchdog::progress() {}
void InternalFlash::lock() {}
bool InternalFlash::eraseSector(uint32_t address) {
    assert(region_ == Region::Loader && loader::writable(address, layout::SectorBytes));
    assert(address % layout::SectorBytes == 0);
    if (injectedFailure()) { error_ = "erase"; return false; }
    std::memset(chip + (address - loader::ResetBase), 0xff, layout::SectorBytes);
    return true;
}
bool InternalFlash::program(uint32_t address, const void* src, size_t size) {
    assert(region_ == Region::Loader && loader::writable(address, size));
    assert(!(address % 16) && !(size % 16));
    if (injectedFailure()) { error_ = "program"; return false; }
    uint8_t* dst = chip + (address - loader::ResetBase);
    assert(std::all_of(dst, dst + size, [](uint8_t b) { return b == 0xff; }));
    std::memcpy(dst, src, size);
    return true;
}
int main(int argc, char** argv) {
    assert(argc >= 2);
    std::ifstream input(argv[1], std::ios::binary);
    const std::vector<uint8_t> original{std::istreambuf_iterator<char>(input), {}};
    assert(original.size() > sizeof(loader::Header));
    assert(mmap(chip, ChipBytes, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == chip);
    // Optional remaining arguments are genuine packages for other models / MCUs.
    for (int i = 2; i < argc; ++i) {
        std::ifstream other(argv[i], std::ios::binary);
        file.assign(std::istreambuf_iterator<char>(other), {});
        const char* error = loader::stage("file");
        assert(error && !std::strcmp(error, "WRONG BOOTLOADER BOARD"));
        assert(loader::install() && !operations);
    }
    for (size_t pos : {size_t(0), size_t(8), size_t(31), original.size() - 1}) {
        file = original;
        file[pos] ^= 1;
        if (pos == 8) { // A well-formed header with the wrong board.
            const uint32_t crc = Crc32::compute(file.data(), 28);
            std::memcpy(file.data() + 28, &crc, sizeof crc);
        }
        assert(loader::stage("file") && loader::install() && !operations);
    }
    file = original;
    file.pop_back();
    assert(loader::stage("file") && loader::install() && !operations);
    file = original;
    loader::Header h;
    std::memcpy(&h, file.data(), sizeof h);
    std::memset(chip, 0x55, ChipBytes);
    assert(!loader::stage("file") && !loader::install());
    assert(!std::memcmp(chip, original.data() + sizeof h, h.resetBytes));
    assert(!std::memcmp(chip + (loader::BodyBase - loader::ResetBase),
                        original.data() + sizeof h + h.resetBytes, h.bodyBytes));
    const size_t steps = operations;
    for (failAt = 1; failAt <= steps; ++failAt) {
        operations = 0;
        std::memset(chip, 0x55, ChipBytes);
        assert(!loader::stage("file") && loader::install());
        assert(operations == failAt && loader::install());
        // Failure before the first erase leaves the old reset vector; all other
        // simulated failures precede publication of the new one.
        assert(chip[0] == (failAt == 1 ? 0x55 : 0xff));
        assert(chip[layout::CalibrationBase - loader::ResetBase] == 0x55);
        assert(chip[layout::ApplicationBase - loader::ResetBase] == 0x55);
    }
}
