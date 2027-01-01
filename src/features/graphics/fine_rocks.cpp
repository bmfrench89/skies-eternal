/*
 * fine_rocks: the stones of --rocks, drawn by the GPU from meshes of its own (docs/rocks.md).
 *
 * rocks.c decides what stones there are and where. It hands them over at the place in the tick where
 * the game draws the model they stand for, as a group under one matrix, and they are drawn there into
 * the scene, with its depth, projection and fog. The meshes and the grain (rock_shapes.cpp) are made
 * once on the shader thread and stay on the GPU, so a stone costs the game thread its 64 bytes and
 * nothing goes through aurora's vertex buffer, whose 8 MB held the earlier stones to plain ones.
 *
 * The ship pushes a sheet's stones out of its way, and they drift back behind it (Wake): only in the picture, since
 * the game never ran into the pebbles they stand for.
 *
 * With --fps each group marks its place in the tick's GX stream, and a picture replayed between ticks
 * draws it again there, its matrix blended from the tick before's (rocks_again).
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "look_pipelines.hpp"
#include "rock_shapes.hpp"
#include "rock_wake.hpp"
#include "../savestate/save_state.h"
#include "../worldmap/weather.hpp"

extern "C" {
#include "platform.h"
extern int skies_rocks_on, skies_rocks_fine;                /* rocks.c */
extern int skies_photo_show_everything;                     /* photo_mode.cpp: the tick a photo is taken from */
extern void *matrix_stack_base;                             /* src/engine/render/matrix.c: the view */
extern unsigned int skies_aster_wall_ambient;               /* storm.c: what --day-night leaves of white */
void skies_gx_end(void);                                    /* src/sdk/gx_draw.c */
void view_load_projection_lit_no_model(void);               /* src/engine/render/view.c */
}

namespace {

const char *const Shader =
#include "rock_shader.inc"
    ;

struct Uniforms {
    float view[12];
    float proj[4], depth[4];
    float sun[4], sun_colour[4], sky[4], ground[4], up[4];
    float fog[4], fog_range[4];
};

struct Instance {
    float rows[12];
    float size, number, light, level; /* the light, and 2 more for a grey one; the level, and half how far its own corners are out */
};
static_assert(sizeof(Instance) == 64);
static_assert(RockReach == 1.25f && RockLevels == 6); /* rock_shader.inc has both as numbers */

static_assert(IceShapes == SKIES_ICE_SHAPES && IceShapes <= RockShapes);

constexpr int Buckets = RockShapes * RockLevels;

/* A photo's tick stays while the game waits; --fps replays the last one or two. */
constexpr uint32_t Kept = 1024;
RockGroup groups[Kept];
uint32_t next_group;

/* Where a group stood when it was last drawn: by its key, and how many of that key the tick had had. */
struct Last {
    const void *key;
    int nth;
    unsigned frame;
    float matrix[12];
};
std::vector<Last> lasts;

struct Payload {
    aurora::gfx::Range uniforms, instances;
    uint32_t width, height;
    uint16_t first_shape;    /* RockShapes for ice */
    uint16_t count[Buckets]; /* instances of each level and shape from there, in that order */
};
static_assert(sizeof(Payload) <= aurora::gfx::InlineDrawPayloadSize);

/* The shader thread makes these; the render worker uses them once the look is ready. */
wgpu::ShaderModule rock_module, ice_module;
wgpu::BindGroupLayout bind_layout;
RockMeshes meshes;
std::vector<uint8_t> grain;
/* The render worker's. */
wgpu::Buffer vertices, indices;
wgpu::TextureView grain_view;
wgpu::Sampler sampler;
aurora::gfx::DrawTypeId draw_type = aurora::gfx::InvalidDrawType;

/* The sun of the last frame that had one, in the world. */
float sun_world[3] = {-0.55f, 0.62f, 0.35f}, sun_colour[3] = {1.0f, 1.0f, 1.0f}, up_world[3] = {0.0f, 1.0f, 0.0f};
bool sun_asked = false; /* a frame has ended with the look on: before that the sun is an old one, or none */

/* Rock and ice each have a shader without the other's code (2026-12-30). As one shader that asked the group which it is, a rock cost an
 * Odin 2 and an Odin 3 up to 2 ms more of the scene pass, though the ice never ran (docs/rocks.md). `kind` is rock or ice, a function
 * of rock_shader.inc. */
wgpu::ShaderModule make_module(const wgpu::Device &device, const char *kind) {
    /* What a pixel is given depends on the scene's targets: the colour, and with a look that asks for them the normals. */
    const std::string code = std::string(Shader) + "fn shade(i: Out) -> Lit { return " + kind + "(i); }\n" + R"(
@fragment fn plain(i: Out) -> @location(0) vec4f {
    return vec4f(shade(i).colour, 1.0);
}
struct Both {
    @location(0) colour: vec4f,
    @location(1) normal: vec4f,
};
@fragment fn with_normal(i: Out) -> Both {
    let lit = shade(i);
    return Both(vec4f(lit.colour, 1.0), vec4f(lit.normal * lit.clear * 0.5 + 0.5, 1.0));
}
)";
    wgpu::ShaderSourceWGSL source{};
    source.code = code.c_str();
    const wgpu::ShaderModuleDescriptor module_descriptor{.nextInChain = &source, .label = "skies rocks"};
    return device.CreateShaderModule(&module_descriptor);
}

void make_shaders(const wgpu::Device &device) {
    rock_module = make_module(device, "rock");
    wgpu::BindGroupLayoutEntry entries[3];
    entries[0].binding = 0;
    entries[0].visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment;
    entries[0].buffer.type = wgpu::BufferBindingType::Uniform;
    entries[1].binding = 1;
    entries[1].visibility = wgpu::ShaderStage::Fragment;
    entries[1].texture.sampleType = wgpu::TextureSampleType::Float;
    entries[1].texture.viewDimension = wgpu::TextureViewDimension::e3D;
    entries[2].binding = 2;
    entries[2].visibility = wgpu::ShaderStage::Fragment;
    entries[2].sampler.type = wgpu::SamplerBindingType::Filtering;
    const wgpu::BindGroupLayoutDescriptor layout_descriptor{
        .label = "skies rocks", .entryCount = std::size(entries), .entries = entries};
    bind_layout = device.CreateBindGroupLayout(&layout_descriptor);
    make_rock_meshes(meshes);
    grain = make_rock_grain();
}

