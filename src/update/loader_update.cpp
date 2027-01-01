#include "openosc/update/loader_update.hpp"
#include "openosc/update/crc32.hpp"
#include "openosc/update/internal_flash.hpp"
#include "openosc/update/stock_image.hpp"
#include "ff.h"
#include <algorithm>
#include <cstring>
#include <strings.h>

namespace openosc::loader {
namespace {
alignas(32) uint8_t image[ResetBytes + BodyBytes] __attribute__((section(".loader_staging")));
Header header;
ImageInfo info{};
bool ready;
constexpr unsigned VectorBytes = 171 * sizeof(uint32_t);

bool exact(FIL& file, void* destination, unsigned size) {
    UINT count = 0;
    return f_read(&file, destination, size, &count) == FR_OK && count == size;
}
bool validSize(uint32_t size, uint32_t capacity) {
    return size >= 16 && size <= capacity && size % layout::ProgramBytes == 0;
}
#ifndef OPENOSC_GD32H737
const char* readStock(FIL& file, Display& screen) {
    if (f_size(&file) != layout::FactoryBytes) return "INVALID FACTORY BACKUP SIZE";
    for (unsigned offset = 0; offset < layout::FactoryBytes; offset += 4096) {
        screen.progress("CHECKING FILE", offset, layout::FactoryBytes);
        if (!exact(file, image + offset, 4096)) return "FACTORY BACKUP READ FAILED";
    }
    if (!stock::compatible(image)) return "UNRECOGNIZED FACTORY BOOTLOADER";
    const auto* calibration = reinterpret_cast<const uint8_t*>(layout::CalibrationBase);
    if (std::memcmp(image + ResetBytes, calibration, layout::FactoryBytes - ResetBytes))
        return "FACTORY DATA DOES NOT MATCH";
    const auto crc = Crc32::compute(image, ResetBytes);
    header = {};
    header.resetBytes = ResetBytes;
    header.resetCrc = crc;
    info = {"FACTORY", ResetBytes, crc, true};
    screen.progress("CHECKING FILE", layout::FactoryBytes, layout::FactoryBytes);
    return nullptr;
}
#endif
const char* imageVersion(const uint8_t* boot, unsigned size) {
    constexpr unsigned offset = VectorBytes + sizeof(Header);
    if (size < offset + sizeof(VersionRecord) ||
        std::memcmp(boot + offset, "OSCVER1", sizeof(VersionRecord::marker))) return "UNKNOWN";
    const char* version = reinterpret_cast<const char*>(boot + offset + offsetof(VersionRecord, version));
    const auto length = strnlen(version, sizeof(VersionRecord::version));
    if (!length || length == sizeof(VersionRecord::version)) return "UNKNOWN";
    for (size_t i = 0; i < length; ++i)
        if (version[i] < '!' || version[i] > '~') return "UNKNOWN";
    return version;
}
const char* readImage(FIL& file, Display& screen) {
    if (!exact(file, &header, sizeof header) || std::memcmp(header.magic, "ZT706BL1", 8) ||
        Crc32::compute(&header, offsetof(Header, headerCrc)) != header.headerCrc)
        return "INVALID BOOTLOADER HEADER";
    if (header.board != layout::BoardId) return "WRONG BOOTLOADER BOARD";
    if (!validSize(header.resetBytes, ResetBytes) || !validSize(header.bodyBytes, BodyBytes) ||
        f_size(&file) != sizeof header + header.resetBytes + header.bodyBytes)
        return "INVALID BOOTLOADER SIZE";
    const unsigned total = header.resetBytes + header.bodyBytes;
    if (header.resetBytes < VectorBytes) return "MISSING RESET VECTORS";
#ifndef OPENOSC_GD32H737
    if (header.bodyBytes < VectorBytes) return "MISSING APPLICATION RETURN ENTRY";
#endif
    for (unsigned offset = 0; offset < total;) {
        screen.progress("CHECKING FILE", offset, total);
        const unsigned count = total - offset < 4096 ? total - offset : 4096;
        if (!exact(file, image + offset, count)) return "BOOTLOADER READ FAILED";
        offset += count;
    }
    if (Crc32::compute(image, header.resetBytes) != header.resetCrc ||
        Crc32::compute(image + header.resetBytes, header.bodyBytes) != header.bodyCrc)
        return "BOOTLOADER CRC FAILED";
    uint32_t vector[2];
    std::memcpy(vector, image, sizeof vector);
#ifdef OPENOSC_GD32H737
    const uint8_t* boot = image;
    const uint32_t bootSize = header.resetBytes;
#else
    const uint8_t* boot = image + header.resetBytes;
    const uint32_t bootSize = header.bodyBytes;
    if (std::memcmp(image, image + header.resetBytes, VectorBytes)) return "ENTRY TABLES DISAGREE";
#endif
    if (vector[0] != 0x2001ff00 || !(vector[1] & 1) ||
        !within(vector[1] & ~1U, 2, layout::LoaderBase, bootSize))
        return "INVALID BOOTLOADER VECTORS";
    info = {imageVersion(boot, bootSize), total, Crc32::compute(image, total)};
    screen.progress("CHECKING FILE", total, total);
    return nullptr;
}
bool writePart(InternalFlash& flash, uint32_t base, const uint8_t* bytes, uint32_t size,
               Display& screen, uint32_t& written) {
    for (uint32_t offset = 0; offset < size; offset += layout::SectorBytes) {
        const uint32_t address = base + offset;
        if (address != ResetBase && !flash.eraseSector(address)) return false;
        const uint32_t count = size - offset < layout::SectorBytes ? size - offset : layout::SectorBytes;
        const uint32_t skip = address == ResetBase ? layout::ProgramBytes : 0;
        if (count > skip && !flash.program(address + skip, bytes + offset + skip, count - skip)) return false;
        written += count - skip;
        screen.progress("WRITING BOOTLOADER", written, header.resetBytes + header.bodyBytes - layout::ProgramBytes);
    }
    return true;
}
bool readbackMatches(const uint8_t* resetPrefix, Display& screen, uint32_t& verified) {
    const auto* reset = reinterpret_cast<const uint8_t*>(ResetBase);
    Crc32 resetCrc;
    resetCrc.update(resetPrefix, layout::ProgramBytes);
    verified += layout::ProgramBytes;
    const uint32_t total = 2 * (header.resetBytes + header.bodyBytes);
    auto check = [&](Crc32& crc, const uint8_t* data, uint32_t size, uint32_t expected) {
        while (size) {
            screen.progress("VERIFYING FLASH", verified, total);
            const auto count = std::min(size, uint32_t{4096});
            crc.update(data, count);
            data += count;
            size -= count;
            verified += count;
        }
        return crc.value() == expected;
    };
    Crc32 bodyCrc;
    return check(resetCrc, reset + layout::ProgramBytes, header.resetBytes - layout::ProgramBytes, header.resetCrc)
        && check(bodyCrc, reinterpret_cast<const uint8_t*>(BodyBase), header.bodyBytes, header.bodyCrc);
}
}

bool installedIntact() {
    const auto* reset = reinterpret_cast<const uint8_t*>(ResetBase);
    const auto* body = reinterpret_cast<const uint8_t*>(BodyBase);
    const bool bootAtReset = layout::LoaderBase == ResetBase;
    const auto* boot = bootAtReset ? reset : body;
    Header stamp;
    std::memcpy(&stamp, boot + VectorBytes, sizeof stamp);
    // Check the fixed-size record before using either length to read flash.
    if (std::memcmp(stamp.magic, "OSCBCRC1", 8) ||
        Crc32::compute(&stamp, offsetof(Header, headerCrc)) != stamp.headerCrc ||
        stamp.board != layout::BoardId || !validSize(stamp.resetBytes, ResetBytes) ||
        !validSize(stamp.bodyBytes, BodyBytes)) return false;
    const uint32_t bootBytes = bootAtReset ? stamp.resetBytes : stamp.bodyBytes;
    constexpr unsigned afterStamp = VectorBytes + sizeof stamp;
    if (bootBytes < afterStamp || stamp.resetBytes < VectorBytes) return false;
    Crc32 bootCrc;
    bootCrc.update(boot, VectorBytes);
    bootCrc.update(boot + afterStamp, bootBytes - afterStamp);
    if (bootAtReset)
        return bootCrc.value() == stamp.resetCrc && Crc32::compute(body, stamp.bodyBytes) == stamp.bodyCrc;
    return bootCrc.value() == stamp.bodyCrc && Crc32::compute(reset, stamp.resetBytes) == stamp.resetCrc;
}

bool candidate(const char* path) {
    const char* dot = std::strrchr(path, '.');
    return dot && !strcasecmp(dot, ".obl");
}
bool stockCandidate(const char* path) {
#ifndef OPENOSC_GD32H737
    const char* dot = std::strrchr(path, '.');
    return dot && !strcasecmp(dot, ".bin");
#else
    (void)path;
    return false;
#endif
}
const ImageInfo& stagedInfo() { return info; }
const char* stage(const char* path, Display& screen) {
    ready = false;
    info = {};
    FIL file{};
    if (f_open(&file, path, FA_READ) != FR_OK) return "CANNOT OPEN BOOTLOADER";
    const char* error;
#ifndef OPENOSC_GD32H737
    if (stockCandidate(path)) error = readStock(file, screen);
    else
#endif
        error = readImage(file, screen);
    if (f_close(&file) != FR_OK && !error) error = "CANNOT CLOSE BOOTLOADER";
    ready = !error;
    return error;
}
const char* install(Display& screen) {
    if (!ready) return "BOOTLOADER NOT STAGED";
    ready = false;
    InternalFlash flash(InternalFlash::Region::Loader);
    // All handlers, code, constants and source bytes are now in SRAM. Publish reset last.
    const auto* reset = reinterpret_cast<const uint8_t*>(ResetBase);
    constexpr unsigned prefix = layout::ProgramBytes;
    uint32_t written = 0, verified = 0;
    screen.progress("WRITING BOOTLOADER", 0, header.resetBytes + header.bodyBytes - prefix);
    const char* error = nullptr;
    if (!flash.eraseSector(ResetBase)) {
        error = flash.error();
    } else if (!std::all_of(reset, reset + prefix, [](uint8_t byte) { return byte == 0xff; })) {
        error = "BOOTLOADER ERASE VERIFY FAILED";
    } else if (info.stock && (!flash.eraseSector(BodyBase) ||
               *reinterpret_cast<const uint32_t*>(BodyBase) != 0xffffffffu)) {
        // The factory loader tests this entry before launching it. Do not let it
        // start the former OSCBoot body after its reset segment has been replaced.
        error = "CANNOT CLEAR OLD LOADER ENTRY";
    } else if (!writePart(flash, BodyBase, image + header.resetBytes, header.bodyBytes, screen, written) ||
               !writePart(flash, ResetBase, image, header.resetBytes, screen, written)) {
        error = flash.error();
    } else {
        // Verify the prospective image while the reset vector is still erased.
        if (!readbackMatches(image, screen, verified))
            error = "BOOTLOADER READBACK FAILED";
        else if (!flash.program(ResetBase, image, prefix))
            error = flash.error();
        else if (!readbackMatches(reset, screen, verified))
            error = "BOOTLOADER READBACK FAILED";
#ifndef OPENOSC_GD32H737
        else if (info.stock && std::memcmp(image + ResetBytes,
                 reinterpret_cast<const void*>(layout::CalibrationBase), layout::FactoryBytes - ResetBytes))
            error = "FACTORY DATA READBACK FAILED";
#endif
    }
    flash.lock();
    if (!error) screen.progress("UPDATE VERIFIED", 1, 1);
    return error;
}
}
