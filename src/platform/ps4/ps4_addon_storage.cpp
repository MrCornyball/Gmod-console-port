#include "ps4_addon_storage.hpp"

#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <utility>

namespace sandbox { namespace platform {
namespace {
bool valid_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") return false;
    for (unsigned char c : value)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    return true;
}

bool valid_relative_path(const std::string& path) {
    if (path.empty() || path[0] == '/' || path.size() > 1024) return false;
    std::size_t start = 0;
    while (start < path.size()) {
        const std::size_t slash = path.find('/', start);
        const std::size_t end = slash == std::string::npos ? path.size() : slash;
        if (!valid_component(path.substr(start, end - start))) return false;
        if (slash == std::string::npos) return true;
        start = slash + 1;
    }
    return false;
}

bool ensure_directory(const std::string& path) {
    struct stat st {};
    if (::lstat(path.c_str(), &st) == 0)
        return S_ISDIR(st.st_mode) && !S_ISLNK(st.st_mode);
    if (errno != ENOENT || ::mkdir(path.c_str(), 0700) != 0) return false;
    return ::lstat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode) &&
           !S_ISLNK(st.st_mode);
}

bool write_all(int fd, const std::string& bytes) {
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const ssize_t n = ::write(fd, bytes.data() + offset, bytes.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        offset += static_cast<std::size_t>(n);
    }
    return true;
}

bool remove_tree(const std::string& path) {
    struct stat st {};
    if (::lstat(path.c_str(), &st) != 0) return errno == ENOENT;
    if (S_ISLNK(st.st_mode)) return ::unlink(path.c_str()) == 0;
    if (S_ISDIR(st.st_mode)) {
        DIR* dir = ::opendir(path.c_str());
        if (!dir) return false;
        bool ok = true;
        while (dirent* entry = ::readdir(dir)) {
            const std::string name(entry->d_name);
            if (name == "." || name == "..") continue;
            if (!remove_tree(path + "/" + name)) ok = false;
        }
        ::closedir(dir);
        if (!ok || ::rmdir(path.c_str()) != 0) return false;
        return true;
    }
    return ::unlink(path.c_str()) == 0;
}

bool sync_directory(const std::string& path) {
    const int fd = ::open(path.c_str(), O_RDONLY
#ifdef O_DIRECTORY
                          | O_DIRECTORY
#endif
    );
    if (fd < 0) return false;
    const bool ok = ::fsync(fd) == 0;
    ::close(fd);
    return ok;
}

bool recover_interrupted_transaction(const std::string& root,
                                     const std::string& staging,
                                     const std::string& destination,
                                     const std::string& backup) {
    struct stat staging_info {}, destination_info {}, backup_info {};
    const bool has_staging = ::lstat(staging.c_str(), &staging_info) == 0;
    if (!has_staging && errno != ENOENT) return false;
    const bool has_destination = ::lstat(destination.c_str(), &destination_info) == 0;
    if (!has_destination && errno != ENOENT) return false;
    const bool has_backup = ::lstat(backup.c_str(), &backup_info) == 0;
    if (!has_backup && errno != ENOENT) return false;

    if ((has_staging && (!S_ISDIR(staging_info.st_mode) || S_ISLNK(staging_info.st_mode))) ||
        (has_destination && (!S_ISDIR(destination_info.st_mode) || S_ISLNK(destination_info.st_mode))) ||
        (has_backup && (!S_ISDIR(backup_info.st_mode) || S_ISLNK(backup_info.st_mode))))
        return false;

    // If the old directory was moved aside but the new one was not committed,
    // restore the old version. If both exist, the new rename completed; keep it.
    if (has_backup && !has_destination) {
        if (::rename(backup.c_str(), destination.c_str()) != 0) return false;
    } else if (has_backup) {
        if (!remove_tree(backup)) return false;
    }
    if (has_staging && !remove_tree(staging)) return false;
    return sync_directory(root);
}
} // namespace

Ps4AddonStorageTransaction::Ps4AddonStorageTransaction(std::string root)
    : root_(std::move(root)) {
    while (root_.size() > 1 && root_.back() == '/') root_.pop_back();
}

Ps4AddonStorageTransaction::~Ps4AddonStorageTransaction() {
    if (active_) rollback();
}