wgpu::RenderPipeline make_pipeline(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout, const wgpu::ShaderModule &module) {
    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies rocks", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);
    static const wgpu::VertexAttribute vertex_attributes[] = {
        {.format = wgpu::VertexFormat::Float32x3, .offset = 0, .shaderLocation = 0},
        {.format = wgpu::VertexFormat::Snorm8x4, .offset = 12, .shaderLocation = 1},
        {.format = wgpu::VertexFormat::Snorm16x4, .offset = 16, .shaderLocation = 6},
        {.format = wgpu::VertexFormat::Snorm8x4, .offset = 24, .shaderLocation = 7},
    };
    static const wgpu::VertexAttribute instance_attributes[] = {
        {.format = wgpu::VertexFormat::Float32x4, .offset = 0, .shaderLocation = 2},
        {.format = wgpu::VertexFormat::Float32x4, .offset = 16, .shaderLocation = 3},
        {.format = wgpu::VertexFormat::Float32x4, .offset = 32, .shaderLocation = 4},
        {.format = wgpu::VertexFormat::Float32x4, .offset = 48, .shaderLocation = 5},
    };
    const wgpu::VertexBufferLayout buffers[] = {
        {.stepMode = wgpu::VertexStepMode::Vertex, .arrayStride = sizeof(RockVertex),
         .attributeCount = std::size(vertex_attributes), .attributes = vertex_attributes},
        {.stepMode = wgpu::VertexStepMode::Instance, .arrayStride = sizeof(Instance),
         .attributeCount = std::size(instance_attributes), .attributes = instance_attributes},
    };
    wgpu::ColorTargetState targets[aurora::gfx::MaxColorAttachments];
    bool normals = false;
    for (uint32_t i = 0; i < layout.colorAttachmentCount; i++) {
        const bool normal = i == 1 && layout.colorAttachments[i].semantic == aurora::gfx::ColorAttachmentSemantic::Normal;
        normals |= normal;
        targets[i].format = layout.colorAttachments[i].format;
        targets[i].writeMask = i == aurora::gfx::SceneColorAttachmentIndex || normal ? wgpu::ColorWriteMask::All
                                                                                    : wgpu::ColorWriteMask::None;
    }
    const wgpu::FragmentState fragment{.module = module,
                                       .entryPoint = normals ? "with_normal" : "plain",
                                       .targetCount = layout.colorAttachmentCount,
                                       .targets = targets};
    const wgpu::DepthStencilState depth{
        .format = layout.depthStencilFormat,
        .depthWriteEnabled = wgpu::OptionalBool::True,
        .depthCompare = aurora::gfx::uses_reversed_z() ? wgpu::CompareFunction::GreaterEqual : wgpu::CompareFunction::LessEqual,
    };
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies rocks",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs", .bufferCount = std::size(buffers), .buffers = buffers},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleList,
                      .frontFace = wgpu::FrontFace::CCW,
                      .cullMode = wgpu::CullMode::Back},
        .depthStencil = &depth,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    return device.CreateRenderPipeline(&descriptor);
}

wgpu::RenderPipeline make_rock_pipeline(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    return make_pipeline(device, layout, rock_module);
}
void make_ice_shader(const wgpu::Device &device) { ice_module = make_module(device, "ice"); }
wgpu::RenderPipeline make_ice_pipeline(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    return make_pipeline(device, layout, ice_module);
}

/* The ice's come after the rocks', whose bind layout they use: looks are asked for in this order. */
LookPipelines pipelines("rocks", skies_fine_rocks_enabled, make_shaders, make_rock_pipeline);
LookPipelines ice_pipelines("the rocks' ice", skies_fine_rocks_enabled, make_ice_shader, make_ice_pipeline);

wgpu::Buffer filled(const wgpu::Device &device, const wgpu::Queue &queue, const char *label, wgpu::BufferUsage usage,
                    const void *data, size_t size) {
    const wgpu::BufferDescriptor descriptor{.label = label, .usage = usage | wgpu::BufferUsage::CopyDst, .size = (size + 3) & ~size_t(3)};
    wgpu::Buffer buffer = device.CreateBuffer(&descriptor);
    queue.WriteBuffer(buffer, 0, data, size & ~size_t(3)); /* every index count here is even */
    return buffer;
}

/* The meshes and the grain, sent to the GPU at the first draw. Render worker. */
void make_resources(const wgpu::Device &device, const wgpu::Queue &queue) {
    vertices = filled(device, queue, "skies rock corners", wgpu::BufferUsage::Vertex, meshes.vertices.data(),
                      meshes.vertices.size() * sizeof(RockVertex));
    indices = filled(device, queue, "skies rock faces", wgpu::BufferUsage::Index, meshes.indices.data(),
                     meshes.indices.size() * sizeof(uint16_t));
    uint32_t levels = 1;
    while (RockGrainSize >> levels != 0) {
        levels++;
    }
    const wgpu::TextureDescriptor texture_descriptor{
        .label = "skies rock grain",
        .usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst,
        .dimension = wgpu::TextureDimension::e3D,
        .size = {RockGrainSize, RockGrainSize, RockGrainSize},
        .format = wgpu::TextureFormat::RGBA8Unorm,
        .mipLevelCount = levels,
    };
    const wgpu::Texture texture = device.CreateTexture(&texture_descriptor);
    std::vector<uint8_t> level = std::move(grain);
    for (uint32_t l = 0, size = RockGrainSize; l < levels; l++, size /= 2) {
        const wgpu::TexelCopyTextureInfo to{.texture = texture, .mipLevel = l};
        const wgpu::TexelCopyBufferLayout from{.bytesPerRow = size * 4, .rowsPerImage = size};
        const wgpu::Extent3D extent{size, size, size};
        queue.WriteTexture(&to, level.data(), level.size(), &from, &extent);
        const uint32_t half = size / 2;
        std::vector<uint8_t> smaller(size_t(half) * half * half * 4);
        for (size_t i = 0; i < smaller.size(); i++) {
            const uint32_t at = uint32_t(i / 4), x = at % half * 2, y = at / half % half * 2, z = at / half / half * 2;
            uint32_t sum = 4;
            for (uint32_t k = 0; k < 8; k++) {
                sum += level[(((z + (k >> 2)) * size + y + (k >> 1 & 1)) * size + x + (k & 1)) * 4 + i % 4];
            }
            smaller[i] = uint8_t(sum / 8);
        }
        level = std::move(smaller);
    }
    grain_view = texture.CreateView();
    const wgpu::SamplerDescriptor sampler_descriptor{
        .label = "skies rock grain",
        .addressModeU = wgpu::AddressMode::Repeat,
        .addressModeV = wgpu::AddressMode::Repeat,
        .addressModeW = wgpu::AddressMode::Repeat,
        .magFilter = wgpu::FilterMode::Linear,
        .minFilter = wgpu::FilterMode::Linear,
        /* A blend of two levels costs an Odin 2 0.4 to 1.4 ms more, and few pixels of a still show it (docs/rocks.md). */
        .mipmapFilter = skies_handheld() != 0 ? wgpu::MipmapFilterMode::Nearest : wgpu::MipmapFilterMode::Linear,
    };
    sampler = device.CreateSampler(&sampler_descriptor);
}

