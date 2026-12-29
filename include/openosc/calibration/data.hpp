#pragma once
#include <cstddef>
#include <cstdint>

namespace openosc {
// Recovery identifies the factory record without writing it. Zero-padded compact
// and MKR records can also satisfy the long CRC; ambiguous records use the long ID.
enum class FactoryRecordFormat : uint8_t { Long, Compact, Ambiguous, Mkr };
inline const char *factoryRecordName(FactoryRecordFormat format) {
    return format == FactoryRecordFormat::Compact ? "COMPACT" : format == FactoryRecordFormat::Ambiguous ? "AMBIGUOUS"
         : format == FactoryRecordFormat::Mkr ? "MKR" : "LONG";
}
class CalibrationData {
  public:
    static constexpr size_t RecordBytes = 346;
    bool load(const uint8_t *bytes, size_t length);
    uint16_t crc() const { return crc_; }
    FactoryRecordFormat format() const { return format_; }

  private:
    uint16_t crc_ = 0;
    FactoryRecordFormat format_ = FactoryRecordFormat::Long;
};
} // namespace openosc
