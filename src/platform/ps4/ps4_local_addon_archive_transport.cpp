#include "ps4_local_addon_archive_transport.hpp"
#include "../../game/addon_package_archive.hpp"

#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <algorithm>
#include <utility>

namespace sandbox { namespace platform {
namespace {
void set_error(std::string* error, const char* message) {
    if (error) *error = message;
}
bool safe_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") return false;
    for (unsigned char c : value)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    return true;
}
}

Ps4LocalAddonArchiveTransport::Ps4LocalAddonArchiveTransport(std::string package_root)
    : root_(std::move(package_root)) {
    while (root_.size() > 1 && root_.back() == '/') root_.pop_back();
}

bool Ps4LocalAddonArchiveTransport::list_archives(
    std::vector<std::pair<std::string, std::string>>& packages,
    std::string* error) const {
    if (error) error->clear();
    packages.clear();
    if (root_.empty() || root_[0] != '/') {
        set_error(error, "invalid local addon package directory");
        return false;
    }
    if (::mkdir(root_.c_str(), 0700) != 0 && errno != EEXIST) {
        set_error(error, "could not create local addon package directory");
        return false;
    }
    const int root_fd = ::open(root_.c_str(), O_RDONLY
#ifdef O_DIRECTORY
                                | O_DIRECTORY
#endif
#ifdef O_NOFOLLOW
                                | O_NOFOLLOW
#endif
    );
    if (root_fd < 0) {
        set_error(error, "local addon package directory is unavailable or unsafe");
        return false;
    }
    const int scan_fd = ::dup(root_fd);
    if (scan_fd < 0) {
        ::close(root_fd);
        set_error(error, "could not scan local addon package directory");
        return false;
    }
    DIR* directory = ::fdopendir(scan_fd);
    if (!directory) {
        ::close(scan_fd);
        ::close(root_fd);
        set_error(error, "could not scan local addon package directory");
        return false;
    }
    struct dirent* entry = nullptr;
    int scan_error = 0;
    while (true) {
        errno = 0;
        entry = ::readdir(directory);
        if (!entry) { scan_error = errno; break; }
        const std::string filename(entry->d_name);
        const std::string suffix = ".sbox";
        if (filename.size() <= suffix.size() ||
            filename.compare(filename.size() - suffix.size(), suffix.size(), suffix) != 0)
            continue;
        const std::string stem = filename.substr(0, filename.size() - suffix.size());
        const std::size_t separator = stem.rfind('-');
        if (separator == std::string::npos || separator == 0 ||
            separator + 1 >= stem.size()) continue;
        const std::string addon_id = stem.substr(0, separator);
        const std::string version = stem.substr(separator + 1);
        if (!safe_component(addon_id) || !safe_component(version)) continue;
        struct stat info {};
        if (::fstatat(root_fd, filename.c_str(), &info, AT_SYMLINK_NOFOLLOW) != 0 ||
            !S_ISREG(info.st_mode) || info.st_size <= 0 ||
            static_cast<unsigned long long>(info.st_size) > game::kAddonMaxArchiveBytes)
            continue;
        if (packages.size() >= 128) {
            ::closedir(directory);
            ::close(root_fd);
            packages.clear();
            set_error(error, "local addon package directory exceeds 128 entries");
            return false;
        }
        packages.push_back(std::make_pair(addon_id, version));
    }
    ::closedir(directory);
    ::close(root_fd);
    if (scan_error != 0) {
        packages.clear();
        set_error(error, "error while scanning local addon package directory");
        return false;
    }
    std::sort(packages.begin(), packages.end());
    return true;
}

bool Ps4LocalAddonArchiveTransport::fetch_archive(
    const std::string& addon_id, const std::string& version,
    std::size_t max_response_bytes, std::string& archive_bytes,
    std::string* error) {
    if (error) error->clear();
    archive_bytes.clear();
    if (root_.empty() || root_[0] != '/' || !safe_component(addon_id) ||
        !safe_component(version) || max_response_bytes == 0) {
        set_error(error, "invalid local addon package request");
        return false;
    }
    if (::mkdir(root_.c_str(), 0700) != 0 && errno != EEXIST) {
        set_error(error, "could not create local addon package directory");
        return false;
    }
    const int root_fd = ::open(root_.c_str(), O_RDONLY
#ifdef O_DIRECTORY
                                | O_DIRECTORY
#endif
#ifdef O_NOFOLLOW
                                | O_NOFOLLOW
#endif
    );
    if (root_fd < 0) {
        set_error(error, "local addon package directory is unavailable or unsafe");
        return false;
    }
    const std::string filename = addon_id + "-" + version + ".sbox";
    const int fd = ::openat(root_fd, filename.c_str(), O_RDONLY
#ifdef O_NOFOLLOW
                            | O_NOFOLLOW
#endif
    );
    const int file_open_error = fd < 0 ? errno : 0;
    const int root_close_result = ::close(root_fd);
    if (fd < 0 || root_close_result != 0) {
        if (fd >= 0) ::close(fd);
        set_error(error, file_open_error == ENOENT ? "local addon package file was not found"
                                                   : "could not open local addon package");
        return false;
    }
    struct stat info {};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size <= 0 ||
        static_cast<unsigned long long>(info.st_size) > max_response_bytes) {
        ::close(fd);
        set_error(error, "local addon package is not a regular file or exceeds the size limit");
        return false;
    }
    std::string bytes(static_cast<std::size_t>(info.st_size), '\0');
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const ssize_t count = ::read(fd, &bytes[0] + offset, bytes.size() - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            ::close(fd);
            set_error(error, "local addon package read was incomplete");
            return false;
        }
        offset += static_cast<std::size_t>(count);
    }
    ::close(fd);
    archive_bytes = std::move(bytes);
    return true;
}

} } // namespace sandbox::platform