/* Draws a group. Render worker. */
void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *data, size_t, void *) {
    Payload payload;
    memcpy(&payload, data, sizeof(payload));
    LookPipelines &built = payload.first_shape == RockShapes ? ice_pipelines : pipelines;
    if (!pipelines.shared_ready(ctx.device) || !built.shared_ready(ctx.device)) {
        return;
    }
    const wgpu::RenderPipeline pipeline = built.drawing_for(ctx.device, ctx.layout);
    if (!pipeline) {
        return;
    }
    if (!vertices) {
        make_resources(ctx.device, ctx.queue);
    }
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .buffer = ctx.uniformBuffer, .offset = payload.uniforms.offset, .size = sizeof(Uniforms)},
        {.binding = 1, .textureView = grain_view},
        {.binding = 2, .sampler = sampler},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies rocks", .layout = bind_layout, .entryCount = std::size(entries), .entries = entries};
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, ctx.device.CreateBindGroup(&descriptor));
    pass.SetVertexBuffer(0, vertices);
    pass.SetVertexBuffer(1, ctx.vertexBuffer, payload.instances.offset, payload.instances.size);
    pass.SetIndexBuffer(indices, wgpu::IndexFormat::Uint16);
    pass.SetViewport(0.0f, 0.0f, float(payload.width), float(payload.height), 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, payload.width, payload.height);
    /* The large and near ones first, so that what they hide is never shaded. */
    uint32_t first = 0;
    for (int i = 0; i < Buckets; i++) {
        if (payload.count[i] != 0) {
            const RockMeshes::Part &part = meshes.part[payload.first_shape + i % RockShapes][i / RockShapes];
            pass.DrawIndexed(part.index_count, payload.count[i], part.first_index, part.first_vertex, first);
        }
        first += payload.count[i];
    }
}

/* A direction of the world under a view's turn (3x3 rows). */
void turned(const float *turn, const float *way, float *to) {
    float length = 0.0f;
    for (int r = 0; r < 3; r++) {
        to[r] = turn[r * 3] * way[0] + turn[r * 3 + 1] * way[1] + turn[r * 3 + 2] * way[2];
        length += to[r] * to[r];
    }
    for (int r = 0; r < 3; r++) {
        to[r] /= std::sqrt(std::max(length, 1e-12f));
    }
}

/* The stones found in sight of a sheet when the tick drew it. The pictures replayed from the tick see it from nearly the same
 * place, so they draw these again under their own matrix; the game thread went through every sheet three times a tick. The loose
 * ones, that the ship pushes or that come and go round it, are looked at again for each picture, and no others: one of them in
 * sight had its whole sheet gone through again, and in a dense field every sheet has one (Odin 3, 2026-12-29). */
struct Found {
    bool good = false;
    uint64_t start; /* in found_stones, counted without end */
    uint32_t total;
    uint16_t count[Buckets];
    uint64_t loose_start; /* in found_loose, likewise */
    uint32_t loose;
};
Found found[Kept]; /* of groups[] */
constexpr uint64_t FoundMax = 1 << 16; /* 4 MB; a dense field has some 10,000 in a tick */
std::vector<Instance> found_stones;
std::vector<uint32_t> found_loose; /* their numbers in the sheet */
uint64_t found_end, found_loose_end;
constexpr float FoundWide = 0.04f, FoundNear = 20.0f; /* what is looked at past the picture's edges, as a share of it and in units */

/* Room for this many in a ring of FoundMax, in one piece; where they begin. */
uint64_t room_for(uint64_t &end, uint32_t total) {
    if (end % FoundMax + total > FoundMax) {
        end += FoundMax - end % FoundMax;
    }
    end += total;
    return end - total;
}

/* Whether a picture is seen from so near where the tick's was that no stone comes in from past those edges. */
bool sees_the_same(const RockGroup &group, const float *matrix, const float *projection) {
    if (memcmp(projection, group.projection, sizeof(group.projection)) != 0) {
        return false;
    }
    float moved = 0.0f; /* a turn moves the edge of a wide picture by twice its size */
    for (int c = 0; c < 3; c++) {
        /* The camera's place along the group's axes, whose scale is even and the same in both. */
        float by = 0.0f;
        for (int r = 0; r < 3; r++) {
            if (std::fabs(matrix[r * 4 + c] - group.now[r * 4 + c]) > FoundWide * 0.45f) {
                return false;
            }
            by += matrix[r * 4 + c] * matrix[r * 4 + 3] - group.now[r * 4 + c] * group.now[r * 4 + 3];
        }
        moved += by * by;
    }
    return moved < FoundNear * FoundNear;
}

/* Finds a group's stones in sight, by level and shape. False when there are none. `from`: what the tick found, when this is a
 * picture that sees the same; NULL to look at all of them. */
