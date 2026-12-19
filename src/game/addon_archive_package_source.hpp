#pragma once

#include "addon_download_service.hpp"
#include "addon_package_archive.hpp"

#include <cstddef>

namespace sandbox { namespace game {

// Raw transport boundary. A real implementation must enforce HTTPS,
// certificate validation, response/time limits, and the 128 MiB package cap.
class IAddonArchiveTransport {
public:
    virtual ~IAddonArchiveTransport() = default;
    virtual bool fetch_archive(const std::string& addon_id,
                               const std::string& version,
                               std::size_t max_response_bytes,
                               std::string& archive_bytes,
                               std::string* error) = 0;
};

// Bridges a raw package transport to the validated manifest/payload interface
// consumed by AddonDownloadService.
class AddonArchivePackageSource final : public IAddonPackageSource {
public:
    AddonArchivePackageSource(IAddonArchiveTransport& transport,
                              std::uint32_t supported_api_version);
    bool fetch(const std::string& addon_id, const std::string& version,
               AddonManifest& manifest, std::vector<AddonPayload>& payloads,
               std::string* error) override;
private:
    IAddonArchiveTransport& transport_;
    std::uint32_t supported_api_version_;
};

} } // namespace sandbox::game
