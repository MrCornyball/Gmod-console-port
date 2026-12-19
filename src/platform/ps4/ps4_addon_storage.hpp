#pragma once

#include "../../game/addon_installer.hpp"

namespace sandbox { namespace platform {

// Stages verified addon files below the PS4 user-data directory and swaps the
// completed directory into place only after every write has been synced.
class Ps4AddonStorageTransaction final : public game::IAddonStorageTransaction {
public:
    explicit Ps4AddonStorageTransaction(std::string root);
    ~Ps4AddonStorageTransaction() override;
    bool begin(const std::string& addon_id, const std::string& version) override;
    bool write_file(const std::string& relative_path,
                    const std::string& bytes) override;
    bool commit() override;
    void rollback() override;
private:
    std::string root_;
    std::string staging_;
    std::string destination_;
    std::string backup_;
    bool active_ = false;
    bool had_destination_ = false;
};

} } // namespace sandbox::platform