bool look_for(const RockGroup &group, const float *matrix, const float *projection, float motion, bool again, const Found *from,
              Payload &payload, const Instance *&stones, uint32_t &total) {
    /* A stone this large on the screen, as a share of half its height, has each level. */
    static const float desktop[RockLevels - 1] = {0.16f, 0.06f, 0.02f, 0.006f, 1e-6f};
    /* A handheld draws them coarser, each triangle 40 to 80 pixels large on a stone as small as its level goes. Most
     * stones are grit a few pixels wide, and theirs were most of the triangles (docs/rocks.md): 80 for 3 pixels each. */
    static const float small_screen[RockLevels - 1] = {0.24f, 0.14f, 0.08f, 0.035f, 0.016f};
    const bool handheld = skies_handheld() != 0;
    const float *const ends = handheld ? small_screen : desktop;
    constexpr float Speck = 0.0012f; /* smaller than this none is drawn: half a pixel or so of 1,080 */
    constexpr float SlideOver = 0.3f; /* 0.14 and 0.3 of it is under 0.24: a level is whole before the next begins */
    constexpr float FarSpeck = 0.003f, FarFrom = 1200.0f, FarOver = 400.0f; /* and on a handheld, past the game's own far plane */
    static std::vector<Instance> bucket[Buckets], loose_bucket[Buckets], all;
    static std::vector<uint32_t> loose;
    Found &kept = found[&group - groups];
    static std::vector<WakePart> parts;
    const SkiesFineSheet *const sheet = group.sheet;
    /* The tick's own look goes a little past the edges for the pictures replayed from it. */
    const float more = !again && sheet != nullptr ? 1.0f : 0.0f, narrow = 1.0f - more * FoundWide;
    if (!again) {
        kept.good = false;
    }
    for (int i = 0; i < Buckets; i++) {
        bucket[i].clear();
        loose_bucket[i].clear();
    }
    loose.clear();
    /* Keeps what the tick found: none, for a sheet out of sight or whose stones all are. */
    const auto keep = [&] {
        uint32_t many = 0;
        for (const std::vector<Instance> &rocks : bucket) {
            many += uint32_t(rocks.size());
        }
        if (more == 0.0f || many > FoundMax / 4 || loose.size() > FoundMax / 4) {
            return;
        }
        kept.start = room_for(found_end, many);
        kept.loose_start = room_for(found_loose_end, uint32_t(loose.size()));
        kept.total = many;
        kept.loose = uint32_t(loose.size());
        found_stones.resize(FoundMax);
        Instance *to = &found_stones[kept.start % FoundMax];
        for (const std::vector<Instance> &rocks : bucket) {
            to = std::copy(rocks.begin(), rocks.end(), to);
        }
        if (!loose.empty()) {
            found_loose.resize(FoundMax);
            memcpy(&found_loose[kept.loose_start % FoundMax], loose.data(), loose.size() * sizeof(uint32_t));
        }
        for (int i = 0; i < Buckets; i++) {
            kept.count[i] = uint16_t(bucket[i].size());
        }
        kept.good = true;
    };
    const float across = projection[0] * narrow, up = projection[5] * narrow;
    const float wide = std::sqrt(1.0f + across * across), tall = std::sqrt(1.0f + up * up);
    /* Past the far plane, where the GPU cuts everything off: in a storm --weather brings it in. */
    const float far = projection[10] < 0.0f && projection[11] < 0.0f ? projection[11] / projection[10] : 1e9f;
    float camera[3]; /* in the group's space, whose matrix turns, moves and scales evenly */
    const float scale2 = std::max(matrix[0] * matrix[0] + matrix[4] * matrix[4] + matrix[8] * matrix[8], 1e-9f);
    for (int c = 0; c < 3; c++) {
        camera[c] = -(matrix[c] * matrix[3] + matrix[4 + c] * matrix[7] + matrix[8 + c] * matrix[11]) / scale2;
    }
    const auto in_sight = [&](const float *seen, float reach) {
        const float away = -seen[2];
        reach += more * FoundNear;
        return away >= -reach && away - reach <= far && std::fabs(seen[0]) * across - away <= reach * wide &&
               std::fabs(seen[1]) * up - away <= reach * tall;
    };
    const auto place = [&](const float *at, float *seen) {
        for (int r = 0; r < 3; r++) {
            seen[r] = matrix[r * 4] * at[0] + matrix[r * 4 + 1] * at[1] + matrix[r * 4 + 2] * at[2] + matrix[r * 4 + 3];
        }
    };
    if (sheet != nullptr && from == nullptr) { /* most sheets of a field are behind the camera or beside it */
        float seen[3];
        place(sheet->middle, seen);
        if (!in_sight(seen, sheet->reach + (group.parts ? wake_furthest(sheet->largest) : 0.0f))) {
            keep();
            return false;
        }
    }
    /* `fixed`: the number of a stone that stays where it is, whose place in the picture can be kept; -1 for a loose one. */
    const auto add = [&](const SkiesFineRock &rock, int fixed) {
        const float at[3] = {rock.rows[3], rock.rows[7], rock.rows[11]};
        float seen[3];
        place(at, seen);
        float size = rock.size, share = size * projection[5] / std::max(-seen[2] - size, 1.0f), grown = 1.0f;
        if (share < Speck) {
            return;
        }
        /* A boulder is as long, wide and high as the game's: its longest half says how far it reaches. */
        float longest = sheet != nullptr ? size : 0.0f;
        for (int r = 0; r < 3 && sheet == nullptr; r++) {
            const float *const row = rock.rows + r * 4;
            longest = std::max(longest, std::sqrt(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]));
        }
        const float reach = longest * (rock.what == SKIES_ROCK_ICE ? 1.75f : RockReach), away = -seen[2];
        if (!in_sight(seen, reach)) {
            return;
        }
        /* With the camera inside it, only what sticks out in front would show, as slivers. A boulder's three halves
         * differ, so each way is measured by its own. */
        const float off[3] = {camera[0] - at[0], camera[1] - at[1], camera[2] - at[2]};
        const float off2 = off[0] * off[0] + off[1] * off[1] + off[2] * off[2];
        float inside = 1.0f;
        if (off2 < longest * longest * 1.01f) {
            inside = 0.0f;
            for (int r = 0; r < 3; r++) {
                const float *const row = rock.rows + r * 4;
                inside += off[r] * off[r] / std::max(row[0] * row[0] + row[1] * row[1] + row[2] * row[2], 1e-9f);
            }
        }
        if (fixed >= 0 && more > 0.0f && off2 <= (longest + FoundNear) * (longest + FoundNear)) {
            loose.push_back(uint32_t(fixed)); /* the camera could be inside it a moment before */
            fixed = -1;
        }
        if (inside < 1.0f) {
            return;
        }
        if (handheld && away > FarFrom) {
            /* With --weather the fields are drawn from twice as far. Out there the smallest are left out, each grown in
             * as it nears, so that none pops. */
            const float least = Speck + (FarSpeck - Speck) * std::min((away - FarFrom) / FarOver, 1.0f);
            grown = std::min((share / least - 1.0f) * 2.0f, 1.0f);
            if (grown <= 0.0f) {
                return;
            }
            size *= grown;
            share *= grown;
        }
        int level = 0;
        while (level < RockLevels - 1 && share < ends[level]) {
            level++;
        }
        Instance to;
        for (int c = 0; c < 12; c++) {
            to.rows[c] = rock.rows[c] * (c % 4 != 3 ? grown : 1.0f);
        }
        to.size = size;
        to.number = rock.number;
        to.light = rock.light + (rock.what == SKIES_ROCK_GREY ? 2.0f : 0.0f);
        /* All the way in where the level begins, so that it looks as the coarser did, and out a little nearer. */
        to.level = float(level) + (level == RockLevels - 1 ? 0.5f : 0.5f * std::min((share / ends[level] - 1.0f) / SlideOver, 1.0f));
        (fixed >= 0 ? bucket : loose_bucket)[level * RockShapes + (rock.shape & (RockShapes - 1))].push_back(to);
    };
    wake_near(group, motion, parts);
    int count = group.count;
    WakeBox pushed{}, near_pushed{}; /* where stones are pushed now, and in any picture replayed from the tick */
    float flown = 0.0f;              /* how far the ship comes between the tick's pictures */
    if (sheet != nullptr) {
        float off2 = 0.0f;
        for (int r = 0; r < 3 && !parts.empty(); r++) {
            const float off = parts[0].from[r] - sheet->middle[r], by = group.ship[r] - group.ship_before[r];
            off2 += off * off;
            flown += by * by;
        }
        flown = more * (std::sqrt(flown) + 2.0f);
        /* The ones round the ship come last, and most sheets have none in reach of it. */
        const float none = sheet->reach + NearNone + flown;
        count = parts.empty() || off2 > none * none ? sheet->always : count;
        near_pushed = pushed = wake_box(parts, sheet->largest);
        for (int r = 0; r < 3; r++) {
            near_pushed.low[r] -= flown;
            near_pushed.high[r] += flown;
        }
    }
    const auto look_at = [&](int i, bool in_reach) {
        const SkiesFineRock &strewn = group.rocks[i];
        const bool near = (strewn.shape & SKIES_ROCK_NEAR) != 0;
        const float at[3] = {strewn.rows[3], strewn.rows[7], strewn.rows[11]};
        if (near && (parts.empty() || near_none(parts[0].from, at, 0.0f, flown))) { /* the first begins at the ship */
            return;
        }
        const bool reached = in_reach && !parts.empty() && (sheet == nullptr || near_pushed.has(strewn.rows));
        if (!near && !reached) {
            add(strewn, from == nullptr ? i : -1);
            return;
        }
        if (sheet != nullptr) { /* most of those round the ship are behind the camera: a push is dear to work out */
            float seen[3];
            place(at, seen);
            if (!in_sight(seen, strewn.size * RockReach + (reached ? wake_furthest(strewn.size) : 0.0f))) {
                return;
            }
        }
        if (more > 0.0f) {
            loose.push_back(uint32_t(i));
        }
        const float share = near ? near_share(parts[0].from, strewn) : 1.0f;
        if (share <= 0.0f) {
            return;
        }
        SkiesFineRock rock = strewn;
        if (near) {
            for (int r = 0; r < 12; r++) {
                rock.rows[r] *= r % 4 != 3 ? share : 1.0f;
            }
            rock.size *= share;
        }
        if (sheet == nullptr || pushed.has(strewn.rows)) {
            const Struck struck = push_aside(parts, rock);
            SkiesFineRock chips[ChipsMax];
            for (int thrown = throw_chips(rock, struck, chips); thrown > 0; thrown--) {
                add(chips[thrown - 1], -1);
            }
        }
        add(rock, -1);
    };
    if (from != nullptr) {
        for (uint32_t i = 0; i < from->loose; i++) {
            look_at(int(found_loose[from->loose_start % FoundMax + i]), true);
        }
    } else if (sheet != nullptr && sheet->cells != nullptr) {
        /* A few dozen at a time: of the sheets in sight most stones are not, or are too small to be drawn. */
        for (const SkiesFineCell *cell = sheet->cells; cell < sheet->cells + sheet->cell_count && cell->first < count; cell++) {
            float seen[3];
            place(cell->middle, seen);
            const bool reached = !parts.empty() && near_pushed.near(cell->middle, cell->reach);
            if (!in_sight(seen, cell->reach + (reached ? wake_furthest(cell->largest) : 0.0f)) ||
                cell->largest * projection[5] < Speck * (-seen[2] - cell->reach - more * FoundNear) ||
                (cell->first >= sheet->always && near_none(parts[0].from, cell->middle, cell->reach, flown))) {
                continue;
            }
            for (int i = cell->first; i < cell->first + cell->count; i++) {
                look_at(i, reached);
            }
        }
    } else {
        for (int i = 0; i < count; i++) {
            look_at(i, true);
        }
    }
    keep();
    all.clear();
    /* The fixed and the loose of each level and shape together. */
    const Instance *fixed = from != nullptr && from->total != 0 ? &found_stones[from->start % FoundMax] : nullptr;
    for (int i = 0; i < Buckets; i++) {
        const size_t many = from != nullptr ? from->count[i] : bucket[i].size();
        if (many != 0) {
            const Instance *const first = from != nullptr ? fixed : bucket[i].data();
            all.insert(all.end(), first, first + many);
            fixed += from != nullptr ? many : 0;
        }
        all.insert(all.end(), loose_bucket[i].begin(), loose_bucket[i].end());
        payload.count[i] = uint16_t(many + loose_bucket[i].size());
    }
    stones = all.data();
    total = uint32_t(all.size());
    return total != 0;
}

