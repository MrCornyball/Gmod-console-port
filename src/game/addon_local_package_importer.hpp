#pragma once

#include "addon_catalog_model.hpp"
#include "addon_installer.hpp"
#include "addon_package_archive.hpp"

namespace sandbox { namespace game {

// Installs a locally supplied SBOXADD1 archive. The caller obtains the bytes
// from a trusted local source (for example, a package copied over FTP).
class AddonLocalPackageImporter {
public:
    AddonLocalPackageImporter(AddonCatalogModel& catalog,
                              std::uint32_t supported_api_version,
                              AddonInstaller& installer);
    bool install(const std::string& archive_bytes,
                 AddonCatalogItem* installed_item = nullptr,
                 std::string* error = nullptr);
private:
    AddonCatalogModel& catalog_;
    std::uint32_t supported_api_version_;
    AddonInstaller& installer_;
};

} } // namespace sandbox::game
