#include "openosc/storage/file_extents.hpp"

namespace openosc {
// Each cluster through FatFs's own seek, a byte into it: the walk ends with the file's size, so a FAT
// chain that loops or leaves the volume is refused and never followed further.
FileExtents::Result FileExtents::map(FIL& file) {
    struct Run { uint32_t address, bytes; };
    Run spans[MaxRuns];
    unsigned runs = 0;
    FATFS* fs = file.obj.fs;
    const uint32_t size = f_size(&file);
    if (!fs || !size || !fs->csize) return Result::Scattered;
    const uint32_t cluster = uint32_t(fs->csize) * fs->ssize;
    const uint32_t clusters = (size - 1) / cluster + 1;
    for (uint32_t index = 0; index < clusters; ++index) {
        const FRESULT sought = f_lseek(&file, FSIZE_t(index) * cluster + 1);
        if (sought == FR_INT_ERR) return Result::Scattered; // A cluster outside the volume.
        if (sought != FR_OK) return Result::Unreadable;
        const DWORD at = file.clust;
        if (at < 2 || at >= fs->n_fatent) return Result::Scattered;
        const uint64_t address = (uint64_t(fs->database) + uint64_t(at - 2) * fs->csize) * fs->ssize;
        const uint32_t bytes = size - index * cluster < cluster ? size - index * cluster : cluster;
        if (address + bytes > 0xffffffffULL) return Result::Scattered;
        for (unsigned i = 0; i < runs; ++i) // A cluster twice: the chain loops.
            if (address < uint64_t(spans[i].address) + spans[i].bytes && spans[i].address < address + bytes)
                return Result::Scattered;
        Run* last = runs ? &spans[runs - 1] : nullptr;
        if (last && uint64_t(last->address) + last->bytes == address) last->bytes += bytes;
        else if (runs == MaxRuns) return Result::Scattered;
        else spans[runs++] = {uint32_t(address), bytes};
    }
    return f_lseek(&file, 0) == FR_OK ? Result::Mapped : Result::Unreadable;
}
}
