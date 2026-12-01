#pragma once
#include <array>
#include <cstdint>
#include <cstdio>

namespace buddy::bbf {

enum class TLVType : uint8_t {
    RESOURCES_TARBALL = 9,
    RESOURCES_TARBALL_DIGEST = 10,
    BOOTLOADER_TARBALL = 11,
    BOOTLOADER_TARBALL_DIGEST = 12,
};

bool seek_to_tlv_entry(FILE *bbf, TLVType type, uint32_t &length);

/// Version of the firmware a BBF holds, as written in its header
struct FirmwareVersion {
    uint8_t major;
    uint8_t minor;
    uint8_t patch;
    uint16_t build_number;

    /// Empty for a final release
    std::array<char, 6> prerelease;
};

/// Reads the version of the firmware from the header of \p bbf.
/// \returns false if the file is too short to be a BBF
bool read_firmware_version(FILE *bbf, FirmwareVersion &version);

}; // namespace buddy::bbf
