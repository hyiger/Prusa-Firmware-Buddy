#include "print_history.hpp"

#include <charconv>
#include <cstring>
#include <optional>

namespace print_history {

namespace {

    constexpr const char *header_line = "# end\tprinting [s]\tfilament [mm]\tresult\tfile\tname\n";

    constexpr char result_finished = 'F';
    constexpr char result_stopped = 'S';

    /// Cuts the field up to the next tab off the front of \p line
    std::string_view pop_field(std::string_view &line) {
        const auto tab_pos = line.find('\t');
        const auto field = line.substr(0, tab_pos);
        line.remove_prefix(tab_pos == line.npos ? line.size() : tab_pos + 1);
        return field;
    }

    std::optional<uint32_t> parse_number(std::string_view field) {
        uint32_t result;
        const auto [end, error] = std::from_chars(field.data(), field.data() + field.size(), result);
        if (error != std::errc {} || end != field.data() + field.size()) {
            return std::nullopt;
        }
        return result;
    }

    template <size_t size>
    bool parse_string(std::string_view field, std::array<char, size> &target) {
        if (field.empty() || field.size() >= size) {
            return false;
        }
        memcpy(target.data(), field.data(), field.size());
        target[field.size()] = '\0';
        return true;
    }

    /// Whether a line that starts with \p first_char can be a record
    bool starts_record(char first_char) {
        return first_char != '\0' && first_char != '\n' && first_char != '\r' && first_char != '#';
    }

} // namespace

size_t format_line(const Record &record, std::span<char> buffer) {
    const int prefix_length = snprintf(buffer.data(), buffer.size(), "%s\t%lu\t%lu\t%c\t",
        record.end_time.data(),
        static_cast<unsigned long>(record.duration_s),
        static_cast<unsigned long>(record.filament_mm),
        record.finished ? result_finished : result_stopped);
    if (prefix_length <= 0) {
        return 0;
    }
    size_t length = prefix_length;

    // Appends the string with \p terminator behind it. The string must not contain anything that separates the fields or the lines.
    const auto append_field = [&](const char *str, char terminator) {
        for (; *str; str++) {
            if (length < buffer.size()) {
                buffer[length] = (static_cast<unsigned char>(*str) < ' ') ? ' ' : *str;
            }
            length++;
        }
        if (length < buffer.size()) {
            buffer[length] = terminator;
        }
        length++;
    };
    append_field(record.path.data(), '\t');
    append_field(record.name.data(), '\n');

    if (length >= buffer.size()) {
        return 0;
    }
    buffer[length] = '\0';
    return length;
}

bool parse_line(std::string_view line, Record &record) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.remove_suffix(1);
    }
    if (line.empty() || !starts_record(line.front())) {
        return false;
    }

    if (!parse_string(pop_field(line), record.end_time)) {
        return false;
    }

    const auto duration_s = parse_number(pop_field(line));
    const auto filament_mm = parse_number(pop_field(line));
    if (!duration_s || !filament_mm) {
        return false;
    }
    record.duration_s = *duration_s;
    record.filament_mm = *filament_mm;

    const auto result = pop_field(line);
    if (result.size() != 1 || (result[0] != result_finished && result[0] != result_stopped)) {
        return false;
    }
    record.finished = (result[0] == result_finished);

    return parse_string(pop_field(line), record.path) && parse_string(line, record.name);
}

bool append(FILE *file, const Record &record) {
    std::array<char, max_line_size> line;
    const size_t length = format_line(record, line);
    if (length == 0) {
        return false;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        return false;
    }
    if (ftell(file) == 0 && fputs(header_line, file) < 0) {
        return false;
    }

    return fwrite(line.data(), 1, length, file) == length;
}

bool append(const Record &record) {
    FILE *file = fopen(file_path, "a");
    if (!file) {
        return false;
    }

    const bool appended = append(file, record);
    return (fclose(file) == 0) && appended;
}

size_t find_last_records(FILE *file, std::span<uint32_t> offsets) {
    if (fseek(file, 0, SEEK_END) != 0) {
        return 0;
    }
    const long file_size = ftell(file);
    if (file_size <= 0) {
        return 0;
    }

    size_t found = 0;

    // The file is walked from its end. A line starts after each newline and at the start of the file.
    std::array<char, 128> chunk;
    long chunk_start = file_size;
    char next_char = '\0'; // The character behind the one being looked at

    while (chunk_start > 0 && found < offsets.size()) {
        const size_t chunk_size = std::min<long>(chunk_start, chunk.size());
        chunk_start -= chunk_size;
        if (fseek(file, chunk_start, SEEK_SET) != 0 || fread(chunk.data(), 1, chunk_size, file) != chunk_size) {
            return found;
        }

        for (size_t i = chunk_size; i-- > 0 && found < offsets.size();) {
            if (chunk[i] == '\n' && starts_record(next_char)) {
                offsets[found++] = chunk_start + i + 1;
            }
            next_char = chunk[i];
        }
    }

    if (chunk_start == 0 && found < offsets.size() && starts_record(next_char)) {
        offsets[found++] = 0;
    }

    return found;
}

bool read_record(FILE *file, uint32_t offset, Record &record) {
    std::array<char, max_line_size> line;
    if (fseek(file, offset, SEEK_SET) != 0 || !fgets(line.data(), line.size(), file)) {
        return false;
    }
    return parse_line(line.data(), record);
}

} // namespace print_history
