#include <catch2/catch_test_macros.hpp>

#include <feature/settings_backup/settings_backup_file.hpp>

#include <crc32.h>
#include <cstring>
#include <unistd.h>
#include <memory>
#include <string>
#include <vector>

using namespace settings_backup;

namespace {

using FilePtr = std::unique_ptr<FILE, decltype([](FILE *file) { fclose(file); })>;

struct Record {
    uint16_t id;
    std::vector<std::byte> data;

    bool operator==(const Record &) const = default;
};

std::vector<std::byte> make_data(size_t size, uint8_t seed) {
    std::vector<std::byte> data(size);
    for (size_t i = 0; i < size; i++) {
        data[i] = static_cast<std::byte>(seed + i);
    }
    return data;
}

const Info test_info {
    .printer_type = 7,
    .printer_version = 10,
    .printer_subversion = 0,
    .config_version = 12,
    .firmware_version = { "8.0.3+50" },
    .serial_number = { "10589-3742441633333311" },
};

const std::vector<Record> test_records {
    { 0x0123, make_data(1, 1) },
    { 0x3FFF, make_data(max_record_size, 2) },
    { 0x0010, make_data(4, 3) },
    { 0x0011, {} },
};

FilePtr write_backup(const std::vector<Record> &records) {
    FilePtr file(tmpfile());
    Writer writer(file.get());
    writer.begin(test_info);
    for (const auto &record : records) {
        writer.write_record(record.id, record.data);
    }
    REQUIRE(writer.finish());
    return file;
}

/// Reads the records up to the end of the backup or to a failure, which \p last_result tells apart
std::vector<Record> read_records(Reader &reader, Reader::NextResult &last_result) {
    std::vector<Record> result;
    std::array<std::byte, max_record_size> buffer;
    uint16_t id;
    size_t size;
    while ((last_result = reader.next_record(id, buffer, size)) == Reader::NextResult::record) {
        result.push_back({ id, { buffer.begin(), buffer.begin() + size } });
    }
    return result;
}

std::vector<Record> read_records(Reader &reader) {
    Reader::NextResult last_result;
    auto result = read_records(reader, last_result);
    CHECK(last_result == Reader::NextResult::end);
    return result;
}

} // namespace

TEST_CASE("settings_backup: what is written is read back", "[settings_backup]") {
    const auto file = write_backup(test_records);

    Reader reader;
    Info info;
    REQUIRE(reader.open(file.get(), info) == Reader::OpenResult::ok);
    CHECK(info.printer_type == test_info.printer_type);
    CHECK(info.printer_version == test_info.printer_version);
    CHECK(info.printer_subversion == test_info.printer_subversion);
    CHECK(info.config_version == test_info.config_version);
    CHECK(std::string(info.firmware_version.data()) == "8.0.3+50");
    CHECK(std::string(info.serial_number.data()) == "10589-3742441633333311");

    CHECK(read_records(reader) == test_records);
}

TEST_CASE("settings_backup: a backup of the format without the serial number", "[settings_backup]") {
    // Magic, format version 1, what the backup is of, one record, the closing record
    std::vector<uint8_t> content { 'B', 'U', 'D', 'D', 'Y', 'C', 'F', 'G', 1, 0, 7, 10, 0, 12 };
    std::array<char, 32> firmware_version { "8.0.3+50" };
    content.insert(content.end(), firmware_version.begin(), firmware_version.end());
    content.insert(content.end(), { 0x23, 0x01, 2, 0, 0xAA, 0xBB });
    content.insert(content.end(), { 0xFF, 0xFF, 0, 0 });
    const uint32_t crc = crc32_sw(content.data(), content.size(), 0);
    for (int shift = 0; shift < 32; shift += 8) {
        content.push_back(static_cast<uint8_t>(crc >> shift));
    }

    FilePtr file(tmpfile());
    REQUIRE(fwrite(content.data(), 1, content.size(), file.get()) == content.size());

    Reader reader;
    Info info;
    info.serial_number = { "left over" };
    REQUIRE(reader.open(file.get(), info) == Reader::OpenResult::ok);
    CHECK(info.printer_type == 7);
    CHECK(info.config_version == 12);
    CHECK(std::string(info.firmware_version.data()) == "8.0.3+50");
    CHECK(std::string(info.serial_number.data()).empty());

    CHECK(read_records(reader) == std::vector<Record> { { 0x0123, { std::byte { 0xAA }, std::byte { 0xBB } } } });
}