uint32_t drawn_lately; /* skies_fine_rocks_drawn */

/* Queues a group's draw under a matrix (its own space to view space), leaving out the stones out of sight.
 * False when it could not be drawn; true when it was, or when none of it is in sight. */
bool submit(const RockGroup &group, const float *matrix, const float *view, const float *projection, float motion, bool again) {
    const Found &kept = found[&group - groups];
    const aurora::gfx::RenderTargetLayout layout = aurora::gfx::scene_render_target_layout();
    if (aurora::gfx::is_offscreen() || layout.colorAttachmentCount == 0 || projection[0] == 0.0f || projection[5] == 0.0f) {
        return false;
    }
    if (group.count == 0) {
        return true;
    }
    Payload payload{};
    const Instance *stones = nullptr;
    uint32_t total = 0;
    const bool same = again && kept.good && found_end - kept.start <= FoundMax && found_loose_end - kept.loose_start <= FoundMax &&
                      sees_the_same(group, matrix, projection);
    const bool ice = group.rocks[0].what == SKIES_ROCK_ICE;
    payload.first_shape = ice ? RockShapes : 0;
    if (same && kept.loose == 0) {
        if (kept.total == 0) {
            return true;
        }
        stones = &found_stones[kept.start % FoundMax];
        total = kept.total;
        memcpy(payload.count, kept.count, sizeof(payload.count));
    } else if (!look_for(group, matrix, projection, motion, again, same ? &kept : nullptr, payload, stones, total)) {
        return true;
    }
    Uniforms to{};
    memcpy(to.view, matrix, sizeof(to.view));
    to.proj[0] = projection[0];
    to.proj[1] = projection[5];
    to.proj[2] = projection[2];
    to.proj[3] = projection[6];
    to.depth[0] = projection[10];
    to.depth[1] = projection[11];
    to.depth[2] = aurora::gfx::uses_reversed_z() ? 1.0f : 0.0f;
    to.depth[3] = ice ? 1.0f : 0.0f;
    turned(view, group.sun_world, to.sun);
    turned(view, group.up_world, to.up);
    to.sun[3] = 1.0f;
    static const float warm[3] = {1.75f, 1.5f, 1.15f}, above[3] = {0.66f, 0.7f, 0.76f}, below[3] = {0.4f, 0.34f, 0.28f};
    for (int c = 0; c < 3; c++) {
        to.sun_colour[c] = warm[c] * group.sun_colour[c];
        to.sky[c] = above[c] * group.ambient[c];
        to.ground[c] = below[c] * group.ambient[c];
        to.fog[c] = group.fog[3 + c];
    }
    to.fog_range[0] = group.fog[1];
    to.fog_range[1] = group.fog[2];
    to.fog_range[2] = float(int(group.fog[0]) & 7);
    to.fog_range[3] = group.dark;
    to.up[3] = group.storm;
    to.fog[3] = group.sky;
    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies rocks", .draw = draw});
    }
    payload.width = layout.colorAttachments[aurora::gfx::SceneColorAttachmentIndex].width;
    payload.height = layout.colorAttachments[aurora::gfx::SceneColorAttachmentIndex].height;
    payload.uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(&to), sizeof(to));
    payload.instances = aurora::gfx::push_verts(reinterpret_cast<const uint8_t *>(stones), total * sizeof(Instance), 4);
    if (payload.uniforms.size == 0 || payload.instances.size == 0) {
        return false;
    }
    aurora::gfx::push_custom_draw(draw_type, &payload, sizeof(payload));
    drawn_lately += total;
    return true;
}

