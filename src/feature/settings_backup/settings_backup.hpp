/// @file
#pragma once

#include <cstdint>
#include <optional>

#include "settings_backup_file.hpp"

/// Backup of the printer settings (the config store) in a file on the USB drive.
///
/// Everything is backed up but the statistics, the state of the printer (such as the loaded filament)
/// and the items of the store that are handled in a way of their own.
/// The backup only fits the printer model and the meaning of the settings it was made with.
namespace settings_backup {

inline constexpr const char *file_path = "/usb/settings_backup.bin";

enum class CheckResult {
    ok,

    /// There is no backup on the USB drive
    missing,

    /// The file is not a backup or it is damaged
    invalid,

    /// The backup is of another printer model
    other_printer,

    /// The backup was made by a firmware whose settings mean something else
    other_firmware,

    /// The backup is of another printer of this model, or does not tell which printer it is of.
    /// It can be restored, but it brings the calibrations and the network identity of that printer.
    other_unit,
};

/// Writes the settings to the backup file.
/// \returns whether the backup has been written
bool backup();

/// Checks whether the backup file can be restored.
/// \param info filled with what the backup is of, unless it is missing or invalid
CheckResult check(Info &info);

/// Replaces the settings with the ones from the backup file. Settings that are not in the backup go to their defaults.
/// The backup has to pass \p check first, as ok or as other_unit. The printer is to be restarted afterwards.
/// \returns number of the settings in the backup that this firmware does not have, which were skipped.
/// Nothing if the backup could not be read to its end: the settings read until then are restored,
/// and no setting has been put to its default.
std::optional<uint16_t> restore();

} // namespace settings_backup
