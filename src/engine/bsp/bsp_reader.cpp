#include "bsp_reader.hpp"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <utility>
namespace sandbox { namespace bsp { namespace {
std::uint32_t read_u32(const std::uint8_t* p) {
 return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1])<<8) |
 (static_cast<std::uint32_t>(p[2])<<16) | (static_cast<std::uint32_t>(p[3])<<24);
}
std::int32_t read_i32(const std::uint8_t* p) { return static_cast<std::int32_t>(read_u32(p)); }
std::uint16_t read_u16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0]) | (static_cast<std::uint16_t>(p[1])<<8); }
std::int16_t read_i16(const std::uint8_t* p) { return static_cast<std::int16_t>(read_u16(p)); }
float read_f32(const std::uint8_t* p) {
 const std::uint32_t bits=read_u32(p); float value=0.0f;
 std::memcpy(&value,&bits,sizeof(value)); return value;
}
bool parse_vector(const std::string& s,float out[3]) {
 const char* p=s.c_str(); char* end=nullptr;
 for(int i=0;i<3;++i) {
  while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n') ++p;
  errno=0; float v=std::strtof(p,&end);
  if(end==p||errno==ERANGE||!std::isfinite(v)) return false;
  out[i]=v; p=end;
 }
 while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n') ++p;
 return *p=='\0';
}
std::string value_for_key(const std::string& e,const char* wanted) {
 std::size_t p=0;
 while(p<e.size()) {
  while(p<e.size()&&(e[p]==' '||e[p]=='\t'||e[p]=='\r'||e[p]=='\n')) ++p;
  if(p>=e.size()||e[p]!='"') break;
  std::size_t ks=++p, ke=e.find('"',ks); if(ke==std::string::npos) break;
  p=ke+1;
  while(p<e.size()&&(e[p]==' '||e[p]=='\t'||e[p]=='\r'||e[p]=='\n')) ++p;
  if(p>=e.size()||e[p]!='"') continue;
  std::size_t vs=++p, ve=e.find('"',vs); if(ve==std::string::npos) break;
  p=ve+1;
  if(e.compare(ks,ke-ks,wanted)==0) return e.substr(vs,ve-vs);
 }
 return {};
}
bool extract_spawns(const std::string& text,std::vector<SpawnPoint>& out) {
 std::size_t p=0;
 while(p<text.size()) {
  while(p<text.size()&&(text[p]==' '||text[p]=='\t'||text[p]=='\r'||text[p]=='\n'||text[p]=='\0')) ++p;
  if(p==text.size()) break;
  if(text[p]!='{') return false;
  std::size_t begin=++p; bool quoted=false,escaped=false;
  while(p<text.size()) {
   char c=text[p];
   if(quoted) { if(escaped) escaped=false; else if(c=='\\') escaped=true; else if(c=='"') quoted=false; }
   else { if(c=='"') quoted=true; else if(c=='}') break; }
   ++p;
  }
  if(p>=text.size()) return false;
  std::string entity=text.substr(begin,p-begin); ++p;
  if(value_for_key(entity,"classname")!="info_player_start") continue;
  std::string origin=value_for_key(entity,"origin"); if(origin.empty()) continue;
  SpawnPoint spawn; if(!parse_vector(origin,spawn.origin)) continue;
  std::string angles=value_for_key(entity,"angles");
  if(!angles.empty()) spawn.has_angles=parse_vector(angles,spawn.angles);
  out.push_back(spawn);
 }
 return true;
}
} // namespace
bool Document::parse(const std::uint8_t* bytes,std::size_t size,std::string* error) {
 const auto fail=[error](const char* m){ if(error)*error=m; return false; };
 version_=revision_=0; entities_.clear(); player_spawns_.clear(); vertices_.clear(); triangle_indices_.clear(); face_triangle_ranges_.clear(); parsed_face_count_=0; planes_.clear(); brush_sides_.clear(); brushes_.clear(); models_.clear(); lumps_.fill(Lump{});
 if(!bytes) return fail("null BSP data");
 if(size<kHeaderSize) return fail("truncated BSP header");
 if(std::memcmp(bytes,"VBSP",4)!=0) return fail("invalid BSP identifier");
 version_=read_i32(bytes+4); if(version_!=20) return fail("unsupported BSP version (expected 20)");
 for(std::size_t i=0;i<kLumpCount;++i) {
  const std::uint8_t* e=bytes+8+i*16; Lump l;
  l.offset=read_i32(e); l.length=read_i32(e+4); l.version=read_i32(e+8); l.four_cc=read_u32(e+12);
  if(l.offset<0||l.length<0) return fail("negative lump offset or length");
  std::size_t off=static_cast<std::size_t>(l.offset), len=static_cast<std::size_t>(l.length);
  if(off>size||len>size-off) return fail("lump extends beyond end of file");
  if(len&&off<kHeaderSize) return fail("lump overlaps BSP header");
  lumps_[i]=l;
 }
 revision_=read_i32(bytes+8+kLumpCount*16);
 const Lump& vertex_lump=lumps_[3];
 if(vertex_lump.length%12!=0) return fail("vertex lump length is not a multiple of 12");
 const std::size_t vertex_count=static_cast<std::size_t>(vertex_lump.length)/12;
 vertices_.reserve(vertex_count);
 for(std::size_t i=0;i<vertex_count;++i) {
  const std::uint8_t* v=bytes+vertex_lump.offset+i*12;
  Vec3 point{read_f32(v),read_f32(v+4),read_f32(v+8)};
  if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z)) return fail("vertex lump contains non-finite coordinate");
  vertices_.push_back(point);
 }

 // Source BSP v20 geometry: edge records and 56-byte face records.
 const Lump& edge_lump=lumps_[12];
 const Lump& surfedge_lump=lumps_[13];
 const Lump& face_lump=lumps_[7];
 if(edge_lump.length%4!=0) return fail("edge lump length is not a multiple of 4");
 if(surfedge_lump.length%4!=0) return fail("surfedge lump length is not a multiple of 4");
 if(face_lump.length%56!=0) return fail("face lump length is not a multiple of 56");
 const std::size_t edge_count=static_cast<std::size_t>(edge_lump.length)/4;
 const std::size_t surfedge_count=static_cast<std::size_t>(surfedge_lump.length)/4;
 const std::size_t face_count=static_cast<std::size_t>(face_lump.length)/56;
 for(std::size_t face_index=0;face_index<face_count;++face_index) {
  const std::uint8_t* face=bytes+face_lump.offset+face_index*56;
  const std::int32_t first_edge=read_i32(face+4);
  const std::int16_t edge_total=read_i16(face+8);
  FaceTriangleRange range; range.first_index=triangle_indices_.size();
  if(edge_total<3) { face_triangle_ranges_.push_back(range); continue; }
  if(first_edge<0 || static_cast<std::size_t>(first_edge)>surfedge_count ||
     static_cast<std::size_t>(edge_total)>surfedge_count-static_cast<std::size_t>(first_edge))
   return fail("face references surfedges outside lump");
  std::vector<std::uint32_t> polygon;
  polygon.reserve(static_cast<std::size_t>(edge_total));
  for(std::int16_t n=0;n<edge_total;++n) {
   const std::size_t se_index=static_cast<std::size_t>(first_edge)+static_cast<std::size_t>(n);
   const std::int32_t signed_edge=read_i32(bytes+surfedge_lump.offset+se_index*4);
   const std::int64_t edge_index=signed_edge<0 ? -static_cast<std::int64_t>(signed_edge) : signed_edge;
   if(static_cast<std::uint64_t>(edge_index)>=edge_count) return fail("surfedge references edge outside lump");
   const std::uint8_t* edge=bytes+edge_lump.offset+static_cast<std::size_t>(edge_index)*4;
   const std::uint16_t vertex_index=read_u16(edge+(signed_edge<0 ? 2 : 0));
   if(static_cast<std::size_t>(vertex_index)>=vertices_.size()) return fail("edge references vertex outside lump");
   polygon.push_back(vertex_index);
  }
  for(std::size_t n=1;n+1<polygon.size();++n) {
   triangle_indices_.push_back(polygon[0]);
   triangle_indices_.push_back(polygon[n]);
   triangle_indices_.push_back(polygon[n+1]);
  }
  range.index_count=triangle_indices_.size()-range.first_index;
  face_triangle_ranges_.push_back(range);
  ++parsed_face_count_;
 }
 const Lump& model_lump=lumps_[14];
 if(model_lump.length%48!=0) return fail("model lump length is not a multiple of 48");
 const std::size_t model_count=static_cast<std::size_t>(model_lump.length)/48;
 models_.reserve(model_count);
 for(std::size_t i=0;i<model_count;++i) {
  const std::uint8_t* m=bytes+model_lump.offset+i*48;
  Model model;
  model.mins={read_f32(m),read_f32(m+4),read_f32(m+8)};
  model.maxs={read_f32(m+12),read_f32(m+16),read_f32(m+20)};
  model.origin={read_f32(m+24),read_f32(m+28),read_f32(m+32)};
  model.head_node=read_i32(m+36);
  model.first_face=read_i32(m+40);
  model.face_count=read_i32(m+44);
  const float values[]={model.mins.x,model.mins.y,model.mins.z,model.maxs.x,model.maxs.y,model.maxs.z,model.origin.x,model.origin.y,model.origin.z};
  for(float value:values) if(!std::isfinite(value)) return fail("model contains non-finite bounds or origin");
  if(model.mins.x>model.maxs.x||model.mins.y>model.maxs.y||model.mins.z>model.maxs.z)
   return fail("model bounds are inverted");
  if(model.first_face<0||model.face_count<0||
     static_cast<std::size_t>(model.first_face)>face_count||
     static_cast<std::size_t>(model.face_count)>face_count-static_cast<std::size_t>(model.first_face))
   return fail("model references faces outside face lump");
  models_.push_back(model);
 }
 const Lump& plane_lump=lumps_[1];
 const Lump& brush_lump=lumps_[18];
 const Lump& brushside_lump=lumps_[19];
 if(plane_lump.length%20!=0) return fail("plane lump length is not a multiple of 20");
 if(brush_lump.length%12!=0) return fail("brush lump length is not a multiple of 12");
 if(brushside_lump.length%8!=0) return fail("brushside lump length is not a multiple of 8");
 const std::size_t plane_count=static_cast<std::size_t>(plane_lump.length)/20;
 const std::size_t brush_count=static_cast<std::size_t>(brush_lump.length)/12;
 const std::size_t brushside_count=static_cast<std::size_t>(brushside_lump.length)/8;
 planes_.reserve(plane_count);
 for(std::size_t i=0;i<plane_count;++i) {
  const std::uint8_t* p=bytes+plane_lump.offset+i*20;
  Plane plane{{read_f32(p),read_f32(p+4),read_f32(p+8)},read_f32(p+12),read_i32(p+16)};
  if(!std::isfinite(plane.normal.x)||!std::isfinite(plane.normal.y)||
     !std::isfinite(plane.normal.z)||!std::isfinite(plane.distance))
   return fail("plane lump contains non-finite value");
  planes_.push_back(plane);
 }
 brush_sides_.reserve(brushside_count);
 for(std::size_t i=0;i<brushside_count;++i) {
  const std::uint8_t* s=bytes+brushside_lump.offset+i*8;
  BrushSide side{read_u16(s),read_i16(s+2),read_i16(s+4),read_u16(s+6)};
  if(static_cast<std::size_t>(side.plane_index)>=planes_.size())
   return fail("brushside references plane outside lump");
  brush_sides_.push_back(side);
 }
 brushes_.reserve(brush_count);
 for(std::size_t i=0;i<brush_count;++i) {
  const std::uint8_t* b=bytes+brush_lump.offset+i*12;
  Brush brush{read_i32(b),read_i32(b+4),read_i32(b+8)};
  if(brush.first_side<0||brush.side_count<0||
     static_cast<std::size_t>(brush.first_side)>brush_sides_.size()||
     static_cast<std::size_t>(brush.side_count)>brush_sides_.size()-static_cast<std::size_t>(brush.first_side))
   return fail("brush references sides outside lump");
  brushes_.push_back(brush);
 }
 const Lump& ent=lumps_[0];
 if(ent.length) {
  const char* data=reinterpret_cast<const char*>(bytes+ent.offset);
  std::size_t len=static_cast<std::size_t>(ent.length);
  const void* nul=std::memchr(data,'\0',len);
  if(nul) len=static_cast<const char*>(nul)-data;
  entities_.assign(data,len);
  if(!extract_spawns(entities_,player_spawns_)) return fail("malformed entity lump");
 }
 return true;
}
bool Document::model_triangle_range(std::size_t model_index,IndexRange& out) const {
 if(model_index>=models_.size()) return false;
 const Model& model=models_[model_index];
 const std::size_t first_face=static_cast<std::size_t>(model.first_face);
 const std::size_t face_count=static_cast<std::size_t>(model.face_count);
 if(first_face>face_triangle_ranges_.size()||
    face_count>face_triangle_ranges_.size()-first_face) return false;
 if(face_count==0) { out=IndexRange{}; return true; }
 const FaceTriangleRange& first=face_triangle_ranges_[first_face];
 const FaceTriangleRange& last=face_triangle_ranges_[first_face+face_count-1];
 if(first.first_index>triangle_indices_.size()||
    last.first_index>triangle_indices_.size()||
    last.index_count>triangle_indices_.size()-last.first_index) return false;
 const std::size_t end=last.first_index+last.index_count;
 if(end<first.first_index) return false;
 out.first_index=first.first_index;
 out.index_count=end-first.first_index;
 return true;
}
bool Document::extract_model_mesh(std::size_t model_index,ModelMesh& out) const {
 IndexRange range;
 if(!model_triangle_range(model_index,range)) return false;
 if(range.first_index>triangle_indices_.size()||
    range.index_count>triangle_indices_.size()-range.first_index) return false;
 ModelMesh mesh;
 mesh.mins=models_[model_index].mins;
 mesh.maxs=models_[model_index].maxs;
 std::vector<std::uint32_t> remap(vertices_.size(),UINT32_MAX);
 mesh.indices.reserve(range.index_count);
 for(std::size_t i=0;i<range.index_count;++i) {
  const std::uint32_t source=triangle_indices_[range.first_index+i];
  if(static_cast<std::size_t>(source)>=vertices_.size()) return false;
  if(remap[source]==UINT32_MAX) {
   if(mesh.vertices.size()>=static_cast<std::size_t>(UINT32_MAX)) return false;
   remap[source]=static_cast<std::uint32_t>(mesh.vertices.size());
   mesh.vertices.push_back(vertices_[source]);
  }
  mesh.indices.push_back(remap[source]);
 }
 out=std::move(mesh);
 return true;
}
bool Document::raycast_model(std::size_t model_index,const Vec3& origin,const Vec3& direction,float max_distance,RayHit& out) const {
 if(model_index>=models_.size()||!std::isfinite(origin.x)||!std::isfinite(origin.y)||
    !std::isfinite(origin.z)||!std::isfinite(direction.x)||!std::isfinite(direction.y)||
    !std::isfinite(direction.z)||!std::isfinite(max_distance)||max_distance<0.0f) return false;
 const float direction_length=std::sqrt(direction.x*direction.x+direction.y*direction.y+direction.z*direction.z);
 if(!std::isfinite(direction_length)||direction_length<=1.0e-8f) return false;
 const Vec3 ray{direction.x/direction_length,direction.y/direction_length,direction.z/direction_length};
 IndexRange model_range;
 if(!model_triangle_range(model_index,model_range)) return false;
 const Model& model=models_[model_index];
 const std::size_t first_face=static_cast<std::size_t>(model.first_face);
 const std::size_t face_count=static_cast<std::size_t>(model.face_count);
 bool found=false;
 RayHit nearest;
 nearest.distance=max_distance;
 for(std::size_t face_offset=0;face_offset<face_count;++face_offset) {
  const std::size_t face_index=first_face+face_offset;
  const FaceTriangleRange& face_range=face_triangle_ranges_[face_index];
  if(face_range.first_index>triangle_indices_.size()||
     face_range.index_count>triangle_indices_.size()-face_range.first_index) return false;
  if(face_range.index_count%3!=0) return false;
  for(std::size_t i=0;i<face_range.index_count;i+=3) {
   const std::size_t base=face_range.first_index+i;
   const std::uint32_t ia=triangle_indices_[base],ib=triangle_indices_[base+1],ic=triangle_indices_[base+2];
   if(ia>=vertices_.size()||ib>=vertices_.size()||ic>=vertices_.size()) return false;
   const Vec3& a=vertices_[ia]; const Vec3& b=vertices_[ib]; const Vec3& c=vertices_[ic];
   const Vec3 e1{b.x-a.x,b.y-a.y,b.z-a.z};
   const Vec3 e2{c.x-a.x,c.y-a.y,c.z-a.z};
   const Vec3 p{ray.y*e2.z-ray.z*e2.y,ray.z*e2.x-ray.x*e2.z,ray.x*e2.y-ray.y*e2.x};
   const float determinant=e1.x*p.x+e1.y*p.y+e1.z*p.z;
   if(std::fabs(determinant)<1.0e-7f) continue;
   const float inverse=1.0f/determinant;
   const Vec3 tvec{origin.x-a.x,origin.y-a.y,origin.z-a.z};
   const float u=(tvec.x*p.x+tvec.y*p.y+tvec.z*p.z)*inverse;
   if(u<0.0f||u>1.0f) continue;
   const Vec3 q{tvec.y*e1.z-tvec.z*e1.y,tvec.z*e1.x-tvec.x*e1.z,tvec.x*e1.y-tvec.y*e1.x};
   const float v=(ray.x*q.x+ray.y*q.y+ray.z*q.z)*inverse;
   if(v<0.0f||u+v>1.0f) continue;
   const float distance=(e2.x*q.x+e2.y*q.y+e2.z*q.z)*inverse;
   if(distance<0.0f||distance>nearest.distance) continue;
   Vec3 normal{e1.y*e2.z-e1.z*e2.y,e1.z*e2.x-e1.x*e2.z,e1.x*e2.y-e1.y*e2.x};
   const float normal_length=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
   if(normal_length<=1.0e-8f) continue;
   normal.x/=normal_length; normal.y/=normal_length; normal.z/=normal_length;
   nearest.distance=distance;
   nearest.position={origin.x+ray.x*distance,origin.y+ray.y*distance,origin.z+ray.z*distance};
   nearest.normal=normal;
   nearest.face_index=face_index;
   found=true;
  }
 }
 if(found) out=nearest;
 return found;
}
bool Document::trace_hull(const Vec3& start,const Vec3& end,const Vec3& half_extents,std::uint32_t contents_mask,TraceResult& out,float epsilon) const {
 const float values[]={start.x,start.y,start.z,end.x,end.y,end.z,half_extents.x,half_extents.y,half_extents.z,epsilon};
 for(float value:values) if(!std::isfinite(value)) return false;
 if(half_extents.x<0.0f||half_extents.y<0.0f||half_extents.z<0.0f||epsilon<0.0f||contents_mask==0u) return false;
 TraceResult result;
 result.end_position=end;
 float nearest_fraction=1.0f;
 for(std::size_t brush_index=0;brush_index<brushes_.size();++brush_index) {
  const Brush& brush=brushes_[brush_index];
  if((static_cast<std::uint32_t>(brush.contents)&contents_mask)==0u||brush.side_count<=0) continue;
  bool starts_inside=true,ends_inside=true,missed=false;
  float enter_fraction=-1.0f,leave_fraction=1.0f;
  Vec3 enter_normal{0.0f,0.0f,0.0f};
  for(std::int32_t side_index=0;side_index<brush.side_count;++side_index) {
   const BrushSide& side=brush_sides_[static_cast<std::size_t>(brush.first_side+side_index)];
   const Plane& plane=planes_[side.plane_index];
   const float support=std::fabs(plane.normal.x)*half_extents.x+
                       std::fabs(plane.normal.y)*half_extents.y+
                       std::fabs(plane.normal.z)*half_extents.z;
   const float d1=plane.normal.x*start.x+plane.normal.y*start.y+plane.normal.z*start.z-plane.distance-support;
   const float d2=plane.normal.x*end.x+plane.normal.y*end.y+plane.normal.z*end.z-plane.distance-support;
   if(d1>0.0f) starts_inside=false;
   if(d2>0.0f) ends_inside=false;
   if(d1>0.0f&&d2>0.0f) { missed=true; break; }
   if(d1<=0.0f&&d2<=0.0f) continue;
   const float denominator=d1-d2;
   if(std::fabs(denominator)<1.0e-8f) continue;
   if(d1>d2) {
    const float fraction=(d1-epsilon)/denominator;
    if(fraction>enter_fraction) { enter_fraction=fraction; enter_normal=plane.normal; }
   } else {
    const float fraction=(d1+epsilon)/denominator;
    if(fraction<leave_fraction) leave_fraction=fraction;
   }
  }
  if(missed||enter_fraction>leave_fraction) continue;
  if(starts_inside) {
   result.start_solid=true;
   if(ends_inside) {
    result.all_solid=true; result.hit=true; result.fraction=0.0f;
    result.brush_index=brush_index; result.end_position=start;
    out=result; return true;
   }
   continue;
  }
  if(enter_fraction>=0.0f&&enter_fraction<nearest_fraction&&enter_fraction<=1.0f) {
   nearest_fraction=enter_fraction;
   result.hit=true; result.fraction=enter_fraction; result.normal=enter_normal;
   result.brush_index=brush_index;
   result.end_position={start.x+(end.x-start.x)*enter_fraction,
                        start.y+(end.y-start.y)*enter_fraction,
                        start.z+(end.z-start.z)*enter_fraction};
  }
 }
 if(result.hit||result.start_solid) { out=result; return true; }
 return false;
}
bool Document::point_in_solid_brushes(const Vec3& point,float epsilon,std::uint32_t contents_mask) const {
 if(contents_mask==0u||!std::isfinite(point.x)||!std::isfinite(point.y)||
    !std::isfinite(point.z)||!std::isfinite(epsilon)||epsilon<0.0f) return false;
 for(std::size_t i=0;i<brushes_.size();++i) {
  if((static_cast<std::uint32_t>(brushes_[i].contents)&contents_mask)==0u) continue;
  if(point_inside_brush(i,point,epsilon)) return true;
 }
 return false;
}
bool Document::point_inside_brush(std::size_t brush_index,const Vec3& point,float epsilon) const {
 if(brush_index>=brushes_.size()||!std::isfinite(point.x)||!std::isfinite(point.y)||
    !std::isfinite(point.z)||!std::isfinite(epsilon)||epsilon<0.0f) return false;
 const Brush& brush=brushes_[brush_index];
 if(brush.side_count<=0) return false;
 for(std::int32_t i=0;i<brush.side_count;++i) {
  const BrushSide& side=brush_sides_[static_cast<std::size_t>(brush.first_side+i)];
  const Plane& plane=planes_[side.plane_index];
  const float distance=plane.normal.x*point.x+plane.normal.y*point.y+
                       plane.normal.z*point.z;
  if(distance>plane.distance+epsilon) return false;
 }
 return true;
}
} } // namespace sandbox::bsp
