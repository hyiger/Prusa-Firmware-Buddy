/// @file
#pragma once

#include <array>
#include <cstddef>
#include <span>

/// Installing a firmware file (.bbf) that is on the USB drive, without having to take the drive out
/// or to confirm anything in the bootloader. The file can get on the drive over the network, too.
namespace firmware_install {

/// The bootloader takes the file by its short name in the root of the drive
using ShortFilename = std::array<char, 13>;

inline constexpr const char *directory = "/usb/";

/// Finds the firmware files in the root of the USB drive.
/// \returns number of the files found, at most \p files.size()
size_t find_files(std::span<ShortFilename> files);

/// Writes the version of the firmware in the file into \p buffer, e.g. "8.0.3-rc1+1234".
/// \returns false if the file could not be read
bool format_version(const ShortFilename &file, std::span<char> buffer);

/// Restarts the printer, for the bootloader to install the firmware from \p file
[[noreturn]] void install(const ShortFilename &file);

/// To be called when a firmware file has been put on the USB drive at \p path. Can be called from any task.
/// A file outside the root of the drive is ignored, as it cannot be installed from there.
void notify_file_uploaded(const char *path);

/// \returns whether a firmware file has been put on the USB drive since the last call
bool consume_file_uploaded();

} // namespace firmware_install
