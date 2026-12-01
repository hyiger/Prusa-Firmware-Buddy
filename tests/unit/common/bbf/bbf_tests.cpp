#include <catch2/catch_test_macros.hpp>

#include <bbf.hpp>

#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {

using FilePtr = std::unique_ptr<FILE, decltype([](FILE *file) { fclose(file); })>;

/// The start of a BBF the way utils/pack_fw.py writes it: signature and digest, firmware size, version
FilePtr make_bbf(const std::vector<uint8_t> &version_bytes) {
    FilePtr file(tmpfile());
    std::vector<uint8_t> data(96, 0xAA);
    data.insert(data.end(), { 0x10, 0x00, 0x00, 0x00 });
    data.insert(data.end(), version_bytes.begin(), version_bytes.end());
    fwrite(data.data(), 1, data.size(), file.get());
    return file;
}

} // namespace

TEST_CASE("bbf: firmware version of a final release", "[bbf]") {
    const auto file = make_bbf({ 8, 0, 3, 0x2C, 0x01, 0, 0, 0, 0, 0 });

    buddy::bbf::FirmwareVersion version;
    REQUIRE(buddy::bbf::read_firmware_version(file.get(), version));
    CHECK(version.major == 8);
    CHECK(version.minor == 0);
    CHECK(version.patch == 3);
    CHECK(version.build_number == 300);
    CHECK(std::string(version.prerelease.data()) == "");
}

TEST_CASE("bbf: firmware version of a prerelease", "[bbf]") {
    // A prerelease that takes all five characters has no terminating zero in the file
    const auto file = make_bbf({ 6, 10, 1, 0xFF, 0xFF, 'a', 'l', 'p', 'h', 'a' });

    buddy::bbf::FirmwareVersion version;
    REQUIRE(buddy::bbf::read_firmware_version(file.get(), version));
    CHECK(version.minor == 10);
    CHECK(version.build_number == 65535);
    CHECK(std::string(version.prerelease.data()) == "alpha");
}

TEST_CASE("bbf: a file too short to have a version", "[bbf]") {
    const auto file = make_bbf({ 8, 0, 3 });

    buddy::bbf::FirmwareVersion version;
    CHECK_FALSE(buddy::bbf::read_firmware_version(file.get(), version));
}
