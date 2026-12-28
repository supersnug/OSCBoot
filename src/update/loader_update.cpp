#ifdef OPENOSC_RESET_LOADER
#include "openosc/update/loader_update.hpp"
#include "openosc/update/crc32.hpp"
#include "openosc/update/internal_flash.hpp"
#include "openosc/platform/watchdog.hpp"
#include "ff.h"
#include <cstring>
#include <strings.h>

namespace openosc::loader {
namespace {
alignas(32) uint8_t image[ResetBytes + BodyBytes] __attribute__((section(".loader_staging")));
Header header;
bool ready;

bool exact(FIL& file, void* destination, unsigned size) {
    UINT count = 0;
    return f_read(&file, destination, size, &count) == FR_OK && count == size;
}
bool validSize(uint32_t size, uint32_t capacity) {
    return size >= 16 && size <= capacity && size % layout::ProgramBytes == 0;
}
const char* readImage(FIL& file) {
    if (!exact(file, &header, sizeof header) || std::memcmp(header.magic, "ZT706BL1", 8) ||
        Crc32::compute(&header, offsetof(Header, headerCrc)) != header.headerCrc)
        return "INVALID BOOTLOADER HEADER";
    if (header.board != layout::BoardId) return "WRONG BOOTLOADER BOARD";
    if (!validSize(header.resetBytes, ResetBytes) || !validSize(header.bodyBytes, BodyBytes) ||
        f_size(&file) != sizeof header + header.resetBytes + header.bodyBytes)
        return "INVALID BOOTLOADER SIZE";
    const unsigned total = header.resetBytes + header.bodyBytes;
    constexpr unsigned vectorBytes = 171 * sizeof(uint32_t);
    if (header.resetBytes < vectorBytes) return "MISSING RESET VECTORS";
#ifndef OPENOSC_GD32H737
    if (header.bodyBytes < vectorBytes) return "MISSING APPLICATION RETURN ENTRY";
#endif
    for (unsigned offset = 0; offset < total;) {
        const unsigned count = total - offset < 4096 ? total - offset : 4096;
        if (!exact(file, image + offset, count)) return "BOOTLOADER READ FAILED";
        offset += count;
        Watchdog::progress();
    }
    if (Crc32::compute(image, header.resetBytes) != header.resetCrc ||
        Crc32::compute(image + header.resetBytes, header.bodyBytes) != header.bodyCrc)
        return "BOOTLOADER CRC FAILED";
    uint32_t vector[2];
    std::memcpy(vector, image, sizeof vector);
#ifdef OPENOSC_GD32H737
    const uint32_t bootSize = header.resetBytes;
#else
    const uint32_t bootSize = header.bodyBytes;
    if (std::memcmp(image, image + header.resetBytes, vectorBytes)) return "ENTRY TABLES DISAGREE";
#endif
    if (vector[0] != 0x2001ff00 || !(vector[1] & 1) ||
        !within(vector[1] & ~1U, 2, layout::LoaderBase, bootSize))
        return "INVALID BOOTLOADER VECTORS";
    return nullptr;
}
bool writePart(InternalFlash& flash, uint32_t base, const uint8_t* bytes, uint32_t size) {
    for (uint32_t offset = 0; offset < size; offset += layout::SectorBytes) {
        const uint32_t address = base + offset;
        if (address != ResetBase && !flash.eraseSector(address)) return false;
        const uint32_t count = size - offset < layout::SectorBytes ? size - offset : layout::SectorBytes;
        const uint32_t skip = address == ResetBase ? layout::ProgramBytes : 0;
        if (count > skip && !flash.program(address + skip, bytes + offset + skip, count - skip)) return false;
        Watchdog::progress();
    }
    return true;
}
}

bool candidate(const char* path) {
    const char* dot = std::strrchr(path, '.');
    return dot && !strcasecmp(dot, ".obl");
}
const char* stage(const char* path) {
    ready = false;
    FIL file{};
    if (f_open(&file, path, FA_READ) != FR_OK) return "CANNOT OPEN BOOTLOADER";
    const char* error = readImage(file);
    if (f_close(&file) != FR_OK && !error) error = "CANNOT CLOSE BOOTLOADER";
    ready = !error;
    return error;
}
const char* install() {
    if (!ready) return "BOOTLOADER NOT STAGED";
    ready = false;
    InternalFlash flash(InternalFlash::Region::Loader);
    // All handlers, code, constants and source bytes are now in SRAM. Publish reset last.
    const bool written = flash.eraseSector(ResetBase) &&
        writePart(flash, BodyBase, image + header.resetBytes, header.bodyBytes) &&
        writePart(flash, ResetBase, image, header.resetBytes) &&
        flash.program(ResetBase, image, layout::ProgramBytes);
    flash.lock();
    if (!written) return flash.error();
    if (Crc32::compute(reinterpret_cast<const void*>(ResetBase), header.resetBytes) != header.resetCrc ||
        Crc32::compute(reinterpret_cast<const void*>(BodyBase), header.bodyBytes) != header.bodyCrc)
        return "BOOTLOADER READBACK FAILED";
    return nullptr;
}
}
#endif
