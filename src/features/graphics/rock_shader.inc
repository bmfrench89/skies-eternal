R"(// The stones of --rocks (rock_shapes.hpp, docs/rocks.md). Rock and ice are shaders of their own (make_module, fine_rocks.cpp).
struct Group {
    view: mat3x4f,    // the group's space to view space, rows
    proj: vec4f,      // m00, m11, m02, m12 of the game's perspective
    depth: vec4f,     // m22, m23, reversed (0 or 1), ice (0 or 1)
    sun: vec4f,       // toward the sun, view space; its strength
    sunc: vec4f,      // its colour
    sky: vec4f,       // the light from above
    ground: vec4f,    // and from below
    up: vec4f,        // world up, view space; how much of a storm is on it (0: the clouds' pass sees to that)
    fog: vec4f,       // the game's fog colour; the sky's brightness, for a stone with a storm on it
    fog_range: vec4f, // where it starts and ends, and its curve (GXFogType; 0: none); how much of Valua's darkness is on it
};
@group(0) @binding(0) var<uniform> g: Group;
@group(0) @binding(1) var grain: texture_3d<f32>;
@group(0) @binding(2) var grain_sampler: sampler;

struct In {
    @location(0) at: vec3f,
    @location(1) normal: vec4f, // w: how open the place is
    @location(2) row0: vec4f,   // the stone's turn, size and place in the group
    @location(3) row1: vec4f,
    @location(4) row2: vec4f,
    @location(5) look: vec4f,   // its size in the world, its own number 0 to 1, how light it is and 2 more for a grey one, its level and half how far that is out
    @location(6) start: vec4f,   // where the corner comes from, and the coarsest level that has it (rock_shapes.hpp)
    @location(7) start_normal: vec4f,
};
struct Out {
    @builtin(position) pos: vec4f,
    @location(0) at: vec3f,     // in the stone, in world units: the grain is as fine on a large stone as on a small one
    @location(1) normal: vec3f, // the stone's space
    @location(2) open: f32,
    @location(3) seen: vec3f,   // in view space
    @location(4) @interpolate(flat) turn0: vec3f, // the stone's space to view space
    @location(5) @interpolate(flat) turn1: vec3f,
    @location(6) @interpolate(flat) turn2: vec3f,
    @location(7) @interpolate(flat) look: vec4f,
};

@vertex fn vs(v: In) -> Out {
    var o: Out;
    // The corners this level adds slide out from the coarser one's surface.
    let level = floor(v.look.w);
    let out_by = select(1.0, (v.look.w - level) * 2.0, round(v.start.w * 6.0) == level);
    let place = mix(v.start.xyz * 1.25, v.at, out_by);
    let normal = mix(v.start_normal, v.normal, out_by);
    let p = vec4f(place, 1.0);
    let world = vec4f(dot(v.row0, p), dot(v.row1, p), dot(v.row2, p), 1.0);
    let seen = world * g.view;
    o.pos = vec4f(g.proj.x * seen.x + g.proj.z * seen.z, g.proj.y * seen.y + g.proj.w * seen.z, 0.0, -seen.z);
    let z = g.depth.x * seen.z + g.depth.y;
    o.pos.z = select(z - seen.z, -z, g.depth.z > 0.5);
    let r0 = v.row0.xyz * g.view[0].x + v.row1.xyz * g.view[0].y + v.row2.xyz * g.view[0].z;
    let r1 = v.row0.xyz * g.view[1].x + v.row1.xyz * g.view[1].y + v.row2.xyz * g.view[1].z;
    let r2 = v.row0.xyz * g.view[2].x + v.row1.xyz * g.view[2].y + v.row2.xyz * g.view[2].z;
    // A normal goes by the turn with each axis's stretch divided out twice.
    let stretch = v.row0.xyz * v.row0.xyz + v.row1.xyz * v.row1.xyz + v.row2.xyz * v.row2.xyz;
    o.turn0 = r0 / stretch;
    o.turn1 = r1 / stretch;
    o.turn2 = r2 / stretch;
    o.at = place * v.look.x + v.look.y * vec3f(97.0, 57.0, 31.0);
    if (g.depth.w > 0.5) { // ice stands upright and is long: its place in the group, but for where it stands
        o.at = vec3f(dot(v.row0.xyz, place), dot(v.row1.xyz, place), dot(v.row2.xyz, place)) + v.look.y * vec3f(97.0, 57.0, 31.0);
    }
    o.normal = normal.xyz;
    o.open = normal.w;
    o.seen = seen;
    o.look = v.look;
    return o;
}

