#include "settings_backup_file.hpp"

#include <algorithm>
#include <cstring>

#include <crc32.h>

namespace settings_backup {

namespace {

    constexpr std::array<char, 8> magic { 'B', 'U', 'D', 'D', 'Y', 'C', 'F', 'G' };

    /// Backups of the format 1 lack the serial number in the header, and are read all the same
    constexpr uint16_t format_version = 2;
    constexpr uint16_t format_version_without_serial = 1;

    /// Identifier of the record that closes the list of records. Settings never get it, their identifiers have 14 bits.
    constexpr uint16_t end_record_id = 0xFFFF;

    constexpr size_t header_size_without_serial = magic.size() + sizeof(format_version) + 4 + sizeof(Info::firmware_version);
    constexpr size_t header_size = header_size_without_serial + sizeof(Info::serial_number);
    constexpr size_t record_header_size = 4;
    constexpr size_t crc_size = 4;

    void put_u16(uint8_t *target, uint16_t value) {
        target[0] = value & 0xFF;
        target[1] = value >> 8;
    }

    uint16_t get_u16(const uint8_t *source) {
        return static_cast<uint16_t>(source[0] | (source[1] << 8));
    }

} // namespace

void Writer::write(const void *data, size_t size) {
    crc_ = crc32_sw(static_cast<const uint8_t *>(data), size, crc_);
    ok_ = ok_ && (fwrite(data, 1, size, file_) == size);
}

void Writer::begin(const Info &info) {
    std::array<uint8_t, header_size> header;
    uint8_t *pos = header.data();

    memcpy(pos, magic.data(), magic.size());
    pos += magic.size();
    put_u16(pos, format_version);
    pos += sizeof(format_version);
    *pos++ = info.printer_type;
    *pos++ = info.printer_version;
    *pos++ = info.printer_subversion;
    *pos++ = info.config_version;
    memcpy(pos, info.firmware_version.data(), info.firmware_version.size());
    pos += info.firmware_version.size();
    memcpy(pos, info.serial_number.data(), info.serial_number.size());

    write(header.data(), header.size());
}

void Writer::write_record(uint16_t id, std::span<const std::byte> data) {
    if (data.size() > max_record_size) {
        ok_ = false;
        return;
    }

    std::array<uint8_t, record_header_size> header;
    put_u16(header.data(), id);
    put_u16(header.data() + 2, static_cast<uint16_t>(data.size()));

    write(header.data(), header.size());
    write(data.data(), data.size());
}

bool Writer::finish() {
    write_record(end_record_id, {});

    // The checksum itself is not a part of what it sums
    const std::array<uint8_t, crc_size> crc {
        static_cast<uint8_t>(crc_),
        static_cast<uint8_t>(crc_ >> 8),
        static_cast<uint8_t>(crc_ >> 16),
        static_cast<uint8_t>(crc_ >> 24),
    };
    ok_ = ok_ && (fwrite(crc.data(), 1, crc.size(), file_) == crc.size());

    return ok_ && (fflush(file_) == 0);
}

Reader::OpenResult Reader::open(FILE *file, Info &info) {
    file_ = nullptr;

    if (fseek(file, 0, SEEK_END) != 0) {
        return OpenResult::not_a_backup;
    }
    const long file_size = ftell(file);
    if (file_size < static_cast<long>(header_size_without_serial + record_header_size + crc_size) || fseek(file, 0, SEEK_SET) != 0) {
        return OpenResult::not_a_backup;
    }

    std::array<uint8_t, header_size> header;
    if (fread(header.data(), 1, header_size_without_serial, file) != header_size_without_serial) {
        return OpenResult::not_a_backup;
    }

    const uint8_t *pos = header.data();
    if (memcmp(pos, magic.data(), magic.size()) != 0) {
        return OpenResult::not_a_backup;
    }
    pos += magic.size();
    const uint16_t version = get_u16(pos);
    if (version != format_version && version != format_version_without_serial) {
        return OpenResult::not_a_backup;
    }
    const size_t read_header_size = (version == format_version) ? header_size : header_size_without_serial;
    if (file_size < static_cast<long>(read_header_size + record_header_size + crc_size)) {
        return OpenResult::corrupted;
    }
    if (fread(header.data() + header_size_without_serial, 1, read_header_size - header_size_without_serial, file) != read_header_size - header_size_without_serial) {
        return OpenResult::corrupted;
    }
    pos += sizeof(format_version);
    info.printer_type = *pos++;
    info.printer_version = *pos++;
    info.printer_subversion = *pos++;
    info.config_version = *pos++;
    memcpy(info.firmware_version.data(), pos, info.firmware_version.size());
    info.firmware_version.back() = '\0';
    pos += info.firmware_version.size();
    info.serial_number = {};
    if (version == format_version) {
        memcpy(info.serial_number.data(), pos, info.serial_number.size());
        info.serial_number.back() = '\0';
    }

    // Checksum of everything but the checksum
    uint32_t crc = crc32_sw(header.data(), read_header_size, 0);
    size_t remaining = file_size - read_header_size - crc_size;
    std::array<uint8_t, 64> chunk;
    while (remaining > 0) {
        const size_t chunk_size = std::min(remaining, chunk.size());
        if (fread(chunk.data(), 1, chunk_size, file) != chunk_size) {
            return OpenResult::corrupted;
        }
        crc = crc32_sw(chunk.data(), chunk_size, crc);
        remaining -= chunk_size;
    }

    std::array<uint8_t, crc_size> stored_crc;
    if (fread(stored_crc.data(), 1, stored_crc.size(), file) != stored_crc.size()) {
        return OpenResult::corrupted;
    }
    const uint32_t expected_crc = stored_crc[0] | (stored_crc[1] << 8) | (stored_crc[2] << 16) | (static_cast<uint32_t>(stored_crc[3]) << 24);
    if (crc != expected_crc) {
        return OpenResult::corrupted;
    }

    if (fseek(file, read_header_size, SEEK_SET) != 0) {
        return OpenResult::corrupted;
    }

    file_ = file;
    return OpenResult::ok;
}

Reader::NextResult Reader::next_record(uint16_t &id, std::span<std::byte> buffer, size_t &size) {
    if (!file_) {
        return NextResult::error;
    }

    std::array<uint8_t, record_header_size> header;
    if (fread(header.data(), 1, header.size(), file_) != header.size()) {
        return NextResult::error;
    }

    id = get_u16(header.data());
    size = get_u16(header.data() + 2);
    if (id == end_record_id) {
        return NextResult::end;
    }
    if (size > buffer.size() || fread(buffer.data(), 1, size, file_) != size) {
        return NextResult::error;
    }

    return NextResult::record;
}

} // namespace settings_backup