/* A group in a picture replayed from the tick (--fps, photo mode; an aurora_replay_mark callback, game thread). */
void rocks_again(const void *data, size_t size) {
    uint32_t which;
    if (size != sizeof(which)) {
        return;
    }
    memcpy(&which, data, sizeof(which));
    const RockGroup &group = groups[which % Kept];
    float matrix[12], view[9], projection[16], move[12];
    memcpy(matrix, group.now, sizeof(matrix));
    memcpy(view, group.view, sizeof(view));
    memcpy(projection, group.projection, sizeof(projection));
    aurora_replay_picture(view, projection);
    const float motion = skies_frame_rate_step_clock()->motion;
    if (aurora_replay_picture_move(move)) {
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 4; c++) {
                matrix[r * 4 + c] = move[r * 4] * group.now[c] + move[r * 4 + 1] * group.now[4 + c] +
                                    move[r * 4 + 2] * group.now[8 + c] + (c == 3 ? move[r * 4 + 3] : 0.0f);
            }
        }
    } else if (group.paired && motion != 1.0f && !aurora_replay_stats()->cut) {
        for (int i = 0; i < 12; i++) {
            matrix[i] = group.before[i] + (group.now[i] - group.before[i]) * motion;
        }
    }
    submit(group, matrix, view, projection, group.paired && !aurora_replay_stats()->cut ? motion : 1.0f, true);
}

} // namespace

extern "C" int skies_fine_rocks_late = 0;

/* Stones drawn since it was last asked: by the clouds in each picture, which come after them (real_clouds.cpp). Game thread. */
extern "C" int skies_fine_rocks_drawn(void) { return int(std::exchange(drawn_lately, 0u)); }

/*
 * skies_fine_rocks_cells (port; --rocks, from measure_spread in rocks.c).
 * Game: none; once for each pebble sheet that stones stand for.
 * In: its stones, those there only round the ship last, and where that begins (sheet->always).
 * Out: the stones in another order, cell by cell, and the cells in the sheet; the ones round the ship are still last.
 * Side effects: takes memory for the cells, which stays.
 * Confirmed: 300 pictures of 60 made-up sheets on a PC have the same stones as without the cells (2026-12-29).
 */
