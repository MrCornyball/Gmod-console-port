#include "../src/game/sandbox_application.hpp"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace sandbox::bsp;
using namespace sandbox::game;

static void put32(std::vector<std::uint8_t>& b, std::size_t p, std::uint32_t v) {
    b[p]=static_cast<std::uint8_t>(v); b[p+1]=static_cast<std::uint8_t>(v>>8);
    b[p+2]=static_cast<std::uint8_t>(v>>16); b[p+3]=static_cast<std::uint8_t>(v>>24);
}
static void put16(std::vector<std::uint8_t>& b, std::size_t p, std::uint16_t v) {
    b[p]=static_cast<std::uint8_t>(v); b[p+1]=static_cast<std::uint8_t>(v>>8);
}
static void putfloat(std::vector<std::uint8_t>& b, std::size_t p, float v) {
    std::uint32_t bits=0; std::memcpy(&bits,&v,sizeof(v)); put32(b,p,bits);
}
static std::vector<std::uint8_t> make_map() {
    const std::string entities="{\n\"classname\" \"worldspawn\"\n}\n"
        "{\n\"classname\" \"info_player_start\"\n\"origin\" \"12 34 56\"\n"
        "\"angles\" \"0 90 0\"\n}\n";
    const std::size_t v=kHeaderSize+entities.size()+1, e=v+36, se=e+12, f=se+12, m=f+56;
    std::vector<std::uint8_t> b(m+48,0);
    std::memcpy(b.data(),"VBSP",4); put32(b,4,20);
    std::memcpy(b.data()+kHeaderSize,entities.c_str(),entities.size()+1);
    put32(b,8,static_cast<std::uint32_t>(kHeaderSize));
    put32(b,12,static_cast<std::uint32_t>(entities.size()+1));
    put32(b,8+3*16,static_cast<std::uint32_t>(v)); put32(b,8+3*16+4,36);
    putfloat(b,v,0);putfloat(b,v+4,0);putfloat(b,v+8,0);
    putfloat(b,v+12,1);putfloat(b,v+16,0);putfloat(b,v+20,0);
    putfloat(b,v+24,0);putfloat(b,v+28,1);putfloat(b,v+32,0);
    put32(b,8+12*16,static_cast<std::uint32_t>(e));put32(b,8+12*16+4,12);
    put16(b,e,0);put16(b,e+2,1);put16(b,e+4,1);put16(b,e+6,2);put16(b,e+8,2);put16(b,e+10,0);
    put32(b,8+13*16,static_cast<std::uint32_t>(se));put32(b,8+13*16+4,12);
    put32(b,se,0);put32(b,se+4,1);put32(b,se+8,2);
    put32(b,8+7*16,static_cast<std::uint32_t>(f));put32(b,8+7*16+4,56);
    put32(b,f+4,0);put16(b,f+8,3);
    put32(b,8+14*16,static_cast<std::uint32_t>(m));put32(b,8+14*16+4,48);
    putfloat(b,m,-10);putfloat(b,m+4,-10);putfloat(b,m+8,-1);
    putfloat(b,m+12,10);putfloat(b,m+16,10);putfloat(b,m+20,1);
    put32(b,m+36,0);put32(b,m+40,0);put32(b,m+44,1);
    return b;
}
class MemoryFiles final : public IFileSource {
public:
    std::vector<std::uint8_t> bytes=make_map();
    bool read_file(const std::string&,std::size_t maximum,
                   std::vector<std::uint8_t>& out) override {
        if(bytes.size()>maximum)return false;
        out=bytes;return true;
    }
};
class FakePad final : public IRawSandboxPad {
public:
    RawSandboxInput input;
    bool poll(RawSandboxInput& out) override {out=input;return true;}
};

int main() {
    MemoryFiles files;
    FakePad pad;
    SandboxApplication app(files,pad);
    std::string error;
    assert(!app.ready());
    assert(!app.tick(1.0f/60.0f,*new SandboxFrameResult(),*new SandboxCamera()));
    assert(app.start("maps/gm_construct.bsp",&error));
    assert(error.empty() && app.ready());
    assert(app.map_asset()!=nullptr);
    assert(app.map_asset()->world_mesh.indices.size()==3);
    assert(app.session()!=nullptr);
    assert(app.session()->player().position.x==12.0f);
    assert(app.session()->player().position.y==34.0f);
    assert(app.session()->player().position.z==92.0f);
    assert(app.session()->registry().size()==3);

    SandboxFrameResult result;
    SandboxCamera camera;
    assert(app.tick(1.0f/60.0f,result,camera));
    assert(!app.start("maps/another.bsp",&error));
    assert(error=="sandbox application is already running");
    app.stop();
    assert(!app.ready() && app.map_asset()==nullptr);
    assert(!app.tick(1.0f/60.0f,result,camera));
    return 0;
}
