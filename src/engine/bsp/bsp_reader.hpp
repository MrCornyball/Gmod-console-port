#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace sandbox { namespace bsp {
constexpr std::size_t kLumpCount = 64;
constexpr std::size_t kHeaderSize = 4 + 4 + kLumpCount * 16 + 4;
struct Lump { std::int32_t offset=0, length=0, version=0; std::uint32_t four_cc=0; };
struct Vec3 { float x=0.0f, y=0.0f, z=0.0f; };
struct Plane { Vec3 normal; float distance=0.0f; std::int32_t type=0; };
struct BrushSide { std::uint16_t plane_index=0; std::int16_t texinfo=-1, dispinfo=-1; std::uint16_t bevel=0; };
struct Brush { std::int32_t first_side=0, side_count=0, contents=0; };
struct Model { Vec3 mins, maxs, origin; std::int32_t head_node=-1, first_face=0, face_count=0; };
struct FaceTriangleRange { std::size_t first_index=0, index_count=0; };
struct IndexRange { std::size_t first_index=0, index_count=0; };
struct ModelMesh { std::vector<Vec3> vertices; std::vector<std::uint32_t> indices; Vec3 mins, maxs; };
struct RayHit { float distance=0.0f; Vec3 position, normal; std::size_t face_index=0; };
struct TraceResult { float fraction=1.0f; Vec3 end_position, normal; std::size_t brush_index=static_cast<std::size_t>(-1); bool hit=false, start_solid=false, all_solid=false; };
struct SpawnPoint { float origin[3]={0,0,0}; float angles[3]={0,0,0}; bool has_angles=false; };
class Document {
public:
 bool parse(const std::uint8_t* bytes, std::size_t size, std::string* error=nullptr);
 bool point_inside_brush(std::size_t brush_index, const Vec3& point, float epsilon=0.01f) const;
 bool point_in_solid_brushes(const Vec3& point, float epsilon=0.01f, std::uint32_t contents_mask=1u) const;
 bool trace_hull(const Vec3& start, const Vec3& end, const Vec3& half_extents, std::uint32_t contents_mask, TraceResult& out, float epsilon=0.01f) const;
 const Lump& lump(std::size_t index) const { return lumps_[index]; }
 std::int32_t version() const { return version_; }
 std::int32_t revision() const { return revision_; }
 const std::string& entities() const { return entities_; }
 const std::vector<SpawnPoint>& player_spawns() const { return player_spawns_; }
 const std::vector<Vec3>& vertices() const { return vertices_; }
 const std::vector<std::uint32_t>& triangle_indices() const { return triangle_indices_; }
 const std::vector<FaceTriangleRange>& face_triangle_ranges() const { return face_triangle_ranges_; }
 const FaceTriangleRange* face_triangle_range(std::size_t face_index) const { return face_index<face_triangle_ranges_.size()?&face_triangle_ranges_[face_index]:nullptr; }
 bool model_triangle_range(std::size_t model_index, IndexRange& out) const;
 bool extract_model_mesh(std::size_t model_index, ModelMesh& out) const;
 bool raycast_model(std::size_t model_index, const Vec3& origin, const Vec3& direction, float max_distance, RayHit& out) const;
 const std::vector<Plane>& planes() const { return planes_; }
 const std::vector<BrushSide>& brush_sides() const { return brush_sides_; }
 const std::vector<Brush>& brushes() const { return brushes_; }
 const std::vector<Model>& models() const { return models_; }
 bool has_world_model() const { return !models_.empty(); }
 const Model* world_model() const { return models_.empty()?nullptr:&models_[0]; }
 std::size_t parsed_face_count() const { return parsed_face_count_; }
private:
 std::int32_t version_=0, revision_=0;
 std::array<Lump,kLumpCount> lumps_{};
 std::string entities_;
 std::vector<SpawnPoint> player_spawns_;
 std::vector<Vec3> vertices_;
 std::vector<std::uint32_t> triangle_indices_;
 std::vector<FaceTriangleRange> face_triangle_ranges_;
 std::size_t parsed_face_count_=0;
 std::vector<Plane> planes_;
 std::vector<BrushSide> brush_sides_;
 std::vector<Brush> brushes_;
 std::vector<Model> models_;
};
} } // namespace sandbox::bsp
