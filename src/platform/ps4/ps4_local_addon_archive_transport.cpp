#include "ps4_local_addon_archive_transport.hpp"

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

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
