#include "bsp_reader.hpp"
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
int main(int argc,char** argv) {
 if(argc!=2) { std::cerr<<"usage: bsp_inspect <map.bsp>\\n"; return 2; }
 std::ifstream file(argv[1],std::ios::binary);
 if(!file) { std::cerr<<"could not open BSP file\\n"; return 2; }
 std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
 sandbox::bsp::Document doc; std::string error;
 if(!doc.parse(bytes.data(),bytes.size(),&error)) { std::cerr<<"BSP rejected: "<<error<<"\\n"; return 1; }
 std::size_t populated=0;
 for(std::size_t i=0;i<sandbox::bsp::kLumpCount;++i) if(doc.lump(i).length) ++populated;
 std::cout<<"BSP version: "<<doc.version()<<"\\n";
 std::cout<<"Map revision: "<<doc.revision()<<"\\n";
 std::cout<<"File bytes: "<<bytes.size()<<"\\n";
 std::cout<<"Populated lumps: "<<populated<<"/"<<sandbox::bsp::kLumpCount<<"\\n";
 std::cout<<"Entity bytes: "<<doc.entities().size()<<"\\n";
 std::cout<<"Player spawn points: "<<doc.player_spawns().size()<<"\\n";
 if(doc.has_world_model()) {
  sandbox::bsp::ModelMesh world_mesh;
  if(doc.extract_model_mesh(0,world_mesh)) {
   std::cout<<"World model mesh vertices: "<<world_mesh.vertices.size()<<"\\n";
   std::cout<<"World model mesh triangles: "<<world_mesh.indices.size()/3<<"\\n";
   std::cout<<"World model bounds: ["<<world_mesh.mins.x<<", "<<world_mesh.mins.y<<", "<<world_mesh.mins.z<<"] to ["<<world_mesh.maxs.x<<", "<<world_mesh.maxs.y<<", "<<world_mesh.maxs.z<<"]\\n";
  }
 }
 for(std::size_t i=0;i<doc.player_spawns().size();++i) {
  const auto& s=doc.player_spawns()[i];
  std::cout<<"spawn["<<i<<"] origin "<<s.origin[0]<<" "<<s.origin[1]<<" "<<s.origin[2];
  if(s.has_angles) std::cout<<" angles "<<s.angles[0]<<" "<<s.angles[1]<<" "<<s.angles[2];
  std::cout<<"\\n";
 }
 return 0;
}