// The console's fog curves (aurora's lib/gx/shader.cpp).
fn fogged(away: f32) -> f32 {
    let f = clamp((away - g.fog_range.x) / max(g.fog_range.y - g.fog_range.x, 1.0), 0.0, 1.0);
    switch i32(g.fog_range.z) {
        case 0: { return 0.0; }
        case 4: { return 1.0 - exp2(-8.0 * f); }
        case 5: { return 1.0 - exp2(-8.0 * f * f); }
        case 6: { return exp2(-8.0 * (1.0 - f)); }
        case 7: { return exp2(-8.0 * (1.0 - f) * (1.0 - f)); }
        default: { return f; }
    }
}

struct Lit {
    colour: vec3f,
    normal: vec3f, // view space
    clear: f32,    // how much the fog leaves
};

fn held(bright: vec3f) -> vec3f {
    return select(bright, 1.0 - 0.25 * exp((0.75 - bright) * 4.0), bright > vec3f(0.75));
}

// What the clouds' pass does to the scenery in a storm (in_weather, real_clouds.cpp), for a stone drawn after it. The scene's
// fog colour stands in for the sky's, which only that pass knows.
fn stormy(colour: vec3f) -> vec3f {
    let s = g.up.w;
    let dark = g.fog_range.w;
    if (s <= 0.0 && dark <= 0.0) {
        return colour;
    }
    let weights = vec3f(0.299, 0.587, 0.114);
    let sky = g.fog.w;
    let left = pow(max(sky, 0.0), 0.6);
    let grey = mix(colour, vec3f(dot(colour, weights)), 0.42 * s);
    let dim = 0.5 * (1.0 - smoothstep(0.2, 0.7, sky));
    let l = dot(grey, weights);
    let most = 0.55 * mix(left, min(left, 0.40), dark);
    let kept = select(l, most + (l - most) * 0.25, l > most) / max(l, 1e-4);
    return grey * mix(1.0, kept, s) * mix(vec3f(1.0), mix(vec3f(0.56, 0.62, 0.71), vec3f(1.0), dim), s) *
           mix(vec3f(1.0), vec3f(0.90, 0.88, 0.94), dark);
}

fn ice(i: Out) -> Lit {
    let ripple = textureSample(grain, grain_sampler, i.at / vec3f(38.0, 80.0, 38.0));
    let frost = textureSample(grain, grain_sampler, i.at.yzx / 9.0);
    let edge = smoothstep(0.35, 0.95, i.open + (frost.a - 0.5) * 0.5);
    var n = normalize(i.normal);
    let slope = (ripple.xyz - 0.5) * 0.35 + (frost.zxy - 0.5) * (0.12 + 0.5 * edge);
    n = normalize(n - (slope - n * dot(slope, n)));
    let seen = normalize(vec3f(dot(i.turn0, n), dot(i.turn1, n), dot(i.turn2, n)));
    let eye = normalize(-i.seen);
    let facing = clamp(dot(seen, eye), 0.0, 1.0);
    let high = dot(seen, g.up.xyz);

    // Into the ice along the bent ray: cracks and clouds at three depths, each fainter, that slide past each other as one moves.
    let bent = refract(-eye, seen, 0.76);
    let into = normalize(bent.x * g.view[0].xyz + bent.y * g.view[1].xyz + bent.z * g.view[2].xyz);
    let near = textureSample(grain, grain_sampler, (i.at + into * 5.0) / 46.0).a;
    let middle = textureSample(grain, grain_sampler, (i.at.zxy + into.zxy * 16.0) / 70.0).a;
    let deep = textureSample(grain, grain_sampler, (i.at.yzx + into.yzx * 36.0) / 110.0).a;
    // A crack is a bent sheet across the ice, there in patches: bright along one side and gone within a few units of it.
    let along = vec2f(dot(i.at + into * 7.0, vec3f(0.62, 0.55, 0.56)) / 40.0 + near * 0.14,
                      dot(i.at + into * 18.0, vec3f(-0.71, 0.38, 0.59)) / 61.0 + middle * 0.16);
    let past = fract(along);
    let sheet = (1.0 - smoothstep(vec2f(0.0), vec2f(0.3, 0.4), past)) * smoothstep(vec2f(0.0), vec2f(0.05), past) *
                smoothstep(vec2f(0.42), vec2f(0.75), vec2f(middle, near));
    let cracks = sheet.x * 0.5 + sheet.y * 0.35;
    let cloud = smoothstep(0.5, 0.95, middle) * 0.35 + smoothstep(0.45, 0.9, deep) * 0.3;

    // Clear ice takes the red out of the light: deepest where one looks straight in, pale where it is thin or worn.
    var body = mix(vec3f(0.64, 0.78, 0.87), vec3f(0.35, 0.53, 0.64), facing * (1.0 - 0.6 * deep));
    body = mix(body, vec3f(0.82, 0.90, 0.94), clamp(cloud + cracks, 0.0, 1.0));
    body = mix(body, vec3f(0.80, 0.88, 0.93), edge * 0.65);
    let snow = smoothstep(0.55, 0.8, high + (frost.a - 0.5) * 0.35);
    body = mix(body, vec3f(0.93, 0.96, 1.0), snow);

    let cool = mix(g.sunc.rgb, vec3f(dot(g.sunc.rgb, vec3f(0.3, 0.5, 0.2))), 0.6);
    let toward = dot(seen, g.sun.xyz);
    let sun = mix(max(toward * 0.65 + 0.35, 0.0), max(toward, 0.0), snow * 0.6) * g.sun.w;
    var light = body * (cool * sun * 0.62 + mix(g.ground.rgb, g.sky.rgb, high * 0.5 + 0.5) * 1.1);
    // The sun behind it comes through as blue green light, and on it as a glint.
    let through = pow(max(dot(-eye, g.sun.xyz), 0.0), 3.0) * (1.0 - facing) * (1.0 - snow);
    light += vec3f(0.22, 0.52, 0.58) * cool * through * 0.6;
    let glint = pow(max(dot(seen, normalize(eye + g.sun.xyz)), 0.0), 70.0) * (1.0 - snow);
    let mirror = (0.03 + 0.97 * pow(1.0 - facing, 5.0)) * (1.0 - snow) * (1.0 - 0.6 * edge);
    light = mix(light, g.sky.rgb * 1.15, mirror * 0.6) + cool * glint * 0.5;

    var o: Lit;
    o.clear = 1.0 - fogged(-i.seen.z);
    o.colour = mix(g.fog.rgb, held(light), o.clear);
    o.normal = seen;
    return o;
}

