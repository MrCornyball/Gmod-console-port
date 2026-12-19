#include "ps4_installed_addon_source.hpp"

#include <cerrno>
#include <cstdlib>
#include <dirent.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <set>
#include <utility>

namespace sandbox { namespace platform {
namespace {
constexpr std::size_t kMaxManifestBytes = 64u * 1024u;
constexpr std::size_t kMaxAddonDirectories = 512u;

void set_error(std::string* error, const char* value) {
    if (error) *error = value;
}

bool safe_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") return false;
    for (unsigned char c : value) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    }
    return true;
}

bool parse_u32(const std::string& value, uint32_t& out) {
    if (value.empty()) return false;
    char* end = nullptr;
    errno = 0;
    const unsigned long parsed = std::strtoul(value.c_str(), &end, 10);
    if (errno || !end || *end || parsed > UINT32_MAX) return false;
    out = static_cast<uint32_t>(parsed);
    return true;
}

bool parse_u64(const std::string& value, uint64_t& out) {
    if (value.empty()) return false;
    char* end = nullptr;
    errno = 0;
    const unsigned long long parsed = std::strtoull(value.c_str(), &end, 10);
    if (errno || !end || *end) return false;
    out = static_cast<uint64_t>(parsed);
    return true;
}

bool validate_payload_files(const std::string& addon_folder,
                            const game::AddonManifest& manifest) {
    for (const game::AddonFileEntry& file : manifest.files) {
        if (file.path.empty() || file.path[0] == '/') return false;
        std::string current = addon_folder;
        std::size_t start = 0;
        while (start < file.path.size()) {
            const std::size_t slash = file.path.find('/', start);
            const std::size_t end = slash == std::string::npos
                ? file.path.size() : slash;
            const std::string component = file.path.substr(start, end - start);
            if (!safe_component(component)) return false;
            current += "/" + component;
            struct stat info {};
            if (::lstat(current.c_str(), &info) != 0 || S_ISLNK(info.st_mode))
                return false;
            const bool final_component = slash == std::string::npos;
            if (final_component) {
                if (!S_ISREG(info.st_mode) || info.st_size < 0 ||
                    static_cast<unsigned long long>(info.st_size) != file.size_bytes)
                    return false;
            } else if (!S_ISDIR(info.st_mode)) {
                return false;
            }
            start = final_component ? file.path.size() : slash + 1;
        }
    }
    return true;
}

bool parse_manifest(const std::string& path, game::AddonManifest& out) {
    const int fd = ::open(path.c_str(), O_RDONLY
#ifdef O_NOFOLLOW
                          | O_NOFOLLOW
#endif
    );
    if (fd < 0) return false;
    struct stat info {};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size <= 0 ||
        static_cast<unsigned long long>(info.st_size) > kMaxManifestBytes) {
        ::close(fd);
        return false;
    }
    std::string contents(static_cast<std::size_t>(info.st_size), '\0');
    std::size_t offset = 0;
    while (offset < contents.size()) {
        const ssize_t count = ::read(fd, &contents[0] + offset,
                                     contents.size() - offset);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            ::close(fd);
            return false;
        }
        offset += static_cast<std::size_t>(count);
    }
    ::close(fd);

    game::AddonManifest manifest;
    std::set<std::string> seen;
    std::size_t line_start = 0;
    while (line_start < contents.size()) {
        const std::size_t newline = contents.find('\n', line_start);
        const std::size_t line_end = newline == std::string::npos
            ? contents.size() : newline;
        std::string line = contents.substr(line_start, line_end - line_start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line_start = newline == std::string::npos ? contents.size() : newline + 1;
        if (line.empty() || line[0] == '#') continue;
        const std::size_t split = line.find('=');
        if (split == std::string::npos || split == 0) return false;
        const std::string key = line.substr(0, split);
        const std::string value = line.substr(split + 1);
        if (key == "file") {
            const std::size_t a = value.find('|');
            const std::size_t b = a == std::string::npos
                ? std::string::npos : value.find('|', a + 1);
            if (a == std::string::npos || b == std::string::npos ||
                value.find('|', b + 1) != std::string::npos ||
                manifest.files.size() >= game::kAddonMaxFileCount)
                return false;
            game::AddonFileEntry entry;
            entry.path = value.substr(0, a);
            entry.sha256 = value.substr(a + 1, b - a - 1);
            if (!parse_u64(value.substr(b + 1), entry.size_bytes)) return false;
            manifest.files.push_back(entry);
            continue;
        }
        if (!seen.insert(key).second) return false;
        if (key == "id") manifest.id = value;
        else if (key == "name") manifest.name = value;
        else if (key == "author") manifest.author = value;
        else if (key == "version") manifest.version = value;
        else if (key == "format_version") {
            if (!parse_u32(value, manifest.format_version)) return false;
        } else if (key == "game_api_version") {
            if (!parse_u32(value, manifest.game_api_version)) return false;
        } else return false;
    }
    if (seen.count("id") == 0 || seen.count("name") == 0 ||
        seen.count("author") == 0 || seen.count("version") == 0 ||
        seen.count("format_version") == 0 ||
        seen.count("game_api_version") == 0 || manifest.files.empty())
        return false;
    out = std::move(manifest);
    return true;
}
} // namespace

