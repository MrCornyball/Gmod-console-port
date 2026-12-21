#include "ps4_sandbox_graphics.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "../../engine/studio/studio_model_loader.hpp"

namespace sandbox { namespace platform {
namespace {

void add_quad(bsp::ModelMesh& mesh, const float p[4][3]) {
    const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertices.size());
    for (int i = 0; i < 4; ++i)
        mesh.vertices.push_back({p[i][0], p[i][1], p[i][2]});
    const std::uint32_t indices[6] = {base, base + 1, base + 2,
                                      base, base + 2, base + 3};
    mesh.indices.insert(mesh.indices.end(), indices, indices + 6);
}

void add_panel_quad(bsp::ModelMesh& mesh, const float origin[3],
                    const float right[3], const float up[3],
                    float x0, float y0, float x1, float y1) {
    float p[4][3];
    const float xs[4] = {x0, x1, x1, x0};
    const float ys[4] = {y0, y0, y1, y1};
    for (int i = 0; i < 4; ++i)
        for (int axis = 0; axis < 3; ++axis)
            p[i][axis] = origin[axis] + right[axis] * xs[i] + up[axis] * ys[i];
    add_quad(mesh, p);
}

const std::uint8_t* glyph(char c) {
    static const std::uint8_t font[36][7] = {
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
        {14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
        {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
        {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},
        {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
        {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
        {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
        {17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
        {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},
        {14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
        {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
        {14,17,17,14,17,17,14},{14,17,17,15,1,1,14}
    };
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return font[c - 'A'];
    if (c >= '0' && c <= '9') return font[26 + c - '0'];
    return nullptr;
}

void add_text(bsp::ModelMesh& mesh, const char* text,
              const float origin[3], const float right[3], const float up[3],
              float x, float y, float scale) {
    for (const char* cursor = text; *cursor; ++cursor, x += 6.0f * scale) {
        const std::uint8_t* rows = glyph(*cursor);
        if (!rows) continue;
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((rows[row] & (1u << (4 - col))) == 0) continue;
                add_panel_quad(mesh, origin, right, up,
                    x + col * scale, y + (6 - row) * scale,
                    x + (col + 1) * scale, y + (7 - row) * scale);
            }
        }
    }
}

const char* category_label(game::SpawnCategory category) {
    switch (category) {
        case game::SpawnCategory::Props: return "PROPS";
        case game::SpawnCategory::NPCs: return "NPCS";
        case game::SpawnCategory::Weapons: return "WEAPONS";
        case game::SpawnCategory::Tools: return "TOOLS";
        case game::SpawnCategory::Addons: return "ADDONS";
    }
    return "SPAWN";
}

void build_spawn_menu(const game::SandboxCamera& camera,
                      const game::SandboxSession& session,
                      bsp::ModelMesh& panel, bsp::ModelMesh& selection,
                      bsp::ModelMesh& text, bsp::ModelMesh& previews) {
    float forward[3] = {camera.forward.x, camera.forward.y, camera.forward.z};
    const float f_length = std::sqrt(forward[0]*forward[0] +
                                    forward[1]*forward[1] +
                                    forward[2]*forward[2]);
    if (f_length < 0.001f) return;
    for (float& value : forward) value /= f_length;
    float up[3] = {0.0f, 0.0f, 1.0f};
    float right[3] = {forward[1]*up[2] - forward[2]*up[1],
                      forward[2]*up[0] - forward[0]*up[2],
                      forward[0]*up[1] - forward[1]*up[0]};
    const float r_length = std::sqrt(right[0]*right[0] +
                                    right[1]*right[1] + right[2]*right[2]);
    if (r_length < 0.001f) return;
    for (float& value : right) value /= r_length;
    up[0] = right[1]*forward[2] - right[2]*forward[1];
    up[1] = right[2]*forward[0] - right[0]*forward[2];
    up[2] = right[0]*forward[1] - right[1]*forward[0];
    float origin[3] = {camera.eye_position.x + forward[0]*88.0f - right[0]*28.0f,
                       camera.eye_position.y + forward[1]*88.0f - right[1]*28.0f,
                       camera.eye_position.z + forward[2]*88.0f - right[2]*28.0f};
    add_panel_quad(panel, origin, right, up, -90.0f, -54.0f, 90.0f, 54.0f);
    float selection_origin[3] = {origin[0] + forward[0]*0.20f,
                                 origin[1] + forward[1]*0.20f,
                                 origin[2] + forward[2]*0.20f};
    float text_origin[3] = {origin[0] + forward[0]*0.40f,
                            origin[1] + forward[1]*0.40f,
                            origin[2] + forward[2]*0.40f};
    const game::SpawnMenuModel& model = session.spawn_menu_model();
    const game::SpawnMenuController& controller = session.spawn_menu_controller();
    add_panel_quad(selection, selection_origin, right, up, -49.0f, 27.0f, 49.0f, 45.0f);
    add_text(text, "SPAWN MENU", text_origin, right, up, -46.0f, 42.0f, 1.35f);
    add_text(text, category_label(model.category()), text_origin, right, up,
             -46.0f, 29.0f, 1.25f);
    if (model.category() != game::SpawnCategory::Addons) {
        const char* group_label = model.subcategory().empty()
            ? "ALL GROUPS" : model.subcategory().c_str();
        add_text(text, group_label, text_origin, right, up,
                 -46.0f, 17.0f, 0.85f);
        add_text(text, "LEFT RIGHT GROUP", text_origin, right, up,
                 -46.0f, 7.0f, 0.55f);
    }
    if (model.category() == game::SpawnCategory::Addons) {
        add_text(text, "WORKSHOP BROWSER", text_origin, right, up,
                 -46.0f, 17.0f, 1.0f);
        if (!session.addon_import_status().empty())
            add_text(text, session.addon_import_status().c_str(), text_origin, right, up,
                     18.0f, 17.0f, 0.7f);
        const game::AddonCatalogModel& catalog = session.addon_catalog();
        const std::size_t total = catalog.result_count();
        const std::size_t selected_index = controller.addon_selected_index();
        const std::size_t visible_start = controller.addon_visible_start(3);
        const std::size_t count = std::min<std::size_t>(3,
            total > visible_start ? total - visible_start : 0);
        if (total == 0) {
            add_text(text, "NO CATALOG ENTRIES", text_origin, right, up,
                     -45.0f, 0.0f, 0.9f);
            add_text(text, "OFFLINE OR EMPTY", text_origin, right, up,
                     -45.0f, -12.0f, 0.9f);
        }
        for (std::size_t row = 0; row < count; ++row) {
            const std::size_t index = visible_start + row;
            const float top = 5.0f - static_cast<float>(row) * 13.0f;
            const game::AddonCatalogItem* item = catalog.result_at(index);
            if (!item) continue;
            if (index == selected_index)
                add_panel_quad(selection, selection_origin, right, up,
                               -49.0f, top - 11.0f, 49.0f, top + 2.0f);
            char label[40] = {};
            const std::size_t n = std::min<std::size_t>(item->manifest.name.size(),
                                                        sizeof(label) - 1);
            for (std::size_t j = 0; j < n; ++j) label[j] = item->manifest.name[j];
            add_text(text, label, text_origin, right, up, -45.0f, top - 5.0f, 0.8f);
            const char* state = !item->compatible ? "API MISMATCH" :
                (item->installed ? (item->enabled ? "ENABLED" : "INSTALLED") :
                                   "NOT INSTALLED");
            add_text(text, state, text_origin, right, up, 14.0f, top - 5.0f, 0.55f);
            if (item->favorite)
                add_text(text, "FAV", text_origin, right, up,
                         39.0f, top - 5.0f, 0.5f);
        }
        const game::AddonCatalogItem* selected = controller.selected_addon();
        if (selected) {
            char details[29] = "BY ";
            std::size_t used = 3;
            for (std::size_t i = 0; i < selected->manifest.author.size() &&
                 used < sizeof(details) - 1; ++i)
                details[used++] = selected->manifest.author[i];
            if (used < sizeof(details) - 1) details[used++] = ' ';
            if (used < sizeof(details) - 1) details[used++] = 'V';
            for (std::size_t i = 0; i < selected->manifest.version.size() &&
                 used < sizeof(details) - 1; ++i)
                details[used++] = selected->manifest.version[i];
            details[used] = '\0';
            add_text(text, details, text_origin, right, up,
                     -45.0f, -34.0f, 0.55f);
            char description[34] = {};
            const std::size_t description_size =
                std::min<std::size_t>(selected->description.size(),
                                      sizeof(description) - 1);
            for (std::size_t i = 0; i < description_size; ++i)
                description[i] = selected->description[i];
            add_text(text, description, text_origin, right, up,
                     -45.0f, -41.0f, 0.48f);
            char package_size[24] = "SIZE ";
            std::uint64_t kib = (selected->package_size_bytes + 1023u) / 1024u;
            char digits[16] = {};
            std::size_t digit_count = 0;
            do {
                digits[digit_count++] = static_cast<char>('0' + (kib % 10u));
                kib /= 10u;
            } while (kib && digit_count < sizeof(digits));
            std::size_t size_used = 5;
            while (digit_count && size_used < sizeof(package_size) - 4)
                package_size[size_used++] = digits[--digit_count];
            package_size[size_used++] = ' ';
            package_size[size_used++] = 'K';
            package_size[size_used++] = 'B';
            package_size[size_used] = '\0';
            add_text(text, package_size, text_origin, right, up,
                     -45.0f, -47.0f, 0.48f);
        }
        add_text(text, "X TOGGLE TRI FAV SQ IMPORT", text_origin, right, up,
                 -46.0f, -53.0f, 0.58f);
    } else {
        // GMod-inspired three-column browser: category tree, thumbnail grid,
        // and a dedicated tool/options inspector on the right.
        add_panel_quad(panel, origin, right, up, -64.0f, -52.0f, 44.0f, 52.0f);
        add_panel_quad(panel, origin, right, up, 46.0f, -52.0f, 88.0f, 52.0f);
        add_text(text, "CATEGORIES", text_origin, right, up, -86.0f, 37.0f, 0.72f);
        const game::SpawnCategory categories[] = {
            game::SpawnCategory::Props, game::SpawnCategory::NPCs,
            game::SpawnCategory::Weapons, game::SpawnCategory::Tools,
            game::SpawnCategory::Addons
        };
        for (std::size_t i = 0; i < sizeof(categories) / sizeof(categories[0]); ++i) {
            const float y = 25.0f - static_cast<float>(i) * 13.0f;
            if (model.category() == categories[i])
                add_panel_quad(selection, selection_origin, right, up,
                               -88.0f, y - 3.0f, -66.0f, y + 9.0f);
            add_text(text, category_label(categories[i]), text_origin, right, up,
                     -85.0f, y, 0.72f);
        }
        add_text(text, category_label(model.category()), text_origin, right, up,
                 -61.0f, 39.0f, 1.05f);
        add_text(text, "SEARCH  FILTERED ITEMS", text_origin, right, up,
                 -61.0f, 29.0f, 0.58f);

        const std::size_t columns = 5;
        const std::size_t rows = 4;
        const std::size_t visible = columns * rows;
        const std::size_t total = model.result_count();
        const std::size_t selected_index = controller.selected_index();
        const std::size_t visible_start =
            selected_index >= visible ? selected_index - visible + 1 : 0;
        const std::size_t count = std::min<std::size_t>(
            visible, total > visible_start ? total - visible_start : 0);
        for (std::size_t slot = 0; slot < count; ++slot) {
            const std::size_t item_index = visible_start + slot;
            const game::SpawnableDefinition* item = model.result_at(item_index);
            if (!item) continue;
            const std::size_t col = slot % columns;
            const std::size_t row = slot / columns;
            const float x = -59.0f + static_cast<float>(col) * 21.0f;
            const float top = 20.0f - static_cast<float>(row) * 18.0f;
            if (item_index == selected_index)
                add_panel_quad(selection, selection_origin, right, up,
                               x, top - 15.0f, x + 19.0f, top + 1.0f);
            else
                add_panel_quad(panel, origin, right, up,
                               x, top - 15.0f, x + 19.0f, top + 1.0f);

            // Render a real, loaded Source studio model in the tile when available.
            const studio::StudioModelAsset* asset = session.model_asset(item->model_path);
            if (asset && !asset->vertices.empty() && !asset->indices.empty() &&
                asset->vertices.size() <= 65535u - previews.vertices.size() &&
                asset->indices.size() <= 180000u - previews.indices.size()) {
                const float dx = asset->hull_maxs.x - asset->hull_mins.x;
                const float dy = asset->hull_maxs.y - asset->hull_mins.y;
                const float dz = asset->hull_maxs.z - asset->hull_mins.z;
                const float extent = std::max(1.0f, std::max(dx, std::max(dy, dz)));
                const float scale = 8.0f / extent;
                const float center_x = (asset->hull_mins.x + asset->hull_maxs.x) * 0.5f;
                const float center_y = (asset->hull_mins.y + asset->hull_maxs.y) * 0.5f;
                const float center_z = (asset->hull_mins.z + asset->hull_maxs.z) * 0.5f;
                const std::uint32_t base = static_cast<std::uint32_t>(previews.vertices.size());
                bool valid = true;
                for (const studio::StudioVertex& vertex : asset->vertices) {
                    if (!std::isfinite(vertex.position.x) || !std::isfinite(vertex.position.y) ||
                        !std::isfinite(vertex.position.z)) { valid = false; break; }
                }
                for (std::uint32_t index : asset->indices)
                    if (index >= asset->vertices.size()) { valid = false; break; }
                if (valid) {
                    const float cx = x + 9.5f;
                    const float cy = top - 7.0f;
                    for (const studio::StudioVertex& vertex : asset->vertices) {
                        const float px = (vertex.position.x - center_x) * scale;
                        const float py = (vertex.position.y - center_y) * scale;
                        const float pz = (vertex.position.z - center_z) * scale;
                        previews.vertices.push_back({
                            origin[0] + right[0] * (cx + px) + up[0] * (cy + pz) + forward[0] * (0.8f + py * 0.15f),
                            origin[1] + right[1] * (cx + px) + up[1] * (cy + pz) + forward[1] * (0.8f + py * 0.15f),
                            origin[2] + right[2] * (cx + px) + up[2] * (cy + pz) + forward[2] * (0.8f + py * 0.15f)
                        });
                    }
                    for (std::uint32_t index : asset->indices)
                        previews.indices.push_back(base + index);
                }
            }
            char label[20] = {};
            const std::size_t n = std::min<std::size_t>(item->name.size(), sizeof(label)-1);
            for (std::size_t j = 0; j < n; ++j) label[j] = item->name[j];
            add_text(text, label, text_origin, right, up,
                     x + 1.0f, top - 14.0f, 0.48f);
        }

        add_text(text, "ITEM DETAILS", text_origin, right, up,
                 49.0f, 37.0f, 0.85f);
        const game::SpawnableDefinition* selected = model.result_at(controller.selected_index());
        if (selected) {
            char name[33] = {};
            const std::size_t name_size = std::min<std::size_t>(selected->name.size(), sizeof(name)-1);
            for (std::size_t i = 0; i < name_size; ++i) name[i] = selected->name[i];
            add_text(text, name, text_origin, right, up, 49.0f, 25.0f, 0.58f);
            add_text(text, "MODEL", text_origin, right, up, 49.0f, 10.0f, 0.62f);
            char path[54] = {};
            const std::size_t path_size = std::min<std::size_t>(selected->model_path.size(), sizeof(path)-1);
            for (std::size_t i = 0; i < path_size; ++i) path[i] = selected->model_path[i];
            add_text(text, path, text_origin, right, up, 49.0f, 2.0f, 0.34f);
            char description[54] = {};
            const std::size_t description_size = std::min<std::size_t>(selected->description.size(), sizeof(description)-1);
            for (std::size_t i = 0; i < description_size; ++i) description[i] = selected->description[i];
            add_text(text, description, text_origin, right, up, 49.0f, -12.0f, 0.38f);
            add_text(text, "CROSS SPAWN", text_origin, right, up, 49.0f, -34.0f, 0.62f);
        } else {
            add_text(text, "NO ITEMS", text_origin, right, up, 49.0f, 23.0f, 0.62f);
        }
        add_text(text, "L1 R1 CATEGORY", text_origin, right, up,
                 49.0f, -48.0f, 0.55f);
        add_text(text, "UP DOWN SELECT", text_origin, right, up,
                 -61.0f, -43.0f, 0.72f);
        add_text(text, "L1 R1 CATEGORY", text_origin, right, up,
                 -61.0f, -50.0f, 0.72f);
    }
}

} // namespace

Ps4SandboxGraphics::~Ps4SandboxGraphics() { shutdown(); }

bool Ps4SandboxGraphics::initialize(const bsp::MapAsset& map,
                                    const char* vertex_shader_name,
                                    const char* fragment_shader_name,
                                    int width, int height) {
    if (ready() || !vertex_shader_name || !fragment_shader_name) return false;
    if (!context_.initialize(width, height)) {
        shutdown();
        return false;
    }
    if (!mesh_.upload(map.world_mesh)) {
        shutdown();
        return false;
    }
    if (!Ps4PrecompiledShaders::create_world_program(
            vertex_shader_name, fragment_shader_name, program_)) {
        shutdown();
        return false;
    }
    return true;
}

bool Ps4SandboxGraphics::render(const game::SandboxCamera& camera,
                                const game::SandboxSession& session) {
    if (!ready()) return false;
    glViewport(0, 0, context_.width(), context_.height());
    glClearColor(0.12f, 0.16f, 0.21f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (glGetError() != GL_NO_ERROR) return false;

    Ps4WorldShader shader;
    shader.program = program_.program;
    shader.position_attribute = program_.position_attribute;
    shader.view_uniform = program_.view_uniform;
    shader.projection_uniform = program_.projection_uniform;
    shader.color_uniform = program_.color_uniform;

    Ps4WorldCamera world_camera;
    world_camera.eye[0] = camera.eye_position.x;
    world_camera.eye[1] = camera.eye_position.y;
    world_camera.eye[2] = camera.eye_position.z;
    world_camera.forward[0] = camera.forward.x;
    world_camera.forward[1] = camera.forward.y;
    world_camera.forward[2] = camera.forward.z;
    world_camera.up[0] = 0.0f;
    world_camera.up[1] = 0.0f;
    world_camera.up[2] = 1.0f;
    world_camera.aspect_ratio =
        static_cast<float>(context_.width()) / static_cast<float>(context_.height());

    const float world_color[4] = {0.68f, 0.72f, 0.78f, 1.0f};
    if (!renderer_.draw(mesh_, shader, world_camera, world_color)) return false;

    const game::SandboxWorld& world = session.world();
    bsp::ModelMesh model_mesh;
    bsp::ModelMesh proxy_mesh;
    const std::size_t proxy_count = std::min<std::size_t>(world.entity_count(), 256);
    model_mesh.vertices.reserve(std::min<std::size_t>(proxy_count * 256, 60000));
    model_mesh.indices.reserve(std::min<std::size_t>(proxy_count * 768, 180000));
    proxy_mesh.vertices.reserve(proxy_count * 8);
    proxy_mesh.indices.reserve(proxy_count * 36);
    for (std::size_t i = 0; i < proxy_count; ++i) {
        const game::WorldEntity* entity = world.entity_at(i);
        if (!entity) continue;
        const studio::StudioModelAsset* asset = session.model_asset(entity->model_path);
        bool added_model = false;
        if (asset && !asset->vertices.empty() && !asset->indices.empty() &&
            asset->vertices.size() <= 65535u - model_mesh.vertices.size() &&
            asset->indices.size() <= 180000u - model_mesh.indices.size()) {
            bool valid_indices = true;
            for (std::uint32_t index : asset->indices)
                if (index >= asset->vertices.size()) { valid_indices = false; break; }
            if (valid_indices) {
                const std::uint32_t base = static_cast<std::uint32_t>(model_mesh.vertices.size());
                const float radians = 0.01745329251994329577f;
                const float pitch = entity->angles.x * radians;
                const float yaw = entity->angles.y * radians;
                const float roll = entity->angles.z * radians;
                const float cp = std::cos(pitch), sp = std::sin(pitch);
                const float cy = std::cos(yaw), sy = std::sin(yaw);
                const float cr = std::cos(roll), sr = std::sin(roll);
                for (const studio::StudioVertex& vertex : asset->vertices) {
                    const float x1 = vertex.position.x;
                    const float y1 = vertex.position.y * cr - vertex.position.z * sr;
                    const float z1 = vertex.position.y * sr + vertex.position.z * cr;
                    const float x2 = x1 * cp + z1 * sp;
                    const float y2 = y1;
                    const float z2 = -x1 * sp + z1 * cp;
                    const float x3 = x2 * cy - y2 * sy;
                    const float y3 = x2 * sy + y2 * cy;
                    const float z3 = z2;
                    model_mesh.vertices.push_back({entity->position.x + x3,
                                                   entity->position.y + y3,
                                                   entity->position.z + z3});
                }
                for (std::uint32_t index : asset->indices)
                    model_mesh.indices.push_back(base + index);
                added_model = true;
            }
        }
        if (added_model) continue;

        const float x = std::max(0.5f, entity->half_extents.x);
        const float y = std::max(0.5f, entity->half_extents.y);
        const float z = std::max(0.5f, entity->half_extents.z);
        const std::uint32_t base = static_cast<std::uint32_t>(proxy_mesh.vertices.size());
        const float corners[8][3] = {
            {-x,-y,-z}, {x,-y,-z}, {x,y,-z}, {-x,y,-z},
            {-x,-y,z},  {x,-y,z},  {x,y,z},  {-x,y,z}
        };
        for (const auto& corner : corners)
            proxy_mesh.vertices.push_back({entity->position.x + corner[0],
                                           entity->position.y + corner[1],
                                           entity->position.z + corner[2]});
        const std::uint32_t box_indices[36] = {
            0,2,1, 0,3,2, 4,5,6, 4,6,7,
            0,1,5, 0,5,4, 1,2,6, 1,6,5,
            2,3,7, 2,7,6, 3,0,4, 3,4,7
        };
        for (std::uint32_t index : box_indices)
            proxy_mesh.indices.push_back(base + index);
    }
    if (!model_mesh.indices.empty()) {
        if (!prop_mesh_.upload(model_mesh, GL_DYNAMIC_DRAW)) return false;
        const float model_color[4] = {0.72f, 0.74f, 0.78f, 1.0f};
        if (!renderer_.draw(prop_mesh_, shader, world_camera, model_color)) return false;
    } else {
        prop_mesh_.destroy();
    }
    if (!proxy_mesh.indices.empty()) {
        if (!fallback_prop_mesh_.upload(proxy_mesh, GL_DYNAMIC_DRAW)) return false;
        const float prop_color[4] = {0.78f, 0.58f, 0.30f, 1.0f};
        if (!renderer_.draw(fallback_prop_mesh_, shader, world_camera, prop_color)) return false;
    } else {
        fallback_prop_mesh_.destroy();
    }

    if (session.spawn_menu_open()) {
        bsp::ModelMesh panel, selection, text_mesh, preview_mesh;
        build_spawn_menu(camera, session, panel, selection, text_mesh, preview_mesh);
        if (!panel.indices.empty() && !menu_panel_mesh_.upload(panel, GL_DYNAMIC_DRAW))
            return false;
        if (!selection.indices.empty() &&
            !menu_selection_mesh_.upload(selection, GL_DYNAMIC_DRAW)) return false;
        if (!text_mesh.indices.empty() && !menu_text_mesh_.upload(text_mesh, GL_DYNAMIC_DRAW))
            return false;
        if (!preview_mesh.indices.empty() &&
            !menu_preview_mesh_.upload(preview_mesh, GL_DYNAMIC_DRAW)) return false;
        if (preview_mesh.indices.empty()) menu_preview_mesh_.destroy();
        const float preview_color[4] = {0.78f, 0.82f, 0.88f, 1.0f};
        const float panel_color[4] = {0.035f, 0.055f, 0.085f, 0.94f};
        const float selection_color[4] = {0.12f, 0.32f, 0.52f, 1.0f};
        const float text_color[4] = {0.92f, 0.95f, 1.0f, 1.0f};
        if (!renderer_.draw(menu_panel_mesh_, shader, world_camera, panel_color) ||
            !renderer_.draw(menu_selection_mesh_, shader, world_camera, selection_color) ||
            (!preview_mesh.indices.empty() &&
             !renderer_.draw(menu_preview_mesh_, shader, world_camera, preview_color)) ||
            !renderer_.draw(menu_text_mesh_, shader, world_camera, text_color)) return false;
    } else {
        menu_panel_mesh_.destroy();
        menu_selection_mesh_.destroy();
        menu_text_mesh_.destroy();
        menu_preview_mesh_.destroy();
    }
    return context_.present();
}

void Ps4SandboxGraphics::shutdown() {
    if (context_.ready()) Ps4PrecompiledShaders::destroy_world_program(program_);
    else program_ = Ps4WorldPsslProgram{};
    mesh_.destroy();
    prop_mesh_.destroy();
    menu_panel_mesh_.destroy();
    menu_selection_mesh_.destroy();
    menu_text_mesh_.destroy();
    menu_preview_mesh_.destroy();
    context_.shutdown();
}

} } // namespace sandbox::platform