extern "C" void skies_fine_rocks_cells(SkiesFineRock *rocks, int count, SkiesFineSheet *sheet) {
    constexpr int Most = 48;
    std::vector<SkiesFineCell> cells;
    std::vector<std::pair<int, int>> left;
    left.emplace_back(sheet->always, count);
    left.emplace_back(0, sheet->always);
    while (!left.empty()) {
        const auto [first, end] = left.back();
        left.pop_back();
        if (first >= end) {
            continue;
        }
        float low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
        for (int i = first; i < end; i++) {
            for (int r = 0; r < 3; r++) {
                low[r] = std::min(low[r], rocks[i].rows[r * 4 + 3]);
                high[r] = std::max(high[r], rocks[i].rows[r * 4 + 3]);
            }
        }
        if (end - first > Most) { /* in two halves, across the way they stand furthest apart */
            int axis = 0;
            for (int r = 1; r < 3; r++) {
                axis = high[r] - low[r] > high[axis] - low[axis] ? r : axis;
            }
            const int middle = (first + end) / 2;
            std::nth_element(rocks + first, rocks + middle, rocks + end, [axis](const SkiesFineRock &a, const SkiesFineRock &b) {
                return a.rows[axis * 4 + 3] < b.rows[axis * 4 + 3];
            });
            left.emplace_back(middle, end);
            left.emplace_back(first, middle);
            continue;
        }
        SkiesFineCell cell = {{(low[0] + high[0]) * 0.5f, (low[1] + high[1]) * 0.5f, (low[2] + high[2]) * 0.5f}, 0.0f, 0.0f, first, end - first};
        for (int i = first; i < end; i++) {
            float off2 = 0.0f;
            for (int r = 0; r < 3; r++) {
                const float off = rocks[i].rows[r * 4 + 3] - cell.middle[r];
                off2 += off * off;
            }
            cell.reach = std::max(cell.reach, std::sqrt(off2) + rocks[i].size * RockReach * 1.04f);
            cell.largest = std::max(cell.largest, rocks[i].size);
        }
        cells.push_back(cell);
    }
    auto *const made = static_cast<SkiesFineCell *>(malloc(cells.size() * sizeof(SkiesFineCell)));
    if (made != nullptr) {
        std::copy(cells.begin(), cells.end(), made);
    }
    sheet->cells = made;
    sheet->cell_count = made != nullptr ? int(cells.size()) : 0;
}

extern "C" int skies_fine_rocks_enabled(void) { return skies_rocks_on != 0 && skies_rocks_fine != 0; }

/* Until then the game's own are drawn. */
extern "C" int skies_fine_rocks_ready(void) { return skies_fine_rocks_enabled() && sun_asked && (skies_fast() || (pipelines.drawable() && ice_pipelines.drawable())); }

/*
 * skies_fine_rocks_draw (port; --rocks, from skies_rock_model).
 * Game: none; stones in the place of a model the game is drawing.
 * In: what tells the model from others; its stones, in the model's space (more than one must stay
 *   where they are for good, and what tells where they stand too: a picture replayed later reads them again); that, or
 *   NULL for a stone alone; the matrix from there to
 *   the view (3x4 rows). The projection and the fog are those the GPU holds.
 * Out: 1 when the group was taken, else 0: the game's own model is to be drawn.
 * Side effects: loads the 3D projection; keeps the group for the pictures replayed from the tick, marks its place in the
 *   tick's GX stream and queues its draw.
 * Confirmed: the shader and the meshes in a browser's WebGPU, then the Mac over a rock field (2026-12-25): right way
 *   out, in place and fogged, with the random stream as without.
 */
