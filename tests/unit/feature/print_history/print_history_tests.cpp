#include <catch2/catch_test_macros.hpp>

#include <feature/print_history/print_history.hpp>

#include <cstring>
#include <memory>
#include <string>

using namespace print_history;

namespace {

Record make_record(int index, bool finished = true) {
    Record record;
    snprintf(record.end_time.data(), record.end_time.size(), "2026-12-%02d 14:05", index % 28 + 1);
    record.duration_s = 3600 + index;
    record.filament_mm = 1000 * index;
    record.finished = finished;
    snprintf(record.path.data(), record.path.size(), "/usb/DIR/FILE%d~1.BGC", index);
    snprintf(record.name.data(), record.name.size(), "A long file name %d.bgcode", index);
    return record;
}

void check_equal(const Record &a, const Record &b) {
    CHECK(std::string(a.end_time.data()) == b.end_time.data());
    CHECK(a.duration_s == b.duration_s);
    CHECK(a.filament_mm == b.filament_mm);
    CHECK(a.finished == b.finished);
    CHECK(std::string(a.path.data()) == b.path.data());
    CHECK(std::string(a.name.data()) == b.name.data());
}

using FilePtr = std::unique_ptr<FILE, decltype([](FILE *file) { fclose(file); })>;

} // namespace

TEST_CASE("print_history: a record survives formatting and parsing", "[print_history]") {
    std::array<char, max_line_size> line;

    for (const bool finished : { true, false }) {
        const Record record = make_record(7, finished);
        const size_t length = format_line(record, line);
        REQUIRE(length > 0);
        CHECK(line[length - 1] == '\n');
        CHECK(strlen(line.data()) == length);

        Record parsed;
        REQUIRE(parse_line(line.data(), parsed));
        check_equal(parsed, record);
    }
}

TEST_CASE("print_history: the longest record fits a line", "[print_history]") {
    Record record;
    strcpy(record.end_time.data(), "2026-12-01 14:05");
    record.duration_s = UINT32_MAX;
    record.filament_mm = UINT32_MAX;
    memset(record.path.data(), 'p', record.path.size() - 1);
    memset(record.name.data(), 'n', record.name.size() - 1);

    std::array<char, max_line_size> line;
    REQUIRE(format_line(record, line) > 0);

    Record parsed;
    REQUIRE(parse_line(line.data(), parsed));
    check_equal(parsed, record);
}

TEST_CASE("print_history: separators inside a name do not break the line", "[print_history]") {
    Record record = make_record(1);
    strcpy(record.name.data(), "tab\tand\nnewline.gcode");

    std::array<char, max_line_size> line;
    REQUIRE(format_line(record, line) > 0);

    Record parsed;
    REQUIRE(parse_line(line.data(), parsed));
    CHECK(std::string(parsed.name.data()) == "tab and newline.gcode");
    CHECK(std::string(parsed.path.data()) == record.path.data());
}

TEST_CASE("print_history: lines that are not records are refused", "[print_history]") {
    Record record;
    CHECK_FALSE(parse_line("", record));
    CHECK_FALSE(parse_line("\n", record));
    CHECK_FALSE(parse_line("# end\tprinting [s]\tfilament [mm]\tresult\tfile\tname\n", record));
    CHECK_FALSE(parse_line("2026-12-01 14:05\t12\t34\tF\t/usb/A.GCO\n", record));
    CHECK_FALSE(parse_line("2026-12-01 14:05\t12\t34\tX\t/usb/A.GCO\ta.gcode\n", record));
    CHECK_FALSE(parse_line("2026-12-01 14:05\ttwelve\t34\tF\t/usb/A.GCO\ta.gcode\n", record));
    CHECK(parse_line("2026-12-01 14:05\t12\t34\tF\t/usb/A.GCO\ta.gcode\r\n", record));
    CHECK(parse_line("-\t12\t34\tS\t/usb/A.GCO\ta.gcode", record));
}

TEST_CASE("print_history: last records of a file", "[print_history]") {
    FilePtr file(tmpfile());
    REQUIRE(file);

    std::array<uint32_t, 4> offsets;
    Record record;

    SECTION("empty file") {
        CHECK(find_last_records(file.get(), offsets) == 0);
    }

    SECTION("fewer records than asked for") {
        REQUIRE(append(file.get(), make_record(1)));
        REQUIRE(append(file.get(), make_record(2, false)));

        REQUIRE(find_last_records(file.get(), offsets) == 2);
        REQUIRE(read_record(file.get(), offsets[0], record));
        check_equal(record, make_record(2, false));
        REQUIRE(read_record(file.get(), offsets[1], record));
        check_equal(record, make_record(1));
    }

    SECTION("more records than asked for") {
        for (int i = 1; i <= 50; i++) {
            REQUIRE(append(file.get(), make_record(i)));
        }

        REQUIRE(find_last_records(file.get(), offsets) == offsets.size());
        for (size_t i = 0; i < offsets.size(); i++) {
            REQUIRE(read_record(file.get(), offsets[i], record));
            check_equal(record, make_record(50 - i));
        }
    }

    SECTION("a file without the header and without the last newline") {
        fputs("2026-12-01 14:05\t12\t34\tF\t/usb/A.GCO\ta.gcode\n\n# note\n-\t56\t78\tS\t/usb/B.GCO\tb.gcode", file.get());

        REQUIRE(find_last_records(file.get(), offsets) == 2);
        REQUIRE(read_record(file.get(), offsets[0], record));
        CHECK(std::string(record.name.data()) == "b.gcode");
        REQUIRE(read_record(file.get(), offsets[1], record));
        CHECK(std::string(record.name.data()) == "a.gcode");
    }
}