TEST_CASE("settings_backup: a backup without settings", "[settings_backup]") {
    const auto file = write_backup({});

    Reader reader;
    Info info;
    REQUIRE(reader.open(file.get(), info) == Reader::OpenResult::ok);
    CHECK(read_records(reader).empty());
}

TEST_CASE("settings_backup: a record too big is refused", "[settings_backup]") {
    FilePtr file(tmpfile());
    Writer writer(file.get());
    writer.begin(test_info);
    writer.write_record(1, make_data(max_record_size + 1, 0));
    CHECK_FALSE(writer.finish());
}

TEST_CASE("settings_backup: files that are not backups", "[settings_backup]") {
    Reader reader;
    Info info;
    std::array<std::byte, max_record_size> buffer;
    uint16_t id;
    size_t size;

    SECTION("empty file") {
        FilePtr file(tmpfile());
        CHECK(reader.open(file.get(), info) == Reader::OpenResult::not_a_backup);
    }

    SECTION("something else") {
        FilePtr file(tmpfile());
        for (int i = 0; i < 100; i++) {
            fputs("G1 X10 Y10 E1\n", file.get());
        }
        CHECK(reader.open(file.get(), info) == Reader::OpenResult::not_a_backup);
    }

    SECTION("a format of the future") {
        const auto file = write_backup(test_records);
        fseek(file.get(), 8, SEEK_SET);
        fputc(3, file.get());
        CHECK(reader.open(file.get(), info) == Reader::OpenResult::not_a_backup);
    }

    // Nothing is read from a file that was not opened
    CHECK(reader.next_record(id, buffer, size) == Reader::NextResult::error);
}

TEST_CASE("settings_backup: a file that stops being readable is not taken for its end", "[settings_backup]") {
    // The drive can go away between the check of the file and the reading of its records
    const auto file = write_backup(test_records);
    fseek(file.get(), 0, SEEK_END);
    const long file_size = ftell(file.get());

    // Without this, the records would be read from what the check of the file left in the buffer
    REQUIRE(setvbuf(file.get(), nullptr, _IONBF, 0) == 0);

    Reader reader;
    Info info;
    REQUIRE(reader.open(file.get(), info) == Reader::OpenResult::ok);

    Reader::NextResult last_result;

    SECTION("in the middle of a record") {
        REQUIRE(ftruncate(fileno(file.get()), file_size - 200) == 0);
        const auto records = read_records(reader, last_result);
        CHECK(last_result == Reader::NextResult::error);
        CHECK(records.size() < test_records.size());
    }

    SECTION("right before the record that closes the backup") {
        // The checksum and the closing record take 8 bytes
        REQUIRE(ftruncate(fileno(file.get()), file_size - 8) == 0);
        const auto records = read_records(reader, last_result);
        CHECK(last_result == Reader::NextResult::error);
        CHECK(records == test_records);
    }
}

TEST_CASE("settings_backup: damaged backups", "[settings_backup]") {
    const auto file = write_backup(test_records);
    fseek(file.get(), 0, SEEK_END);
    const long file_size = ftell(file.get());

    Reader reader;
    Info info;

    SECTION("a flipped bit anywhere behind the format version") {
        for (long offset = 10; offset < file_size; offset += 37) {
            fseek(file.get(), offset, SEEK_SET);
            const int original = fgetc(file.get());
            fseek(file.get(), offset, SEEK_SET);
            fputc(original ^ 0x10, file.get());

            CHECK(reader.open(file.get(), info) == Reader::OpenResult::corrupted);

            fseek(file.get(), offset, SEEK_SET);
            fputc(original, file.get());
        }
        CHECK(reader.open(file.get(), info) == Reader::OpenResult::ok);
    }

    SECTION("a cut off file") {
        std::vector<char> content(file_size);
        fseek(file.get(), 0, SEEK_SET);
        REQUIRE(fread(content.data(), 1, content.size(), file.get()) == content.size());

        FilePtr cut_file(tmpfile());
        fwrite(content.data(), 1, content.size() - 20, cut_file.get());
        CHECK(reader.open(cut_file.get(), info) == Reader::OpenResult::corrupted);
    }
}