bool Ps4AddonStorageTransaction::begin(const std::string& addon_id,
                                       const std::string& version) {
    if (active_ || !valid_component(addon_id) || !valid_component(version) ||
        root_.empty() || root_[0] != '/' || !ensure_directory(root_))
        return false;
    destination_ = root_ + "/" + addon_id;
    staging_ = root_ + "/." + addon_id + ".staging";
    backup_ = root_ + "/." + addon_id + ".backup";
    if (!recover_interrupted_transaction(root_, staging_, destination_, backup_))
        return false;
    struct stat st {};
    had_destination_ = false;
    if (::lstat(destination_.c_str(), &st) == 0) {
        if (!S_ISDIR(st.st_mode) || S_ISLNK(st.st_mode)) return false;
        had_destination_ = true;
    } else if (errno != ENOENT) return false;
    if (::mkdir(staging_.c_str(), 0700) != 0) return false;
    active_ = true;
    return true;
}

bool Ps4AddonStorageTransaction::write_file(const std::string& relative_path,
                                             const std::string& bytes) {
    if (!active_ || !valid_relative_path(relative_path) || bytes.empty())
        return false;
    int directory_fd = ::open(staging_.c_str(), O_RDONLY
#ifdef O_DIRECTORY
                              | O_DIRECTORY
#endif
#ifdef O_NOFOLLOW
                              | O_NOFOLLOW
#endif
    );
    if (directory_fd < 0) return false;

    std::size_t start = 0;
    for (;;) {
        const std::size_t slash = relative_path.find('/', start);
        const std::size_t end = slash == std::string::npos
            ? relative_path.size() : slash;
        const std::string component = relative_path.substr(start, end - start);
        if (slash == std::string::npos) {
            const int file_fd = ::openat(directory_fd, component.c_str(),
                                         O_WRONLY | O_CREAT | O_EXCL
#ifdef O_NOFOLLOW
                                         | O_NOFOLLOW
#endif
                                         , 0600);
            if (file_fd < 0) {
                ::close(directory_fd);
                return false;
            }
            const bool ok = write_all(file_fd, bytes) && ::fsync(file_fd) == 0;
            const int close_result = ::close(file_fd);
            ::close(directory_fd);
            if (!ok || close_result != 0) {
                // The file is only reachable inside the private staging tree.
                return false;
            }
            return true;
        }

        if (::mkdirat(directory_fd, component.c_str(), 0700) != 0 &&
            errno != EEXIST) {
            ::close(directory_fd);
            return false;
        }
        int next_fd = ::openat(directory_fd, component.c_str(), O_RDONLY
#ifdef O_DIRECTORY
                               | O_DIRECTORY
#endif
#ifdef O_NOFOLLOW
                               | O_NOFOLLOW
#endif
        );
        if (next_fd < 0) {
            ::close(directory_fd);
            return false;
        }
        ::close(directory_fd);
        directory_fd = next_fd;
        start = slash + 1;
    }
}

bool Ps4AddonStorageTransaction::commit() {
    if (!active_) return false;
    if (!sync_directory(staging_)) return false;
    if (had_destination_ && ::rename(destination_.c_str(), backup_.c_str()) != 0)
        return false;
    if (::rename(staging_.c_str(), destination_.c_str()) != 0) {
        if (had_destination_) ::rename(backup_.c_str(), destination_.c_str());
        return false;
    }
    if (!sync_directory(root_)) {
        // The new directory is in place, but report failure only after trying
        // to restore the previous version.
        remove_tree(destination_);
        if (had_destination_) ::rename(backup_.c_str(), destination_.c_str());
        sync_directory(root_);
        return false;
    }
    if (had_destination_ && !remove_tree(backup_)) {
        // Installation succeeded; retaining a backup is safer than undoing
        // a valid new install when cleanup alone fails.
    }
    active_ = false;
    staging_.clear();
    backup_.clear();
    destination_.clear();
    had_destination_ = false;
    return true;
}

void Ps4AddonStorageTransaction::rollback() {
    if (!active_) return;
    remove_tree(staging_);
    struct stat st {};
    if (had_destination_ && ::lstat(backup_.c_str(), &st) == 0) {
        remove_tree(destination_);
        ::rename(backup_.c_str(), destination_.c_str());
    }
    sync_directory(root_);
    active_ = false;
    staging_.clear();
    backup_.clear();
    destination_.clear();
    had_destination_ = false;
}

} } // namespace sandbox::platform
