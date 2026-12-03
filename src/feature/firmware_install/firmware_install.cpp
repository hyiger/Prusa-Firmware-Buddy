#include "firmware_install.hpp"

#include <atomic>
#include <cstring>

#include <bbf.hpp>
#include <common/sys.hpp>
#include <data_exchange.hpp>
#include <directory.hpp>
#include <filename_type.hpp>
#include <unique_file_ptr.hpp>
#include <utils/string_builder.hpp>

namespace firmware_install {

namespace {
    std::atomic<bool> file_uploaded = false;
} // namespace

size_t find_files(std::span<ShortFilename> files) {
    size_t count = 0;

    Directory dir(directory);
    if (!dir) {
        return 0;
    }

    while (count < files.size()) {
        const struct dirent *entry = dir.read();
        if (!entry) {
            break;
        }

        // A short name can come out longer than 8.3 for exotic characters. The bootloader could not be told such a name.
        if (entry->d_type != DT_REG || !filename_is_firmware(entry->d_name) || strlen(entry->d_name) >= files[count].size()) {
            continue;
        }

        strlcpy(files[count].data(), entry->d_name, files[count].size());
        count++;
    }

    return count;
}

bool format_version(const ShortFilename &file, std::span<char> buffer) {
    ArrayStringBuilder<sizeof("/usb/") + sizeof(ShortFilename)> path;
    path.append_string(directory);
    path.append_string(file.data());

    unique_file_ptr bbf(fopen(path.str(), "rb"));
    buddy::bbf::FirmwareVersion version;
    if (!bbf || !buddy::bbf::read_firmware_version(bbf.get(), version)) {
        return false;
    }

    StringBuilder builder(buffer);
    builder.append_printf("%u.%u.%u", version.major, version.minor, version.patch);
    if (version.prerelease[0] != '\0') {
        builder.append_printf("-%s", version.prerelease.data());
    }
    builder.append_printf("+%u", version.build_number);
    return builder.is_ok();
}

void install(const ShortFilename &file) {
    data_exchange::set_reflash_bbf_sfn(file.data());
    sys_reset();
}

void notify_file_uploaded(const char *path) {
    const size_t directory_length = strlen(directory);
    if (strncmp(path, directory, directory_length) == 0 && !strchr(path + directory_length, '/')) {
        file_uploaded = true;
    }
}

bool consume_file_uploaded() {
    return file_uploaded.exchange(false);
}

} // namespace firmware_install