extern "C" int skies_fine_rocks_draw(const void *key, const SkiesFineRock *rocks, int count, const SkiesFineSheet *sheet, const float *matrix) {
    /* The game draws a sheet twice in a tick, at one place; a photo's tick draws everything again on purpose. */
    const unsigned frame = skies_vi_frames();
    int nth = 0; /* of this key in the tick */
    bool known = false;
    Last *last = nullptr, *old = nullptr;
    for (Last &one : lasts) {
        if (one.key != key) {
            old = frame - one.frame > 8 ? &one : old;
            continue;
        }
        known = true;
        if (one.frame == frame) {
            if (skies_photo_show_everything == 0 && memcmp(one.matrix, matrix, sizeof(one.matrix)) == 0) {
                return 1;
            }
            nth = std::max(nth, one.nth + 1);
        }
    }
    if (count <= 0) {
        return 0;
    }
    /* The game's drawer loads this only after it has asked for the model, right before the strips. Until then the GPU
     * can still hold a flat pass's, and the first stone after one was left out. */
    view_load_projection_lit_no_model();
    const uint32_t which = next_group % Kept;
    RockGroup &group = groups[which];
    if (!skies_scene_view_now(group.projection, group.fog)) {
        return 0;
    }
    next_group++;
    group.one = rocks[0];
    group.rocks = count > 1 ? rocks : &group.one; /* a single one is the caller's local, gone before a replay */
    group.count = count;
    group.sheet = count > 1 ? sheet : nullptr;
    memcpy(group.now, matrix, sizeof(group.now));
    memcpy(group.sun_world, sun_world, sizeof(sun_world));
    memcpy(group.sun_colour, sun_colour, sizeof(sun_colour));
    memcpy(group.up_world, up_world, sizeof(up_world));
    for (int c = 0; c < 3; c++) {
        group.ambient[c] = float(skies_aster_wall_ambient >> (16 - 8 * c) & 0xFF) / 255.0f;
    }
    /* The weather on it, where the clouds' pass has been and gives it none. */
    const float *const clouds = skies_fine_rocks_late != 0 ? skies_real_clouds_picture() : nullptr;
    group.storm = group.dark = group.sky = 0.0f;
    if (clouds != nullptr) {
        skies_weather_scenery(group.storm, group.dark);
        /* The scene's fog colour, which on the world map is the sky's (Params::fog, real_clouds.cpp). The GPU's own is black here. */
        group.sky = clouds[72] * 0.299f + clouds[73] * 0.587f + clouds[74] * 0.114f;
    }
    if (rocks[0].what == SKIES_ROCK_ICE && skies_real_clouds_picture() != nullptr) {
        /* In a storm the fog that hides the ice is nearer, its curve the game's: from the tornadoes, Glacia's icebergs 2,200 units
         * off were in a fifth of a fog and stood as flat pale shapes before the Dark Rift's black, while Glacia behind them was all
         * but gone (Mac, 2026-12-27, 24944dbf). */
        float storm, dark;
        skies_weather_scenery(storm, dark);
        group.fog[1] *= 1.0f - 0.38f * storm;
        group.fog[2] *= 1.0f - 0.50f * storm;
    }
    const float *const view = static_cast<const float *>(matrix_stack_base);
    for (int i = 0; i < 9; i++) {
        group.view[i] = view[i / 3 * 4 + i % 3];
    }
    /* The same group in the tick before: the game draws a picture every other field (30 a second). */
    for (size_t i = 0; known && last == nullptr && i < lasts.size(); i++) {
        last = lasts[i].key == key && lasts[i].nth == nth ? &lasts[i] : nullptr;
    }
    memcpy(group.base, view, sizeof(group.base));
    group.parts = count > 1 && ship_frame == frame;
    memcpy(group.ship, ship_at, sizeof(ship_at));
    memcpy(group.ship_before, ship_before, sizeof(ship_before));
    memcpy(group.ship_way, ship_way, sizeof(ship_way));
    group.frame = frame;
    group.wake_end = wake_end;
    group.paired = false;
    if (last != nullptr && frame - last->frame <= 4) {
        /* A jump is another place on the map, or the map come round to its other side. */
        float moved = 0.0f;
        for (int r = 0; r < 3; r++) {
            const float by = matrix[r * 4 + 3] - last->matrix[r * 4 + 3];
            moved += by * by;
        }
        group.paired = moved < 600.0f * 600.0f;
        memcpy(group.before, last->matrix, sizeof(group.before));
    }
    if (last == nullptr) {
        last = old != nullptr ? old : &lasts.emplace_back();
    }
    last->key = key;
    last->nth = nth;
    last->frame = frame;
    memcpy(last->matrix, matrix, sizeof(last->matrix));
    skies_gx_end();
    aurora_replay_mark(rocks_again, &which, sizeof(which));
    if (!submit(group, group.now, group.view, group.projection, 1.0f, false)) {
        group.count = 0; /* nor in the pictures replayed from the tick */
        last->key = nullptr; /* and its second draw this tick is asked for again */
        return 0;
    }
    return 1;
}

/*
 * skies_fine_rocks_ship (port; --rocks, from fld_aster_wall_task by skies_rocks_ship).
 * Game: none; where the ship is, each tick a pebble sheet is near.
 * In: its place in the world.
 * Out: none.
 * Side effects: lays the wake the sheets' stones keep out of; begins it again after a jump (another place, or the map
 *   come round to its other side) or two seconds without one.
 * Confirmed: tools/scene/rocks_wake_test.cpp; not yet run in the game.
 */
extern "C" void skies_fine_rocks_ship(const float *place) {
    const unsigned frame = skies_vi_frames();
    if (frame == ship_frame) {
        return;
    }
    const auto apart = [&](const float *from) {
        return std::hypot(place[0] - from[0], place[1] - from[1], place[2] - from[2]);
    };
    const bool goes_on = ship_frame != ~0u && frame - ship_frame < 120 && apart(ship_at) < 200.0f;
    memcpy(ship_before, goes_on ? ship_at : place, sizeof(ship_before));
    memcpy(ship_at, place, sizeof(ship_at));
    ship_frame = frame;
    if (!goes_on) {
        wake_end = 0;
    }
    const float moved = apart(ship_before);
    for (int r = 0; r < 3 && moved > 0.2f; r++) {
        ship_way[r] = (place[r] - ship_before[r]) / moved; /* lying still it points where it went last */
    }
    if (wake_end == 0 || apart(wake[(wake_end - 1) % WakeMax].at) >= WakeStep) {
        WakePoint &point = wake[wake_end++ % WakeMax];
        memcpy(point.at, place, sizeof(point.at));
        point.frame = frame;
    }
}

/* How wide a way the ship clears (0: none) and how many seconds it takes to close (--rocks=hole=,heal=). */
extern "C" void skies_fine_rocks_wake(float wide, float seconds) {
    hole = wide;
    heal = seconds;
}

/* A save state was loaded: no group is blended with where it stood before. */
extern "C" void skies_fine_rocks_forget(void) {
    lasts.clear();
}

/* Save states: the way the ship has cleared, which closes over some seconds, and the sun the stones are lit by, which is the
 * last frame's. */
extern "C" void skies_state_fine_rocks(SkiesState *state) {
    SKIES_STATE_VALUE(state, wake);
    SKIES_STATE_VALUE(state, wake_end);
    SKIES_STATE_VALUE(state, ship_at);
    SKIES_STATE_VALUE(state, ship_before);
    SKIES_STATE_VALUE(state, ship_way);
    SKIES_STATE_VALUE(state, ship_frame);
    SKIES_STATE_VALUE(state, sun_world);
    SKIES_STATE_VALUE(state, sun_colour);
    SKIES_STATE_VALUE(state, up_world);
    SKIES_STATE_VALUE(state, sun_asked);
}

/* A frame is over (fn_8024F194): the next one's stones are lit by its sun, where it had one. */
extern "C" void skies_fine_rocks_frame_end(void) {
    SkiesSkyFrame sky;
    sun_asked = skies_fine_rocks_enabled();
    if (!sun_asked || !skies_sky_frame(&sky)) {
        return;
    }
    for (int c = 0; c < 3; c++) {
        sun_world[c] = sky.view[c] * sky.sun_dir[0] + sky.view[4 + c] * sky.sun_dir[1] + sky.view[8 + c] * sky.sun_dir[2];
        up_world[c] = c == sky.up_axis ? sky.up_sign : 0.0f;
    }
    memcpy(sun_colour, sky.sun_colour, sizeof(sun_colour));
}
