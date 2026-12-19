#pragma once

#include "../../game/addon_archive_package_source.hpp"

#include <utility>
#include <vector>

namespace sandbox { namespace platform {

// Loads pre-copied .sbox files from a private PS4 user-data folder.
// Expected filename: <addon-id>-<version>.sbox
class Ps4LocalAddonArchiveTransport final : public game::IAddonArchiveTransport {
public:
    explicit Ps4LocalAddonArchiveTransport(std::string package_root);
    bool list_archives(std::vector<std::pair<std::string, std::string>>& packages,
                       std::string* error = nullptr) const;
    bool fetch_archive(const std::string& addon_id, const std::string& version,
                       std::size_t max_response_bytes, std::string& archive_bytes,
                       std::string* error) override;
private:
    std::string root_;
};

} } // namespace sandbox::platform
