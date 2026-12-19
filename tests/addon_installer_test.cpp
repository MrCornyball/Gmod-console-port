#include "../src/game/addon_installer.hpp"

#include <cassert>
#include <map>
#include <string>
#include <vector>

using namespace sandbox::game;

class FakeVerifier : public IAddonHashVerifier {
public:
    bool accept = true;
    int calls = 0;
    bool matches_sha256(const std::string& bytes, const std::string& expected) override {
        ++calls;
        return accept && !bytes.empty() && expected == std::string(64, 'a');
    }
};

class FakeStorage : public IAddonStorageTransaction {
public:
    bool begin_ok = true;
    bool write_ok = true;
    bool commit_ok = true;
    bool began = false;
    bool committed = false;
    bool rolled_back = false;
    std::string id;
    std::string version;
    std::map<std::string, std::string> files;

    bool begin(const std::string& addon_id, const std::string& addon_version) override {
        began = begin_ok;
        id = addon_id;
        version = addon_version;
        return begin_ok;
    }
    bool write_file(const std::string& path, const std::string& bytes) override {
        if (!write_ok) return false;
        files[path] = bytes;
        return true;
    }
    bool commit() override {
        committed = commit_ok;
        return commit_ok;
    }
    void rollback() override { rolled_back = true; files.clear(); }
};

static AddonManifest manifest() {
    AddonManifest m;
    m.id = "community.props_pack";
    m.name = "Props Pack";
    m.author = "Creator";
    m.version = "1.0.0";
    AddonFileEntry f;
    f.path = "lua/autorun/props.lua";
    f.sha256 = std::string(64, 'a');
    f.size_bytes = 4;
    m.files.push_back(f);
    return m;
}

int main() {
    AddonManifest m = manifest();
    std::vector<AddonPayload> payloads(1);
    payloads[0].path = m.files[0].path;
    payloads[0].bytes = "test";

    FakeVerifier verifier;
    FakeStorage storage;
    AddonInstaller installer(1, verifier, storage);
    std::string error;
    assert(installer.install(m, payloads, &error));
    assert(error.empty() && storage.began && storage.committed);
    assert(storage.id == m.id && storage.version == m.version);
    assert(storage.files[m.files[0].path] == "test");
    assert(storage.files["addon.manifest"].find("id=" + m.id + "\\n") == 0);
    assert(storage.files["addon.manifest"].find("file=" + m.files[0].path) != std::string::npos);

    FakeStorage hash_storage;
    FakeVerifier bad_verifier;
    bad_verifier.accept = false;
    AddonInstaller hash_installer(1, bad_verifier, hash_storage);
    assert(!hash_installer.install(m, payloads));
    assert(!hash_storage.began);

    FakeStorage size_storage;
    AddonInstaller size_installer(1, verifier, size_storage);
    std::vector<AddonPayload> wrong_size = payloads;
    wrong_size[0].bytes = "bad";
    assert(!size_installer.install(m, wrong_size));
    assert(!size_storage.began);

    FakeStorage missing_storage;
    std::vector<AddonPayload> missing;
    AddonInstaller missing_installer(1, verifier, missing_storage);
    assert(!missing_installer.install(m, missing));
    assert(!missing_storage.began);

    FakeStorage write_storage;
    write_storage.write_ok = false;
    AddonInstaller write_installer(1, verifier, write_storage);
    assert(!write_installer.install(m, payloads));
    assert(write_storage.rolled_back && !write_storage.committed);

    FakeStorage commit_storage;
    commit_storage.commit_ok = false;
    AddonInstaller commit_installer(1, verifier, commit_storage);
    assert(!commit_installer.install(m, payloads));
    assert(commit_storage.rolled_back && !commit_storage.committed);
    return 0;
}
