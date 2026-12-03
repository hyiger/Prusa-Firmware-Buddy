/// @file
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>

/// The file a backup of the printer settings is kept in.
///
/// It holds a header saying what the backup is of, the settings as records of an identifier and
/// raw data, and a checksum of all that. Everything is little endian.
namespace settings_backup {

/// What a backup is of
struct Info {
    uint8_t printer_type = 0;
    uint8_t printer_version = 0;
    uint8_t printer_subversion = 0;

    /// Version of the meaning of the settings
    uint8_t config_version = 0;

    /// Version of the firmware that made the backup, for showing to the user
    std::array<char, 32> firmware_version = {};

    /// Serial number of the printer the backup was made on. Empty if the backup does not tell.
    std::array<char, 32> serial_number = {};
};

/// The biggest data a record can hold
inline constexpr size_t max_record_size = 512;

class Writer {

public:
    /// \param file opened for binary writing, empty
    explicit Writer(FILE *file)
        : file_(file) {}

    void begin(const Info &info);

    void write_record(uint16_t id, std::span<const std::byte> data);

    /// \returns whether the whole backup has been written
    bool finish();

private:
    void write(const void *data, size_t size);

private:
    FILE *file_;
    uint32_t crc_ = 0;
    bool ok_ = true;
};

class Reader {

public:
    enum class OpenResult {
        ok,

        /// The file is not a backup, or it is a backup of a kind this firmware does not know
        not_a_backup,

        /// The file is damaged
        corrupted,
    };

    /// Checks the whole file and reads what the backup is of.
    /// \param file opened for binary reading
    OpenResult open(FILE *file, Info &info);

    enum class NextResult {
        /// A record has been read
        record,

        /// There are no more records
        end,

        /// The file could not be read, or it ends without the record that closes it
        error,
    };

    /// Reads the next record of the opened file into \p buffer, which has to hold \p max_record_size.
    NextResult next_record(uint16_t &id, std::span<std::byte> buffer, size_t &size);

private:
    FILE *file_ = nullptr;
};

} // namespace settings_backup