Ps4InstalledAddonSource::Ps4InstalledAddonSource(std::string user_data_root)
    : root_(std::move(user_data_root)) {
    while (root_.size() > 1 && root_.back() == '/') root_.pop_back();
}

bool Ps4InstalledAddonSource::list_installed(
    std::vector<game::AddonManifest>& manifests, std::string* error) {
    if (error) error->clear();
    if (root_.empty()) {
        set_error(error, "addon user-data directory is not configured");
        return false;
    }
    if (::mkdir(root_.c_str(), 0777) != 0 && errno != EEXIST) {
        set_error(error, "could not create addon user-data directory");
        return false;
    }
    struct stat root_info {};
    if (::lstat(root_.c_str(), &root_info) != 0 ||
        S_ISLNK(root_info.st_mode) || !S_ISDIR(root_info.st_mode)) {
        set_error(error, "addon user-data directory is missing or not a directory");
        return false;
    }
    DIR* directory = ::opendir(root_.c_str());
    if (!directory) {
        set_error(error, "could not open addon user-data directory");
        return false;
    }

    std::vector<game::AddonManifest> found;
    std::size_t directories = 0;
    bool ok = true;
    struct dirent* entry = nullptr;
    while ((entry = ::readdir(directory)) != nullptr) {
        const std::string name(entry->d_name);
        if (name == "." || name == "..") continue;
        if (++directories > kMaxAddonDirectories) {
            set_error(error, "addon directory contains too many entries");
            ok = false;
            break;
        }
        if (!safe_component(name)) continue;
        const std::string folder = root_ + "/" + name;
        struct stat folder_info {};
        if (::lstat(folder.c_str(), &folder_info) != 0) continue;
        if (S_ISLNK(folder_info.st_mode) || !S_ISDIR(folder_info.st_mode))
            continue;

        game::AddonManifest manifest;
        if (!parse_manifest(folder + "/addon.manifest", manifest)) {
            set_error(error, "an installed addon has an invalid addon.manifest");
            ok = false;
            break;
        }
        if (manifest.id != name) {
            set_error(error, "addon directory name does not match manifest ID");
            ok = false;
            break;
        }
        if (!validate_payload_files(folder, manifest)) {
            set_error(error, "an installed addon is missing a payload or has a payload size mismatch");
            ok = false;
            break;
        }
        found.push_back(std::move(manifest));
    }
    ::closedir(directory);
    if (!ok) return false;
    manifests.swap(found);
    return true;
}

} } // namespace sandbox::platform
