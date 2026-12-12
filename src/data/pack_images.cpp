// Imagens 2D de um pacote de fase. Ver pack_images.h.

#include "data/pack_images.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "data/level_pak.h"

namespace nf {

std::map<uint32_t, Texture> decode_pack_images(ByteView pak, const std::vector<uint32_t>& want) {
    std::map<uint32_t, Texture> out;
    if (want.empty()) return out;
    std::vector<PakItem> items;
    try {
        items = parse_pak(pak);
    } catch (const FormatError&) {
        return out;
    }
    for (const PakItem& it : items) {
        if (!it.is_map() || out.size() == want.size()) continue;
        try {
            const ByteView item = it.view(pak);
            const std::vector<Block> blocks = read_blocks(item);
            const Block* tex_header = nullptr;
            const Block* pal_header = nullptr;
            std::vector<const Block*> pixels, palettes;
            for (const Block& b : blocks) {
                if (b.id == block_id::kTextureHeader && tex_header == nullptr) tex_header = &b;
                if (b.id == block_id::kPaletteHeader && pal_header == nullptr) pal_header = &b;
                if (b.id == 0x15 || b.id == block_id::kTextureData) pixels.push_back(&b);
                if (b.id == 0x11 || b.id == block_id::kPaletteData) palettes.push_back(&b);
            }
            if (tex_header == nullptr || pal_header == nullptr) continue;
            const ByteView th = tex_header->payload(item);
            const ByteView ph = pal_header->payload(item);
            const size_t count = std::min({th.size() / 12, ph.size() / 8, pixels.size(), palettes.size()});
            for (size_t i = 0; i < count; ++i) {
                const uint32_t hash = u32(ph, i * 8 + 4);
                if (std::find(want.begin(), want.end(), hash) == want.end() || out.count(hash) != 0) continue;
                const uint8_t flags = u8(th, i * 12);
                const int w = u16(th, i * 12 + 2) + 1;
                const int h = u16(th, i * 12 + 4) + 1;
                const int frames = std::max(1, int(u16(th, i * 12 + 6) & 0xFF));
                Texture t;
                if (decode_texture(w, h, frames, (flags & 1) != 0, pixels[i]->payload(item), palettes[i]->payload(item), t)) {
                    out.emplace(hash, std::move(t));
                }
            }
        } catch (const FormatError&) {
            continue;
        }
    }
    return out;
}

namespace {

struct Point2 {
    float x;
    float y;
};

float edge(Point2 a, Point2 b, Point2 p) {
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

Texture pickup_silhouette(const EntityMesh& mesh) {
    if (mesh.vertices.empty()) return {};
    constexpr int size = 160;
    float lo[3]{mesh.vertices.front().pos[0], mesh.vertices.front().pos[1], mesh.vertices.front().pos[2]};
    float hi[3]{lo[0], lo[1], lo[2]};
    for (const Vertex& vertex : mesh.vertices) {
        for (int axis = 0; axis < 3; ++axis) {
            lo[axis] = std::min(lo[axis], vertex.pos[axis]);
            hi[axis] = std::max(hi[axis], vertex.pos[axis]);
        }
    }
    const int horizontal = hi[0] - lo[0] >= hi[2] - lo[2] ? 0 : 2;
    const float span = std::max(hi[horizontal] - lo[horizontal], hi[1] - lo[1]);
    if (!(span > 0.0f) || !std::isfinite(span)) return {};

    const float scale = 0.70f * float(size) / span;
    const float center_x = (hi[horizontal] + lo[horizontal]) * 0.5f;
    const float center_y = (hi[1] + lo[1]) * 0.5f;
    std::vector<Point2> points;
    points.reserve(mesh.vertices.size());
    for (const Vertex& vertex : mesh.vertices) {
        points.push_back({size * 0.5f + (vertex.pos[horizontal] - center_x) * scale,
                          size * 0.5f - (vertex.pos[1] - center_y) * scale});
    }

    Texture texture;
    texture.width = texture.height = size;
    texture.has_alpha = true;
    texture.rgba.resize(size * size * 4);
    bool visible = false;
    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const Point2 a = points[mesh.indices[i]];
        const Point2 b = points[mesh.indices[i + 1]];
        const Point2 c = points[mesh.indices[i + 2]];
        const float area = edge(a, b, c);
        if (std::abs(area) < 0.001f) continue;
        const int x0 = std::max(0, int(std::floor(std::min({a.x, b.x, c.x}))));
        const int y0 = std::max(0, int(std::floor(std::min({a.y, b.y, c.y}))));
        const int x1 = std::min(size - 1, int(std::ceil(std::max({a.x, b.x, c.x}))));
        const int y1 = std::min(size - 1, int(std::ceil(std::max({a.y, b.y, c.y}))));
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const Point2 pixel{float(x) + 0.5f, float(y) + 0.5f};
                const float d0 = edge(a, b, pixel);
                const float d1 = edge(b, c, pixel);
                const float d2 = edge(c, a, pixel);
                if (area * d0 < 0 || area * d1 < 0 || area * d2 < 0) continue;
                auto* rgba = texture.rgba.data() + (size * y + x) * 4;
                rgba[0] = rgba[1] = rgba[2] = 184;
                rgba[3] = 128;
                visible = true;
            }
        }
    }
    return visible ? std::move(texture) : Texture{};
}

}  // namespace

Texture decode_pickup_thumbnail(ByteView pak, uint32_t entity_hash) {
    for (const PakItem& item : parse_pak(pak)) {
        if (!item.is_map()) continue;
        const ByteView map = item.view(pak);
        const auto blocks = read_blocks(map);
        const Block* geometry = nullptr;
        for (const Block& block : blocks) {
            if (block.id == block_id::kGfx) geometry = &block;
            if (block.id != block_id::kEntityParams && block.id != block_id::kEntityParamsAlt) continue;
            if (geometry != nullptr && u32(block.payload(map), 0) == entity_hash) {
                return pickup_silhouette(decode_gfx(geometry->whole(map), [](int) { return 1; }));
            }
            geometry = nullptr;
        }
    }
    return {};
}

}  // namespace nf
