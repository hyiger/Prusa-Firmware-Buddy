/// @file
#pragma once

#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string_view>

#include <buddy/filename_defs.hpp>

/// History of the prints, kept as a text file on the USB drive the prints were started from.
///
/// The file has one line per print with tab-separated fields, so that it opens in a spreadsheet.
/// Prints are only ever appended.
namespace print_history {

inline constexpr const char *file_path = "/usb/print_history.tsv";

struct Record {
    /// Local time the print ended at, "YYYY-MM-DD HH:MM". "-" if the printer did not know the time.
    std::array<char, sizeof("YYYY-MM-DD HH:MM")> end_time = { '-', '\0' };

    /// Time spent printing, without the pauses [s]
    uint32_t duration_s = 0;

    /// Length of the filament extruded by all tools together [mm]
    uint32_t filament_mm = 0;

    /// Whether the print got to its end (as opposed to being stopped)
    bool finished = false;

    /// Path of the printed file, the short file name variant
    std::array<char, filename_defs::path_buffer_size> path = {};

    /// Long name of the printed file, without the path
    std::array<char, filename_defs::filename_buffer_size> name = {};
};

/// Longest line a record can make, including the newline and the terminating zero
inline constexpr size_t max_line_size = sizeof(Record::end_time) + 2 * sizeof("4294967295") + sizeof("F") + sizeof(Record::path) + sizeof(Record::name) + 2;

/// Writes \p record as a line of the history file (newline included) into \p buffer.
/// \returns length of the line, 0 if it did not fit
size_t format_line(const Record &record, std::span<char> buffer);

/// Reads a line of the history file (with or without the newline) into \p record.
/// \returns false if the line is not a record
bool parse_line(std::string_view line, Record &record);

/// Appends \p record to \p file. A file that is empty gets the header line first.
/// \returns whether everything was written
bool append(FILE *file, const Record &record);

/// Appends \p record to the history file on the USB drive.
/// Blocks on the drive, not to be called from the Marlin task.
/// \returns whether the record was written
bool append(const Record &record);

/// Finds the last records of \p file.
/// \param offsets filled with the file offsets of the records, the newest one first
/// \returns number of the records found
size_t find_last_records(FILE *file, std::span<uint32_t> offsets);

/// Reads the record at \p offset of \p file.
/// \returns false if there is no record
bool read_record(FILE *file, uint32_t offset, Record &record);

/// Hands a finished print over to be appended to the history file in the background.
/// A print handed over while the previous one is still being written is dropped.
/// To be called from the Marlin task.
void store_async(const Record &record);

} // namespace print_history
