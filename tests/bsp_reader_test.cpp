#include "../src/engine/bsp/bsp_reader.hpp"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
static void put32(std::vector<std::uint8_t>& b,std::size_t p,std::uint32_t v) {
 b[p]=static_cast<std::uint8_t>(v); b[p+1]=static_cast<std::uint8_t>(v>>8);
 b[p+2]=static_cast<std::uint8_t>(v>>16); b[p+3]=static_cast<std::uint8_t>(v>>24);
}
static void put16(std::vector<std::uint8_t>& b,std::size_t p,std::uint16_t v) { b[p]=static_cast<std::uint8_t>(v); b[p+1]=static_cast<std::uint8_t>(v>>8); }
static void putfloat(std::vector<std::uint8_t>& b,std::size_t p,float v) { std::uint32_t bits=0; std::memcpy(&bits,&v,sizeof(v)); put32(b,p,bits); }
int main() {
 std::vector<std::uint8_t> b(sandbox::bsp::kHeaderSize+1024,0);
 std::memcpy(b.data(),"VBSP",4); put32(b,4,20);
 const std::string e="{\n\"classname\" \"worldspawn\"\n}\n{\n\"classname\" \"info_player_start\"\n\"origin\" \"12 34 56\"\n\"angles\" \"0 90 0\"\n}\n";
 const std::size_t off=sandbox::bsp::kHeaderSize;
 std::memcpy(b.data()+off,e.c_str(),e.size()+1);
 put32(b,8,static_cast<std::uint32_t>(off)); put32(b,12,static_cast<std::uint32_t>(e.size()+1));
 put32(b,8+64*16,7);
 const std::size_t vertex_offset=1200, edge_offset=1248, surfedge_offset=1268, face_offset=1292;
 put32(b,8+3*16,static_cast<std::uint32_t>(vertex_offset)); put32(b,8+3*16+4,48);
 putfloat(b,vertex_offset,1.5f); putfloat(b,vertex_offset+4,-2.0f); putfloat(b,vertex_offset+8,9.25f);
 putfloat(b,vertex_offset+12,2.0f); putfloat(b,vertex_offset+16,0.0f); putfloat(b,vertex_offset+20,0.0f);
 putfloat(b,vertex_offset+24,0.0f); putfloat(b,vertex_offset+28,2.0f); putfloat(b,vertex_offset+32,0.0f);
 putfloat(b,vertex_offset+36,2.0f); putfloat(b,vertex_offset+40,2.0f); putfloat(b,vertex_offset+44,0.0f);
 put32(b,8+12*16,static_cast<std::uint32_t>(edge_offset)); put32(b,8+12*16+4,20);
 put16(b,edge_offset,0); put16(b,edge_offset+2,1);
 put16(b,edge_offset+4,1); put16(b,edge_offset+6,2);
 put16(b,edge_offset+8,2); put16(b,edge_offset+10,0);
 put16(b,edge_offset+12,1); put16(b,edge_offset+14,3);
 put16(b,edge_offset+16,3); put16(b,edge_offset+18,2);
 put32(b,8+13*16,static_cast<std::uint32_t>(surfedge_offset)); put32(b,8+13*16+4,24);
 put32(b,surfedge_offset,0); put32(b,surfedge_offset+4,1); put32(b,surfedge_offset+8,2);
 put32(b,surfedge_offset+12,3); put32(b,surfedge_offset+16,4); put32(b,surfedge_offset+20,0xffffffffu);
 put32(b,8+7*16,static_cast<std::uint32_t>(face_offset)); put32(b,8+7*16+4,112);
 put32(b,face_offset+4,0); put16(b,face_offset+8,3);
 put32(b,face_offset+56+4,3); put16(b,face_offset+56+8,3);
 const std::size_t plane_offset=1404, brushside_offset=1424, brush_offset=1432;
 put32(b,8+1*16,static_cast<std::uint32_t>(plane_offset)); put32(b,8+1*16+4,20);
 putfloat(b,plane_offset,1.0f); putfloat(b,plane_offset+4,0.0f); putfloat(b,plane_offset+8,0.0f); putfloat(b,plane_offset+12,5.0f); put32(b,plane_offset+16,0);
 put32(b,8+19*16,static_cast<std::uint32_t>(brushside_offset)); put32(b,8+19*16+4,8);
 put16(b,brushside_offset,0); put16(b,brushside_offset+2,0); put16(b,brushside_offset+4,0xffffu); put16(b,brushside_offset+6,0);
 put32(b,8+18*16,static_cast<std::uint32_t>(brush_offset)); put32(b,8+18*16+4,12);
 put32(b,brush_offset,0); put32(b,brush_offset+4,1); put32(b,brush_offset+8,1);
 const std::size_t model_offset=1480;
 put32(b,8+14*16,static_cast<std::uint32_t>(model_offset)); put32(b,8+14*16+4,48);
 putfloat(b,model_offset,-100.0f); putfloat(b,model_offset+4,-200.0f); putfloat(b,model_offset+8,-10.0f);
 putfloat(b,model_offset+12,100.0f); putfloat(b,model_offset+16,200.0f); putfloat(b,model_offset+20,300.0f);
 putfloat(b,model_offset+24,0.0f); putfloat(b,model_offset+28,0.0f); putfloat(b,model_offset+32,0.0f);
 put32(b,model_offset+36,0); put32(b,model_offset+40,0); put32(b,model_offset+44,2);
 sandbox::bsp::Document doc; std::string error;
 assert(doc.parse(b.data(),b.size(),&error)); assert(doc.version()==20); assert(doc.revision()==7);
 assert(doc.player_spawns().size()==1);
 assert(doc.vertices().size()==4);
 assert(doc.parsed_face_count()==2);
 assert(doc.planes().size()==1 && doc.brush_sides().size()==1 && doc.brushes().size()==1);
 assert(doc.has_world_model() && doc.models().size()==1);
 assert(doc.world_model()->mins.x==-100.0f && doc.world_model()->maxs.z==300.0f);
 assert(doc.world_model()->first_face==0 && doc.world_model()->face_count==2);
 sandbox::bsp::IndexRange world_range;
 assert(doc.model_triangle_range(0,world_range));
 assert(world_range.first_index==0 && world_range.index_count==6);
 assert(!doc.model_triangle_range(1,world_range));
 sandbox::bsp::RayHit hit;
 assert(doc.raycast_model(0,sandbox::bsp::Vec3{1.5f,1.0f,10.0f},sandbox::bsp::Vec3{0.0f,0.0f,-2.0f},20.0f,hit));
 assert(hit.face_index==1 && std::fabs(hit.distance-10.0f)<0.0001f);
 assert(std::fabs(hit.position.z)<0.0001f && std::fabs(hit.normal.z)>0.99f);
 assert(!doc.raycast_model(0,sandbox::bsp::Vec3{0.0f,0.0f,10.0f},sandbox::bsp::Vec3{0.0f,0.0f,-1.0f},20.0f,hit));
 assert(!doc.raycast_model(0,sandbox::bsp::Vec3{1.5f,1.0f,10.0f},sandbox::bsp::Vec3{0.0f,0.0f,-1.0f},9.0f,hit));
 assert(!doc.raycast_model(0,sandbox::bsp::Vec3{1.5f,1.0f,10.0f},sandbox::bsp::Vec3{0.0f,0.0f,0.0f},20.0f,hit));
 sandbox::bsp::ModelMesh world_mesh;
 assert(doc.extract_model_mesh(0,world_mesh));
 assert(world_mesh.vertices.size()==4 && world_mesh.indices.size()==6);
 assert(world_mesh.indices[0]==0 && world_mesh.indices[1]==1 && world_mesh.indices[2]==2);
 assert(world_mesh.indices[3]<4 && world_mesh.indices[4]<4 && world_mesh.indices[5]<4);
 assert(world_mesh.indices[3]!=world_mesh.indices[4] && world_mesh.indices[4]!=world_mesh.indices[5] && world_mesh.indices[3]!=world_mesh.indices[5]);
 assert((world_mesh.indices[3]==1 || world_mesh.indices[4]==1 || world_mesh.indices[5]==1));
 assert((world_mesh.indices[3]==2 || world_mesh.indices[4]==2 || world_mesh.indices[5]==2));
 assert((world_mesh.indices[3]==3 || world_mesh.indices[4]==3 || world_mesh.indices[5]==3));
 assert(world_mesh.vertices[1].x==2.0f && world_mesh.vertices[3].y==2.0f && world_mesh.mins.x==-100.0f);
 assert(!doc.extract_model_mesh(1,world_mesh));
 assert(doc.brushes()[0].first_side==0 && doc.brushes()[0].side_count==1 && doc.brushes()[0].contents==1);
 assert(doc.point_inside_brush(0,sandbox::bsp::Vec3{4.0f,0.0f,0.0f}));
 assert(!doc.point_inside_brush(0,sandbox::bsp::Vec3{6.0f,0.0f,0.0f}));
 assert(doc.point_in_solid_brushes(sandbox::bsp::Vec3{4.0f,0.0f,0.0f}));
 assert(!doc.point_in_solid_brushes(sandbox::bsp::Vec3{6.0f,0.0f,0.0f}));
 assert(!doc.point_in_solid_brushes(sandbox::bsp::Vec3{4.0f,0.0f,0.0f},0.01f,0u));
 sandbox::bsp::TraceResult trace;
 assert(doc.trace_hull(sandbox::bsp::Vec3{10.0f,0.0f,0.0f},sandbox::bsp::Vec3{0.0f,0.0f,0.0f},sandbox::bsp::Vec3{0.5f,0.5f,0.5f},1u,trace));
 assert(trace.hit && !trace.start_solid && std::fabs(trace.fraction-0.449f)<0.0001f);
 assert(std::fabs(trace.end_position.x-5.51f)<0.001f && trace.normal.x==1.0f && trace.brush_index==0);
 assert(doc.trace_hull(sandbox::bsp::Vec3{4.0f,0.0f,0.0f},sandbox::bsp::Vec3{3.0f,0.0f,0.0f},sandbox::bsp::Vec3{0.0f,0.0f,0.0f},1u,trace));
 assert(trace.start_solid && trace.all_solid && trace.fraction==0.0f);
 assert(doc.trace_hull(sandbox::bsp::Vec3{4.0f,0.0f,0.0f},sandbox::bsp::Vec3{6.0f,0.0f,0.0f},sandbox::bsp::Vec3{0.0f,0.0f,0.0f},1u,trace));
 assert(trace.start_solid && !trace.all_solid);
 assert(!doc.trace_hull(sandbox::bsp::Vec3{10.0f,0.0f,0.0f},sandbox::bsp::Vec3{8.0f,0.0f,0.0f},sandbox::bsp::Vec3{0.0f,0.0f,0.0f},1u,trace));
 assert(doc.triangle_indices().size()==6);
 assert(doc.face_triangle_ranges().size()==2);
 assert(doc.face_triangle_range(0)!=nullptr);
 assert(doc.face_triangle_range(0)->first_index==0 && doc.face_triangle_range(0)->index_count==3);
 assert(doc.face_triangle_range(1)!=nullptr);
 assert(doc.face_triangle_range(1)->first_index==3 && doc.face_triangle_range(1)->index_count==3);
 assert(doc.face_triangle_range(2)==nullptr);
 assert(doc.triangle_indices()[0]==0 && doc.triangle_indices()[1]==1 && doc.triangle_indices()[2]==2);
 assert(doc.triangle_indices()[3]<4 && doc.triangle_indices()[4]<4 && doc.triangle_indices()[5]<4);
 assert(doc.vertices()[0].x==1.5f && doc.vertices()[0].y==-2.0f && doc.vertices()[0].z==9.25f);
 assert(doc.player_spawns()[0].origin[0]==12.0f && doc.player_spawns()[0].origin[1]==34.0f && doc.player_spawns()[0].origin[2]==56.0f);
 assert(doc.player_spawns()[0].has_angles && doc.player_spawns()[0].angles[1]==90.0f);
 assert(!doc.parse(b.data(),sandbox::bsp::kHeaderSize-1,&error)); assert(error=="truncated BSP header");
 std::vector<std::uint8_t> bad=b; put32(bad,8,0xfffffff0u);
 assert(!doc.parse(bad.data(),bad.size(),&error)); assert(error=="negative lump offset or length");
 bad=b; std::memcpy(bad.data(),"NOPE",4); assert(!doc.parse(bad.data(),bad.size(),&error)); assert(error=="invalid BSP identifier");
 return 0;
}
