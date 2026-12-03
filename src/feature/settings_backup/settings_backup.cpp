#include "settings_backup.hpp"

#include <bitset>
#include <cstring>

#include <common/otp.hpp>
#include <common/visit_all_struct_fields.hpp>
#include <config_store/store_definition.hpp>
#include <config_store/store_instance.hpp>
#include <option/has_e2ee_support.h>
#include <unique_file_ptr.hpp>
#include <utils/byte_utils.hpp>
#include <version/version.hpp>

namespace settings_backup {

namespace {

    using config_store_ns::CurrentStore;
    using config_store_ns::ItemFlag;

    /// Items that are neither backed up nor restored: what the printer counts and what it holds
    /// right now are not settings, and a backup would bring back how they were when it was made
    constexpr journal::ItemFlags excluded_flags = ItemFlag::special | ItemFlag::stats | ItemFlag::printer_state
#if HAS_E2EE_SUPPORT()
        | ItemFlag::security
#endif
        ;

    /// Array items hold \p item_count values, each with an identifier of its own
    template <typename Item>
    concept ArrayItem = requires { Item::item_count; };

    /// Number of the values in the store, counting each value of an array
    constexpr size_t value_count = [] {
        size_t result = 0;
        CurrentStore store {};
        visit_all_struct_fields(store, [&]<typename Item>(Item &) {
            if constexpr (ArrayItem<Item>) {
                result += Item::item_count;
            } else {
                result++;
            }
        });
        return result;
    }();

    Info current_info() {
        Info info {
            .printer_type = PRINTER_TYPE,
            .printer_version = PRINTER_VERSION,
            .printer_subversion = PRINTER_SUBVERSION,
            .config_version = config_store().config_version.get(),
        };
        strlcpy(info.firmware_version.data(), version::project_version_full, info.firmware_version.size());

        static_assert(sizeof(serial_nr_t) <= sizeof(info.serial_number));
        if (serial_nr_t serial_number; otp_get_serial_nr(serial_number) > 0) {
            strlcpy(info.serial_number.data(), serial_number.data(), info.serial_number.size());
        }
        return info;
    }

    /// Sets the value with the identifier \p id to \p data, if the store has such a value of that size.
    /// \param seen the value that was set is marked there, by its order in the store
    /// \returns whether the value was set
    bool restore_value(uint16_t id, std::span<const std::byte> data, std::bitset<value_count> &seen) {
        bool restored = false;
        size_t index = 0;

        visit_all_struct_fields(config_store(), [&]<typename Item>(Item &item) {
            const bool is_restorable = !(Item::flags & excluded_flags) && data.size() == sizeof(typename Item::value_type);

            if constexpr (ArrayItem<Item>) {
                for (uint8_t i = 0; i < Item::item_count; i++) {
                    if (Item::hashed_id_at(i) == id && is_restorable) {
                        typename Item::value_type value;
                        memcpy(&value, data.data(), sizeof(value));
                        item.set(i, value);
                        seen.set(index + i);
                        restored = true;
                    }
                }
                index += Item::item_count;

            } else {
                if (Item::hashed_id == id && is_restorable) {
                    typename Item::value_type value;
                    memcpy(&value, data.data(), sizeof(value));
                    item.set(value);
                    seen.set(index);
                    restored = true;
                }
                index++;
            }
        });

        return restored;
    }

} // namespace

bool backup() {
    unique_file_ptr file(fopen(file_path, "wb"));
    if (!file) {
        return false;
    }

    Writer writer(file.get());
    writer.begin(current_info());

    // Values at their defaults are left out, the same way the store itself does not keep them
    visit_all_struct_fields(config_store(), [&]<typename Item>(Item &item) {
        if (Item::flags & excluded_flags) {
            return;
        }

        if constexpr (ArrayItem<Item>) {
            for (uint8_t i = 0; i < Item::item_count; i++) {
                const auto value = item.get(i);
                if (value != Item::get_default_val(i)) {
                    writer.write_record(Item::hashed_id_at(i), trivial_as_bytes(value));
                }
            }

        } else {
            const auto value = item.get();
            if (value != Item::default_val) {
                writer.write_record(Item::hashed_id, trivial_as_bytes(value));
            }
        }
    });

    const bool written = writer.finish();
    return (fclose(file.release()) == 0) && written;
}

CheckResult check(Info &info) {
    unique_file_ptr file(fopen(file_path, "rb"));
    if (!file) {
        return CheckResult::missing;
    }

    Reader reader;
    if (reader.open(file.get(), info) != Reader::OpenResult::ok) {
        return CheckResult::invalid;
    }

    const Info current = current_info();
    if (info.printer_type != current.printer_type || info.printer_version != current.printer_version || info.printer_subversion != current.printer_subversion) {
        return CheckResult::other_printer;
    }
    if (info.config_version != current.config_version) {
        return CheckResult::other_firmware;
    }
    if (info.serial_number[0] == '\0' || strcmp(info.serial_number.data(), current.serial_number.data()) != 0) {
        return CheckResult::other_unit;
    }

    return CheckResult::ok;
}

std::optional<uint16_t> restore() {
    unique_file_ptr file(fopen(file_path, "rb"));
    Reader reader;
    Info info;
    if (!file || reader.open(file.get(), info) != Reader::OpenResult::ok) {
        return std::nullopt;
    }

    uint16_t skipped = 0;
    std::bitset<value_count> seen;

    std::array<std::byte, max_record_size> data;
    uint16_t id;
    size_t size;
    while (true) {
        const auto result = reader.next_record(id, data, size);
        if (result == Reader::NextResult::end) {
            break;
        }
        if (result == Reader::NextResult::error) {
            // The drive stopped giving the file. Without the rest of the backup,
            // there is no telling which of the settings that were not seen are to be at their defaults.
            return std::nullopt;
        }

        if (!restore_value(id, std::span(data).first(size), seen)) {
            skipped++;
        }
    }

    // What is not in the backup was at its default when the backup was made
    size_t index = 0;
    visit_all_struct_fields(config_store(), [&]<typename Item>(Item &item) {
        const bool is_restorable = !(Item::flags & excluded_flags);

        if constexpr (ArrayItem<Item>) {
            for (uint8_t i = 0; i < Item::item_count; i++) {
                if (is_restorable && !seen.test(index + i)) {
                    item.set_to_default(i);
                }
            }
            index += Item::item_count;

        } else {
            if (is_restorable && !seen.test(index)) {
                item.set_to_default();
            }
            index++;
        }
    });

    return skipped;
}

} // namespace settings_backup
