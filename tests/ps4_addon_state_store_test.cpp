#include "../src/platform/ps4/ps4_addon_state_store.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

using sandbox::game::AddonUserState;
using sandbox::platform::Ps4AddonStateStore;

int main() {
    char temporary[] = "/tmp/ps4-addon-state-XXXXXX";
    char* base = ::mkdtemp(temporary);
    assert(base != nullptr);
    const std::string path = std::string(base) + "/state.txt";
    Ps4AddonStateStore store(path);
    std::vector<AddonUserState> states;
    std::string error;

    // Missing state is a normal first-run condition.
    assert(store.load(states, &error));
    assert(states.empty());

    AddonUserState first;
    first.addon_id = "community.one";
    first.enabled = true;
    first.favorite = true;
    AddonUserState second;
    second.addon_id = "community.two";
    second.favorite = true;
    states.push_back(first);
    states.push_back(second);
    assert(store.save(states, &error));

    std::vector<AddonUserState> loaded;
    assert(store.load(loaded, &error));
    assert(loaded.size() == 2);
    assert(loaded[0].addon_id == "community.one");
    assert(loaded[0].enabled && loaded[0].favorite);
    assert(!loaded[1].enabled && loaded[1].favorite);

    // Duplicate IDs must never be written.
    states.push_back(first);
    assert(!store.save(states, &error));
    states.pop_back();

    // Malformed state is rejected without returning a partial list.
    {
        std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
        out << "community.bad|yes|0\n";
    }
    loaded.clear();
    assert(!store.load(loaded, &error));
    assert(loaded.empty());

    ::unlink(path.c_str());
    ::unlink((path + ".tmp").c_str());
    ::rmdir(base);
    return 0;
}
