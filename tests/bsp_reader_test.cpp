#include "../src/engine/bsp/bsp_reader.hpp"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
static void put32(std::vector<std::uint8_t>& b,std::size_t p,std::uint32_t v) {
 b[p]=static_cast<std::uint8_t>(v); b[p+1]=static_cast<std::uint8_t>(v>>8);
 b[p+2]=static_cast<std::uint8_t>(v>>16); b[p+3]=static_cast<std::uint8_t>(v>>24);
}
int main() {
 std::vector<std::uint8_t> b(sandbox::bsp::kHeaderSize+128,0);
 std::memcpy(b.data(),"VBSP",4); put32(b,4,20);
 const std::string e="{\n\"classname\" \"worldspawn\"\n}\n{\n\"classname\" \"info_player_start\"\n\"origin\" \"12 34 56\"\n\"angles\" \"0 90 0\"\n}\n";
 const std::size_t off=sandbox::bsp::kHeaderSize;
 std::memcpy(b.data()+off,e.c_str(),e.size()+1);
 put32(b,8,static_cast<std::uint32_t>(off)); put32(b,12,static_cast<std::uint32_t>(e.size()+1));
 put32(b,8+64*16,7);
 sandbox::bsp::Document doc; std::string error;
 assert(doc.parse(b.data(),b.size(),&error)); assert(doc.version()==20); assert(doc.revision()==7);
 assert(doc.player_spawns().size()==1);
 assert(doc.player_spawns()[0].origin[0]==12.0f && doc.player_spawns()[0].origin[1]==34.0f && doc.player_spawns()[0].origin[2]==56.0f);
 assert(doc.player_spawns()[0].has_angles && doc.player_spawns()[0].angles[1]==90.0f);
 assert(!doc.parse(b.data(),sandbox::bsp::kHeaderSize-1,&error)); assert(error=="truncated BSP header");
 std::vector<std::uint8_t> bad=b; put32(bad,8,0xfffffff0u);
 assert(!doc.parse(bad.data(),bad.size(),&error)); assert(error=="lump extends beyond end of file");
 bad=b; std::memcpy(bad.data(),"NOPE",4); assert(!doc.parse(bad.data(),bad.size(),&error)); assert(error=="invalid BSP identifier");
 return 0;
}