fn rock(i: Out) -> Lit {
    // Three sizes of grain: blotches, lumps and grit. Each goes as it gets finer than a pixel, by the texture's levels.
    let blotch = textureSample(grain, grain_sampler, i.at / 90.0);
    let lump = textureSample(grain, grain_sampler, i.at.zxy / 26.0);
    let grit = textureSample(grain, grain_sampler, i.at.yzx / 5.5);
    var n = normalize(i.normal);
    let slope = (lump.yzx - 0.5) * 0.9 + (grit.zxy - 0.5) * 0.75;
    n = normalize(n - (slope - n * dot(slope, n)));
    let seen = normalize(vec3f(dot(i.turn0, n), dot(i.turn1, n), dot(i.turn2, n)));
    let high = dot(seen, g.up.xyz);

    // Rust brown in the hollows, sand on the high places and where dust would settle; or grey throughout.
    let grey = i.look.z >= 2.0;
    let stain = smoothstep(0.3, 0.68, blotch.a * 0.6 + lump.a * 0.4);
    var paint = mix(vec3f(0.27, 0.17, 0.11), vec3f(0.53, 0.39, 0.26), stain);
    paint = mix(paint, vec3f(0.68, 0.57, 0.42), smoothstep(0.35, 0.95, high) * 0.55);
    if (grey) { // bluish here, for the sunlight is warm
        paint = mix(vec3f(0.33, 0.35, 0.38), vec3f(0.66, 0.70, 0.75), stain);
        paint = mix(paint, vec3f(0.92, 0.97, 1.05), smoothstep(0.35, 0.95, high) * 0.55);
    }
    paint *= (0.72 + 0.4 * lump.a + 0.5 * grit.a) * select(i.look.z, i.look.z - 2.0, grey);

    let open = clamp(i.open, 0.0, 1.0);
    let sun = max(dot(seen, g.sun.xyz) * 0.8 + 0.2, 0.0) * g.sun.w * mix(0.35, 1.0, smoothstep(0.15, 0.7, open));
    let light = g.sunc.rgb * sun + mix(g.ground.rgb, g.sky.rgb, high * 0.5 + 0.5) * open;

    var o: Lit;
    o.clear = 1.0 - fogged(-i.seen.z);
    o.colour = stormy(mix(g.fog.rgb, held(paint * light), o.clear));
    o.normal = seen;
    return o;
}
)"
