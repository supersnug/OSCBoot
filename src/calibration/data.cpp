#include "openosc/calibration/data.hpp"
#include "openosc/data/binary.hpp"
#include "openosc/data/crc16.hpp"
#include <cmath>
#include <cstring>

namespace openosc {
namespace {
constexpr unsigned OffsetBytes = 336, LongDataBytes = 344, MkrDataBytes = 340;
bool plausibleGain(uint16_t word) { return word >= 100 && word <= 199; }
// Each offset node must fit the factory PWM compare range.
bool plausibleNodes(const uint8_t *bytes) {
    for (unsigned i = 0; i < OffsetBytes; i += 2) if (Binary::readLe(bytes + i, 2) > 9999) return false;
    return true;
}
} // namespace
bool CalibrationData::load(const uint8_t *bytes, size_t length) {
    if (!bytes || length != RecordBytes) return false;
    const bool longValid = Crc16::compute(bytes, LongDataBytes) == Binary::readLe(bytes + LongDataBytes, 2);
    bool tailZero = true;
    for (unsigned i = OffsetBytes + 2; i < RecordBytes; ++i) tailZero = tailZero && !bytes[i];
    const uint16_t prefixWord = Binary::readLe(bytes + OffsetBytes, 2);
    const bool prefixValid = Crc16::compute(bytes, OffsetBytes) == prefixWord; // The offsets' own CRC at +336.
    const bool compactValid = tailZero && prefixValid; // Zero-padded: implies longValid.
    const uint16_t secondWord = Binary::readLe(bytes + OffsetBytes + 2, 2), mkrCrc = Binary::readLe(bytes + MkrDataBytes, 2);
    const bool mkrValid = Crc16::compute(bytes, MkrDataBytes) == mkrCrc;
    // What Auto takes as MKR: its CRC, both gains written and in the factory's band, every node a compare.
    const bool mkrPlausible = mkrValid && plausibleGain(prefixWord) && plausibleGain(secondWord) && plausibleNodes(bytes);
    bool padding = true; // Zeros after the MKR CRC: then also long-valid with CRC 0 (the zero residue).
    for (unsigned i = MkrDataBytes + 2; i < RecordBytes; ++i) padding = padding && !bytes[i];
    FactoryRecordFormat format;
    if (compactValid) format = plausibleGain(prefixWord) ? FactoryRecordFormat::Ambiguous : FactoryRecordFormat::Compact;
    else if (longValid) format = mkrPlausible && padding ? FactoryRecordFormat::Ambiguous : FactoryRecordFormat::Long;
    else if (mkrPlausible) format = FactoryRecordFormat::Mkr;
    else if (prefixValid && plausibleNodes(bytes)) format = FactoryRecordFormat::Compact;
    else return false;

    if (format == FactoryRecordFormat::Compact) crc_ = prefixWord;
    else if (format == FactoryRecordFormat::Mkr) crc_ = mkrCrc;
    else {
        // Long and ambiguous records must have a finite interleave correction.
        const uint32_t raw = Binary::readLe(bytes + OffsetBytes + 4, 4);
        float correction;
        std::memcpy(&correction, &raw, sizeof correction);
        if (!std::isfinite(correction)) return false;
        crc_ = Binary::readLe(bytes + LongDataBytes, 2);
    }
    format_ = format;
    return true;
}
} // namespace openosc
