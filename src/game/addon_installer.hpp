#pragma once

#include "addon_manifest.hpp"

#include <string>
#include <vector>

namespace sandbox { namespace game {

struct AddonPayload {
    std::string path;
    std::string bytes;
};

class IAddonHashVerifier {
public:
    virtual ~IAddonHashVerifier() = default;
    virtual bool matches_sha256(const std::string& bytes,
                                const std::string& expected_hex) = 0;
};

class IAddonStorageTransaction {
public:
    virtual ~IAddonStorageTransaction() = default;
    virtual bool begin(const std::string& addon_id, const std::string& version) = 0;
    virtual bool write_file(const std::string& relative_path,
                            const std::string& bytes) = 0;
    virtual bool commit() = 0;
    virtual void rollback() = 0;
};

class AddonInstaller {
public:
    AddonInstaller(std::uint32_t supported_api_version,
                   IAddonHashVerifier& verifier,
                   IAddonStorageTransaction& storage);

    bool install(const AddonManifest& manifest,
                 const std::vector<AddonPayload>& payloads,
                 std::string* error = nullptr);

private:
    std::uint32_t supported_api_version_;
    IAddonHashVerifier& verifier_;
    IAddonStorageTransaction& storage_;
};

} }
