/*
 * real_clouds_tornado: a handheld's tornadoes. CardShader, at the end, draws them alone, for the ordinary march to lay among its clouds
 * (carded_march, real_clouds.cpp). It calls the functions of the march before it, which is the one march for clouds and tornadoes that a handheld had
 * until 2026-12-30 (march_lean_twist, now only for SKIES_REAL_CLOUDS=cards=0).
 *
 * It is 2.0.1's MarchShader as it was at d85f9e54, without its comments. The march there has grown quicker since, but every quicker one
 * drew wrong clouds by the tornadoes on an Odin 2 or an Odin 3, though all of them draw the same in the test scene (docs/real-clouds.md,
 * 2026-12-29). Newer here are the sizes of the noise it looks at (rough_lod, noise_lod), two halvings for four, and what march_twisters
 * works out once for each funnel. A change to how the clouds look has to be made here as well, and seen on both.
 *
 * Two parts are there twice (tornado_march): written out (//@long), and as loops that call march_span and march_layer from one place and
 * two (//@short). They draw the same. An Adreno 830 (Odin 3) takes 2.0 ms for 3.1 with the loops, and an Adreno 740 (Odin 2) 18.3 for 11.7
 * (2026-12-30, a storm flown through). Change both.
 * A handheld never has the cloud walls in this march (Payload::lean). The written out part says so with a constant: up to 0.4 ms less
 * by the tornadoes on the Odin 2, and 4.0 s to build for 5.4. The loops only ask a number, for with the constant the Odin 3 took
 * 2.27 ms for 2.07 (a32a684a).
 * All of the picture is marched with it. With march_lean's text for the samples that can meet no tornado, in a second dispatch, the picture was
 * the same and took 1.2 to 3.3 ms longer on the Odin 2 and 0.4 to 0.9 on the Odin 3 (7895fdcf).
 */
#pragma once

namespace {
const char *const TornadoMarchShader = R"(
@group(0) @binding(0) var depth_tex: texture_2d<f32>;
@group(0) @binding(1) var noise_tex: texture_3d<f32>;
@group(0) @binding(2) var noise_smp: sampler;
@group(0) @binding(3) var<uniform> p: Params;
@group(0) @binding(4) var<storage, read_write> st: State;
@group(0) @binding(5) var cloud_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(6) var dist_out: texture_storage_2d<r32float, write>;
@group(0) @binding(7) var normal_tex: texture_2d<f32>;
@group(0) @binding(8) var behind_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(9) var front_out: texture_storage_2d<rgba16float, write>;
@group(0) @binding(10) var wall_tex: texture_2d<f32>;
@group(0) @binding(11) var rift_tex: texture_2d<f32>;
fn weathered() -> bool {
    return Stormy && p.weather.y > 0.5;
}
fn rift_strength() -> f32 {
    if (!Stormy || Lean) {
        return 0.0;
    }
    return p.rift.w;
}
fn sun_breaks() -> f32 {
    if (!Stormy || Lean) {
        return 0.0;
    }
    return p.look2.w;
}
fn is_brisk() -> bool {
    return Lean || p.march.x < 40.0;
}
const RiftFar = 2600.0;
fn rift_line(at: vec2f) -> f32 {
    if (rift_strength() <= 0.0) {
        return RiftFar;
    }
    return textureSampleLevel(rift_tex, noise_smp, at / max(p.front.xy, vec2f(1.0)), 0.0).x;
}
const RiftSeen = 13000.0;
const RiftRing = 790.0;
fn rift_middle(at: vec2f) -> vec2f {
    return rift_wrapped(at - p.rift.xy);
}
fn rift_wrapped(d: vec2f) -> vec2f {
    return select(d, d - p.front.xy * round(d / max(p.front.xy, vec2f(1.0))), p.front.x > 0.0);
}
const SnowHides = 2000.0;
fn snowed_in(at: vec2f) -> f32 {
    if (p.snow.x <= 0.0) {
        return 0.0;
    }
    return smoothstep(0.0, 0.75, sqrt(p.snow.x)) * smoothstep(700.0, SnowHides, distance(at, horizontal(p.cam.xyz)));
}
fn rift_left(at: vec2f) -> f32 {
    return min(rift_strength(), 1.0 - snowed_in(at));
}
fn rift_from(at: vec2f) -> vec3f {
    if (rift_strength() <= 0.0) {
        return vec3f(1.0, 0.0, 0.0);
    }
    let d = rift_middle(at);
    let away = rift_line(at + 240.0 * sin(at.yx / vec2f(610.0, 830.0)));
    return vec3f(d, rift_left(at) * max(1.0 - smoothstep(0.2, 1.0, away / p.rift.z), 1.0 - smoothstep(0.9, 1.4, length(d) / RiftRing)));
}
fn gloom_at(at: vec2f) -> f32 {
    return max(dark_at(at), 0.92 * rift_from(at).z);
}
const RiftLight = vec3f(1.02, 0.80, 1.30);
fn storm_at(at: vec2f) -> f32 {
    let h = ragged(at);
    var s = storm_alone(h);
    if (rift_strength() > 0.0) {
        let away = rift_line(h);
        let dry = dry_at(at);
        s = max(s, rift_strength() * mix(BuiltUp * (1.0 - smoothstep(400.0, RiftFar, away)) * (1.0 - dry), 1.0, 1.0 - smoothstep(450.0, mix(1150.0, 700.0, dry), away)));
    }
    return s;
}
fn dry_at(at: vec2f) -> f32 {
    return 1.0 - smoothstep(0.55 * p.heat.w, max(p.heat.w, 1.0), length(rift_wrapped(at - p.heat.yz)) + step(p.heat.w, 0.0));
}
const Ragged = 620.0;
fn ragged(at: vec2f) -> vec2f {
    return at + 430.0 * sin(at.yx / vec2f(710.0, 930.0) + vec2f(1.0, 2.6)) + 190.0 * sin(at.yx / vec2f(233.0, 287.0));
}
fn twisting() -> bool {
    return weathered() && p.ceiling.w > 0.0;
}
fn twister_cloud(h: vec2f) -> f32 {
    return p.ceiling.w * (1.0 - smoothstep(0.6, 1.0, distance(h, p.ceiling.xy) / p.ceiling.z));
}
fn storm_alone(h: vec2f) -> f32 {
    var s = p.weather.z;
    for (var i = 0; i < 3; i++) {
        let c = p.storms[i];
        if (c.w > 0.0) {
            var d = h - c.xy;
            if (p.front.x > 0.0) {
                d -= p.front.xy * round(d / p.front.xy);
            }
            let away = length(d);
            let built = 1.0 - smoothstep(0.55 * c.z, c.z + BuildUp, away);
            s = max(s, c.w * mix(BuiltUp * built, 1.0, 1.0 - smoothstep(0.6, 1.0, away / c.z)));
        }
    }
    if (twisting()) {
        s = max(s, twister_cloud(h));
    }
    return s;
}
fn storm_near(o: vec2f, along: vec2f, t0: f32, t1: f32, reach: f32) -> f32 {
    var near = 0.0;
    let flat2 = max(dot(along, along), 1e-6);
    for (var i = 0; i < 3; i++) {
        let c = p.storms[i];
        if (c.w <= 0.0) {
            continue;
        }
        var d = c.xy - o;
        var images = 1;
        if (p.front.x > 0.0) {
            d -= p.front.xy * round(d / p.front.xy);
            images = 4;
        }
        for (var k = 0; k < images; k++) {
            let to = d + select(vec2f(0.0), sign(along), vec2<bool>((k & 1) != 0, (k & 2) != 0)) * p.front.xy;
            let away = length(to - along * clamp(dot(to, along) / flat2, t0, t1));
            near = max(near, 1.0 - smoothstep(c.z + reach, c.z + reach + 900.0, away));
        }
    }
    if (twisting()) {
        let c = p.ceiling;
        let to = c.xy - o;
        let away = length(to - along * clamp(dot(to, along) / flat2, t0, t1));
        near = max(near, 1.0 - smoothstep(c.z + Ragged, c.z + Ragged + 900.0, away));
    }
    return near;
}
fn rift_near(o: vec2f, along: vec2f, t0: f32, t1: f32) -> f32 {
    var near = 0.0;
    if (rift_strength() > 0.0) {
        for (var k = 0; k < 6; k++) {
            let at = array<f32, 6>(0.0, 2200.0, 4600.0, 7400.0, 10400.0, 13400.0)[k] / max(length(along), 1e-3);
            near = max(near, 1.0 - smoothstep(0.7 * RiftFar, RiftFar, rift_line(o + along * clamp(at, t0, t1))));
        }
    }
    return near;
}
fn storm_shadow(at: vec2f) -> f32 {
    var s = p.weather.z;
    for (var i = 0; i < 3; i++) {
        let c = p.storms[i];
        if (c.w > 0.0) {
            var d = at + 330.0 * sin(at.yx / vec2f(910.0, 1130.0)) - c.xy;
            if (p.front.x > 0.0) {
                d -= p.front.xy * round(d / p.front.xy);
            }
            let k = 1.0 - smoothstep(0.25, 1.7, length(d) / c.z);
            s = max(s, c.w * k * k * (3.0 - 2.0 * k) * 0.9);
        }
    }
    if (rift_strength() > 0.0) {
        s = max(s, rift_strength() * (1.0 - smoothstep(300.0, 1700.0, rift_line(at + 330.0 * sin(at.yx / vec2f(910.0, 1130.0))))));
    }
    if (twisting()) {
        s = max(s, 0.8 * twister_cloud(at));
    }
    return s;
}
fn remap(v: f32, lo: f32, hi: f32) -> f32 {
    return clamp((v - lo) / max(hi - lo, 1e-5), 0.0, 1.0);
}
fn noise_coords(w: vec3f, alt: f32, per: vec2f) -> vec3f {
    let wind = vec2f(1.0, 0.35) * p.scale.w * p.depth.w;
    let h = horizontal(w) + wind;
    return vec3f(h.x / per.x, alt / (per.x * 0.5), h.y / per.y);
}
struct Layer {
    base: f32,
    top: f32,
    cover: f32,
    density: f32,
    deck: bool,
};
fn rags(w: vec3f, alt: f32) -> f32 {
    let q = noise_coords(w, alt * 0.8, p.wrap.zw * 0.5);
    let n = textureSampleLevel(noise_tex, noise_smp, vec3f(q.x, q.y + 0.71, q.z), rough_lod(p.wrap.z / 256.0));
    let m = textureSampleLevel(noise_tex, noise_smp, vec3f(q.x * 3.0, q.y * 2.0 + 0.13, q.z * 3.0), rough_lod(p.wrap.z / 768.0));
    return (n.g - 0.5) * 1.25 + (m.g - 0.5) * 0.6 + 0.5;
}
fn sunbreak(w: vec3f, alt: f32) -> vec2f {
    let lean = horizontal(p.sun.xyz) / max(dot(p.sun.xyz, p.up.xyz), 0.42);
    let h = horizontal(w) + lean * (p.front.z - alt);
    let q = h / vec2f(5600.0, 4800.0);
    let n = textureSampleLevel(noise_tex, noise_smp, vec3f(q.x, 0.53, q.y), 0.0).g +
            0.16 * (textureSampleLevel(noise_tex, noise_smp, vec3f(q.x * 4.0, 0.21, q.y * 4.0), 0.0).g - 0.5);
    let hole = smoothstep(0.63, 0.70, n);
    return vec2f(hole, smoothstep(0.54, 0.63, n) * (1.0 - hole)) * sun_breaks() * sun_ahead * min(sun_may(h), sun_may(horizontal(w)));
}
const Gold = vec3f(1.0, 0.83, 0.55);
fn sun_gap(dir: vec3f) -> vec2f {
    let up = p.up.xyz;
    let flat_sun = normalize(p.sun.xyz - up * dot(p.sun.xyz, up) + vec3f(1e-5));
    let at = normalize(flat_sun + up * 0.17);
    let off = dir - at;
    let high = dot(off, up);
    let wide = length(off - up * high);
    let a = textureSampleLevel(noise_tex, noise_smp, dir * vec3f(0.9, 1.3, 0.9) + vec3f(0.31), 0.0);
    let b = textureSampleLevel(noise_tex, noise_smp, dir * vec3f(2.9, 4.1, 2.9) + vec3f(0.77), 0.0);
    let ragged = (a.g - 0.5) * 0.36 + (b.g - 0.5) * 0.09;
    let open = 1.0 - smoothstep(0.03, 0.25, length(vec2f(wide * 0.55, high * 1.25)) + ragged);
    return vec2f(open * sun_breaks() * p.weather.x * sun_ahead, length(off));
}
const RagsBelow = 450.0;
var<private> rough_there: f32 = 0.5;
fn density(at: vec3f, alt: f32, slab_of: Layer, cheap: bool, storm: f32) -> f32 {
    var l = slab_of;
    let w = at;
    if (weathered() && !l.deck) {
        l.top = mix(p.cu.y, p.front.w, storm);
        if (alt >= l.top || alt <= mix(p.cu.x, p.front.z - 700.0, storm)) {
            return 0.0;
        }
        var rough = 0.35;
        if (storm > 0.0) {
            if (!cheap) {
                rough_there = rags(w, alt);
            }
            rough = rough_there;
        }
        l.base = max(mix(p.cu.x, p.front.z + 900.0 * (rough - 0.35), storm), slab_of.base);
        l.cover = mix(l.cover, mix(1.0, 0.70, clamp((alt - l.base) / (l.top - l.base), 0.0, 1.0)), storm);
        l.density *= 1.0 + 1.4 * storm;
        if (alt <= l.base || alt >= l.top) {
            return 0.0;
        }
    }
    let hf = clamp((alt - l.base) / (l.top - l.base), 0.0, 1.0);
    let wq = noise_coords(w, 0.0, p.wrap.zw);
    let weather = textureSampleLevel(noise_tex, noise_smp, vec3f(wq.x, 0.37, wq.z), rough_lod(p.wrap.z / 128.0));
    var cover = clamp(l.cover + (weather.g - 0.5) * 1.4, 0.0, 1.0);
    var profile: f32;
    if (l.deck) {
        profile = smoothstep(0.0, 0.05, hf) * smoothstep(1.0, 0.55, hf);
        cover = mix(1.0, cover, smoothstep(0.3, 0.8, hf));
    } else {
        profile = smoothstep(0.0, 0.08, hf) * smoothstep(1.0, 0.35, hf);
    }
    if (profile <= 1.0 - cover) {
        return 0.0;
    }
    let q = noise_coords(w, alt, p.wrap.xy);
    let n = textureSampleLevel(noise_tex, noise_smp, q, rough_lod(p.wrap.x / 128.0));
    let fbm = n.g * 0.625 + n.b * 0.25 + n.a * 0.125;
    let shape = remap(n.r, fbm - 1.0, 1.0);
    var dens = remap(shape * profile, 1.0 - cover, 1.0) * cover;
    if (cheap || dens <= 0.0) {
        return dens * l.density;
    }
    let dq = q * p.scale.y + vec3f(0.0, 0.0, p.depth.w * 0.002);
    let d = textureSampleLevel(noise_tex, noise_smp, dq, noise_lod(p.wrap.x / (128.0 * p.scale.y)));
    let hfbm = d.g * 0.625 + d.b * 0.25 + d.a * 0.125;
    let erode = mix(hfbm, 1.0 - hfbm, clamp(hf * 6.0, 0.0, 1.0));
    dens = remap(dens, erode * p.misc.z, 1.0);
    return dens * l.density;
}
fn hg(c: f32, g: f32) -> f32 {
    let g2 = g * g;
    return (1.0 - g2) / (12.566 * pow(1.0 + g2 - 2.0 * g * c, 1.5));
}
fn to_side() -> vec3f {
    let a = abs(p.up.xyz);
    return select(vec3f(0.8, 0.0, 0.6), select(vec3f(0.8, 0.6, 0.0), vec3f(0.0, 0.8, 0.6), a.x > 0.5), a.y < 0.5);
}
struct Result {
    colour: vec3f,
    trans: f32,
    dist: f32,
    weight: f32,
    storm: f32,
    front: vec2f,
};
fn lightning(w: vec3f, dens: f32) -> vec3f {
    var sum = 0.0;
    for (var k = 0; k < 2; k++) {
        let s = p.strikes[k];
        if (s.at.w > 0.0) {
            let d = distance(w, s.at.xyz) / s.form.w;
            sum += s.at.w * (exp(-1.9 * d) * 1.1 + 0.7 * exp(-9.0 * d * d));
        }
    }
    return Lightning * sum * mix(1.2, 0.5, clamp(dens, 0.0, 1.0));
}
var<private> share_of_steps: f32 = 1.0;
fn march_layer(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_in: f32, t_out: f32, whole_in: f32, l: Layer, jitter: f32,
               res_in: Result) -> Result {
    var r = res_in;
    var t0 = t_in;
    var t1 = t_out;
    var whole = whole_in;
    if (t1 <= t0 || r.trans < 0.01) {
        return r;
    }
    let weather = weathered();
    let tall = weather && !l.deck;
    var close = 0.0;
    if (tall) {
        close = select(max(storm_near(horizontal(o), horizontal(dir), t0, t1, BuildUp + 620.0), rift_near(horizontal(o), horizontal(dir), t0, t1)), 1.0, p.weather.z > 0.0);
        if (close <= 0.0) {
            let own = slab(alt0, dir_up, p.cu.x, p.cu.y, t1);
            t0 = max(t0, own.x);
            t1 = own.y;
            whole = t1 - t0;
            if (t1 <= t0) {
                return r;
            }
        }
    }
    let brisk = is_brisk();
    let breaks = weather && sun_breaks() > 0.0;
    var gap = vec2f(0.0, 9.0);
    if (breaks) {
        gap = sun_gap(dir);
    }
    let steps = i32(p.march.x * mix(1.0, select(1.7, 1.15, brisk), close) * share_of_steps);
    var dt = whole / f32(steps);
    let sun = p.sun.xyz;
    let cos_t = dot(dir, sun);
    let phases = vec3f(1.0, 0.5, 0.25) * vec3f(mix(hg(cos_t, -0.2), hg(cos_t, 0.65), 0.7),
                                               mix(hg(cos_t, -0.1), hg(cos_t, 0.325), 0.7),
                                               mix(hg(cos_t, -0.05), hg(cos_t, 0.1625), 0.7));
    let sigma_scale = p.misc.w;
    let light_steps = i32(p.march.y);
    let thick = l.top - l.base;
    let sky = st.sky.rgb;
    let strike_t = vec2f(distance(o, p.strikes[0].at.xyz), distance(o, p.strikes[1].at.xyz));
    var storm = 0.0;
    var outside = true;
    var near_edge = 0;
    let dark_here = 0.94 * smoothstep(0.35, 0.95, gloom_at(horizontal(o)));
    if (tall) {
        dt *= mix(1.0, select(0.35, 0.80, brisk), close);
    }
    var t = t0 + dt * jitter;
    let most = select(steps, steps * 3, tall);
    for (var i = 0; i < most; i++) {
        if (t >= t1) {
            break;
        }
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        apart_there = samples_apart(t);
        if (weather) {
            storm = select(storm_at(horizontal(w)), storm_shadow(horizontal(w)), l.deck);
            storm = storm_seen(storm, t);
        }
        let dens = density(w, alt, l, false, storm);
        if (tall && dens > 0.001 && outside && storm > 0.2) {
            var before = max(t - dt, t0);
            var after = t;
            for (var k = 0; k < 2; k++) {
                let half = 0.5 * (before + after);
                let there = density(o + dir * half, alt0 + dir_up * half, l, false, storm);
                if (there > 0.001) {
                    after = half;
                } else {
                    before = half;
                }
            }
            t = after;
            outside = false;
            near_edge = select(12, 6, brisk);
            dt = min(dt, (l.top - l.base) * select(0.014, select(0.024, 0.036, t > 3500.0), brisk));
            continue;
        }
        var gloom = 0.0;
        var rift = 0.0;
        if (dens > 0.001 && p.night.w + rift_strength() > 0.0) {
            rift = rift_from(horizontal(w)).z;
            gloom = max(max(dark_at(horizontal(w)), 0.92 * rift) * (1.0 - smoothstep(10500.0, 13500.0, t)), dark_here);
        }
        var broken = vec2f(0.0);
        var thinned = 1.0;
        if (breaks && storm > 0.2) {
            broken = sunbreak(w, alt) * smoothstep(0.2, 0.8, storm);
            if (!l.deck) {
                thinned = (1.0 - broken.x) * (1.0 - gap.x) * exp(-4.0 * broken.x - 7.0 * gap.x);
                let ext = exp(-broken.x * smoothstep(p.front.z - 100.0, p.front.z + 400.0, alt) * 0.0007 * dt);
                let piece = r.trans * (1.0 - ext);
                r.colour += Gold * 1.25 * piece;
                r.dist += t * piece;
                r.weight += piece;
                r.storm += piece;
                r.trans *= ext;
            }
        }
        if (tall) {
            outside = dens <= 0.001;
            var stride = min((t1 - t0) / f32(steps) * (0.35 + 1.3 * (t - t0) / (t1 - t0)),
                            select(1e9, select(0.022 * t + 35.0, 0.045 * t + 70.0, brisk), storm > 0.2));
            if (brisk && storm <= 0.2 && alt < mix(p.cu.y, p.front.w, storm)) {
                stride = min(stride, 1.3 * (p.cu.y - p.cu.x) / max(abs(dir_up), 0.05) / p.march.x);
            }
            dt = select(stride, min(stride, (l.top - l.base) * select(0.014, select(0.024, 0.036, t > 3500.0), brisk)), near_edge > 0);
            dt *= select(1.0, 0.5, broken.x + broken.y > 0.05);
            near_edge--;
        }
        let rough = rough_there;
        if (dens > 0.001 && thinned > 1e-4) {
            let hf = clamp((alt - l.base) / thick, 0.0, 1.0);
            let dark = select(1.0 - (1.0 - storm) * (1.0 - storm), storm, l.deck);
            var share = 1.0;
            if (weather) {
                let reached = select(0.45 * smoothstep(0.55, 1.0, hf) * (1.0 - p.weather.x), 0.45, l.deck);
                share = mix(1.0, reached, dark) * (1.0 - gloom);
            }
            var od = 0.0;
            var ls = thick * 0.04;
            var lt = ls * 0.5;
            let sun_up = dot(sun, p.up.xyz);
            for (var k = 0; k < select(0, select(light_steps, 2, brisk && dark > 0.6), share > 0.001); k++) {
                let lw = w + sun * lt;
                let la = alt + sun_up * lt;
                if (la > l.top || la < l.base) {
                    break;
                }
                od += density(lw, la, l, true, storm) * ls;
                lt += ls * 1.5;
                ls *= 2.0;
            }
            let sigma = dens * sigma_scale * thinned;
            od *= sigma_scale * 0.5;
            var sunlight = dot(phases, exp(-od * vec3f(1.0, 0.4, 0.16)));
            let powder = 1.0 - exp(-sigma * 2.0 * thick * 0.02);
            var ambient = mix(sky * 0.75, mix(sky, vec3f(1.0), 0.35), hf) * p.sunc.w;
            if (weather) {
                sunlight *= share;
                ambient = mix(ambient, vec3f(storm_sky_in(gloom)) * mix(0.7, 1.1, hf) * p.sunc.w, max(dark, gloom));
            }
            var lum = (p.sunc.rgb * p.sun.w * sunlight * 12.566 * mix(0.6, 1.0, powder) + ambient) * p.look.rgb;
            if (weather) {
                var under = mix(0.22, 0.52, hf);
                if (!l.deck && dark > 0.0) {
                    let here = rough;
                    let aside = rags(w + to_side() * 260.0, alt);
                    under = clamp(0.50 - 0.34 * here + 1.5 * (aside - here), 0.10, 0.95);
                    under = mix(under, 0.70, smoothstep(0.25, 0.95, hf));
                }
                lum *= mix(vec3f(1.0), vec3f(0.86, 0.94, 1.08) * under, dark);
                lum = mix(lum, luma(lum) * mix(vec3f(0.88, 0.98, 1.16), RiftLight, rift), 0.8 * dark);
                if (!l.deck) {
                    lum = mix(lum, storm_sky_in(gloom) * vec3f(0.42, 0.50, 0.60), 0.8 * p.weather.x * (1.0 - dark));
                }
                let hidden = max(dark_at(horizontal(p.cam.xyz)) * smoothstep(900.0, 3200.0, t), dark_across(horizontal(o), horizontal(dir), t));
                lum = mix(lum, storm_sky_in(1.0) * vec3f(0.44, 0.42, 0.46), 0.92 * hidden * (1.0 - gloom));
                if (gloom > 0.0) {
                    var to = horizontal(w) - p.night.xy;
                    to -= p.front.xy * round(to / max(p.front.xy, vec2f(1.0)));
                    let below = select(1.0 - smoothstep(0.0, 0.40, hf), smoothstep(0.55, 1.0, hf), l.deck);
                    lum += Ember * gloom * (1.0 - rift) * p.night.w * below * select(0.17, 0.07, l.deck) * exp(-dot(to, to) / (1500.0 * 1500.0));
                }
                lum += lightning(w, dens);
                if (breaks) {
                    let hot = select(broken.y * (0.30 + 0.6 * powder), broken.x * (0.5 + 1.2 * sunlight), l.deck);
                    lum += Gold * hot * select(0.75, 1.0, l.deck);
                    let near = exp(-gap.y * 8.5) * p.weather.x * sun_breaks() * sun_ahead;
                    lum += mix(vec3f(0.92, 0.62, 0.52), vec3f(1.0, 0.90, 0.80), near) * near * (0.5 + 1.6 * powder);
                    if (!l.deck) {
                        lum += vec3f(1.0, 0.86, 0.66) * 1.1 * exp(-gap.y * 5.0) * smoothstep(0.05, 0.45, gap.x);
                    }
                }
            }
            let ext = exp(-sigma * dt);
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.storm += storm * piece;
            r.trans *= ext;
            r.front = select(r.front, vec2f(r.trans), vec2f(t) < strike_t);
            if (r.trans < 0.01) {
                break;
            }
        }
        t += dt;
    }
    return r;
}
const WallHalf = 45.0;
const WallSwell = 110.0;
const WallMapHalf = 6240.0;
fn walls_end() -> f32 {
    return mix(p.walls.z, min(p.walls.z, 2350.0), smoothstep(0.30, 0.57, p.snow.x));
}
fn wall_at(h: vec2f) -> vec4f {
    var d = h - p.walls.xy;
    if (p.front.x > 0.0) {
        d -= p.front.xy * round(d / p.front.xy);
    }
    let q = d / WallMapHalf;
    let out = max(abs(q.x), abs(q.y));
    var m = vec4f(400.0 + max(out - 0.985, 0.0) * WallMapHalf, 0.0, 0.0, 400.0);
    if (p.walls.w > 0.5 && out <= 0.985) {
        m = textureSampleLevel(wall_tex, noise_smp, q * 0.5 + 0.5, 0.0);
    }
    return m;
}
fn bank_away(m: vec4f, h: vec2f, alt: f32) -> f32 {
    if (m.x >= WallHalf + WallSwell) {
        return m.x - WallHalf;
    }
    let tall = textureSampleLevel(noise_tex, noise_smp, vec3f(h.x / 2400.0, 0.83, h.y / 2400.0), 0.0).g;
    let foot = m.y - 480.0;
    let top = m.z - 60.0 + 270.0 * smoothstep(0.34, 0.92, tall);
    let q = vec2f(m.x - WallHalf, abs(alt - 0.5 * (foot + top)) - 0.5 * (top - foot));
    return length(max(q, vec2f(0.0))) + min(max(q.x, q.y), 0.0);
}
fn rift_spread(alt: f32) -> vec2f {
    let up = smoothstep(130.0, 1000.0, alt);
    let down = smoothstep(-140.0, -600.0, alt);
    return vec2f(620.0 * up * up + 380.0 * down * down, 1.0 + 2.6 * smoothstep(110.0, 650.0, alt));
}
fn rift_top() -> f32 {
    return mix(1500.0, 40.0, smoothstep(170.0, 330.0, dot(p.cam.xyz, p.up.xyz)));
}
fn wall_away(m: vec4f, h: vec2f, alt: f32) -> vec2f {
    if (!(rift_strength() > 0.0)) {
        return vec2f(bank_away(m, h, alt), 0.0);
    }
    let pale = bank_away(m, h, alt);
    let line = rift_line(h);
    let out = distance(h, horizontal(p.cam.xyz));
    let middle = mix(line, m.w, (1.0 - smoothstep(240.0, 380.0, m.w)) * (1.0 - smoothstep(1300.0, 1900.0, out)));
    let far = smoothstep(500.0, 2200.0, out);
    let spread = rift_spread(alt) + vec2f(240.0 * far, 1.6 * far * smoothstep(650.0, 110.0, alt));
    let lean = (rift_spread(alt + 20.0).x - rift_spread(alt - 20.0).x) / 40.0;
    let side = (middle - WallHalf - spread.x + 90.0 * dry_at(h)) / sqrt(1.0 + lean * lean);
    let top = rift_top();
    let q = vec2f(side, abs(alt - 0.5 * (top - 900.0)) - 0.5 * (top + 900.0));
    let black = (length(max(q, vec2f(0.0))) + min(max(q.x, q.y), 0.0)) / spread.y;
    return select(vec2f(pale, 0.0), vec2f(black, 1.0), black < pale);
}
fn wisps(q: vec3f, near: f32) -> f32 {
    if (near <= 0.0) {
        return 0.0;
    }
    let n = textureSampleLevel(noise_tex, noise_smp, q / 75.0 + vec3f(0.61, 0.13, 0.29), 0.0);
    return ((n.g - 0.5) * 26.0 + (n.b - 0.5) * 13.0 + (n.a - 0.5) * 7.0) * near;
}
fn rift_wall(w: vec3f, alt: f32, away: f32, cheap: bool, near: f32) -> vec3f {
    let h = horizontal(w);
    let q = vec3f(h.x, 1.3 * (alt - p.depth.w * 6.0), h.y);
    let bent = textureSampleLevel(noise_tex, noise_smp, q / 2400.0, 0.0);
    let large = textureSampleLevel(noise_tex, noise_smp, q / 1200.0 + 0.11 * (bent.gba - 0.5), 0.0);
    var skin = (large.r - 0.55) * 190.0 + (large.g - 0.5) * 230.0 + (bent.g - 0.5) * 90.0;
    var fine = 0.0;
    if (!cheap) {
        let small = textureSampleLevel(noise_tex, noise_smp, q / 300.0 + vec3f(0.37) + 0.16 * (large.gba - 0.5), 0.0);
        fine = mix(1.0, 0.45, clamp(-near, 0.0, 1.0)) * ((small.g - 0.5) * 70.0 + (small.b - 0.5) * 34.0 + (small.a - 0.5) * 16.0) + wisps(w, near);
    }
    skin = max(max(skin, -6.0) + fine, -8.0);
    let d = rift_from(h).xy;
    for (var i = 0; i < 2; i++) {
        let eye = p.eyes[i];
        if (eye.w > 0.0) {
            let to = w - eye.xyz;
            let out = normalize(vec3f(eye.x - p.rift.x, 0.0, eye.z - p.rift.y));
            let ahead = max(dot(to, out), 0.0);
            let off = length(to - out * ahead) / (1.0 + 0.0022 * ahead);
            if (off < eye.w * 3.0 && ahead < 1000.0) {
                let mouth = 1.0 - smoothstep(500.0, 1000.0, ahead);
                let side = normalize(vec3f(-d.y, 0.0, d.x));
                let round = atan2(alt - eye.y, dot(to, side)) / 6.2831853;
                let arm = textureSampleLevel(noise_tex, noise_smp,
                                             vec3f(round * 3.0 - log2(max(off, 8.0)) * 0.55 + p.depth.w * 0.03, 0.4, off / 900.0), 0.0);
                skin += mouth * (arm.g - 0.5) * 240.0 * smoothstep(3.0, 1.8, off / eye.w) * smoothstep(0.9, 1.5, off / eye.w);
                skin -= mouth * 760.0 * smoothstep(1.75, 1.0, off / eye.w);
            }
        }
    }
    skin = min(skin, WallSwell);
    return vec3f(smoothstep(0.0, mix(42.0, 14.0, max(near, 0.0)), skin - away), skin, fine);
}
fn wall_density(w: vec3f, alt: f32, off: vec2f, cheap: bool, near: f32) -> vec3f {
    let away = off.x;
    if (away > WallSwell) {
        return vec3f(0.0);
    }
    let h = horizontal(w);
    if (off.y > 0.5) {
        return rift_wall(w, alt, away, cheap, near);
    }
    let rise = p.depth.w * 2.2;
    let q = vec3f(h.x, alt - rise, h.y);
    let large = textureSampleLevel(noise_tex, noise_smp, q / 1200.0, 0.0);
    var skin = max((large.r - 0.55) * 210.0 + (large.g - 0.5) * 210.0, -6.0);
    var fine = 0.0;
    if (!cheap) {
        let small = textureSampleLevel(noise_tex, noise_smp, q / 300.0 + vec3f(0.37), 0.0);
        fine = (small.g - 0.5) * 46.0 + (small.b - 0.5) * 28.0 + (small.a - 0.5) * 14.0 + wisps(q, near);
        if (near < 0.0) {
            let middling = textureSampleLevel(noise_tex, noise_smp, q / 600.0 + vec3f(0.13, 0.71, 0.29), 0.0);
            fine = mix(fine, max(0.25 * fine + (middling.g - 0.5) * 80.0 + (middling.b - 0.5) * 34.0, -12.0), min(-near, 1.0));
        }
    }
    skin = min(skin + fine, WallSwell);
    return vec3f(smoothstep(0.0, mix(42.0, 14.0, max(near, 0.0)), skin - away), skin, fine);
}
const SwirlLayers = 5;
fn swirl(o: vec3f, dir: vec3f, eye: vec4f, layer: i32, t: ptr<function, f32>) -> vec4f {
    let k = f32(layer);
    let out = normalize(vec3f(eye.x - p.rift.x, 0.0, eye.z - p.rift.y));
    let facing = dot(dir, out);
    if (facing > -0.05) {
        return vec4f(0.0);
    }
    let middle = eye.xyz - out * (k * 0.24 * eye.w - 20.0);
    *t = dot(middle - o, out) / facing;
    let to = o + dir * *t - middle;
    let q = vec2f(dot(to, vec3f(-out.z, 0.0, out.x)), to.y) / (eye.w * (1.25 - 0.13 * k));
    let l = length(q);
    if (l >= 1.0 || *t <= 0.0) {
        return vec4f(0.0);
    }
    let turn = atan2(q.y, q.x) / 6.2831853 - p.depth.w * 0.105 * (0.55 + 0.15 * k) + 0.16 * log2(max(l, 0.02));
    let n = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 3.0, 0.17 + 0.23 * k, l * 0.35 - p.depth.w * 0.02), 0.0);
    let m = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 9.0, 0.61 + 0.19 * k, l * 0.8), 0.0);
    let feather = smoothstep(0.42, 0.78, n.g * 0.62 + m.g * 0.38 + 0.10 * (1.0 - l));
    let ring = smoothstep(0.10, 0.30, l) * (1.0 - smoothstep(0.45, 1.0, l + 0.35 * (0.5 - n.b)));
    return vec4f(mix(vec3f(0.60, 0.58, 0.76), vec3f(0.97, 0.97, 1.0), feather) * (0.95 - 0.10 * k), 0.85 * feather * ring);
}
fn rift_glow(w: vec3f) -> vec3f {
    let h = horizontal(w);
    let cell = floor(h / 2400.0);
    let of_cell = fract(sin(dot(cell, vec2f(12.9898, 78.233))) * 43758.5453);
    let clock = p.depth.w / 6.5 + 7.0 * of_cell;
    let turn = fract(sin(vec3f(1.0, 2.0, 3.0) * (floor(clock) + 31.0 * of_cell) * 12.9898) * 43758.5453);
    let at = vec3f((cell + 0.32 + 0.36 * turn.xy) * 2400.0, 60.0 + 620.0 * turn.z);
    let to = vec3f(h, dot(w, p.up.xyz)) - at;
    let since = fract(clock) * 6.5;
    let lit = smoothstep(0.0, 0.12, since) * (exp(-3.2 * since) + 0.6 * exp(-9.0 * abs(since - 0.75)));
    return vec3f(0.46, 0.34, 0.95) * 0.85 * lit * exp(-dot(to, to) / (430.0 * 430.0));
}
var<private> black_part: f32 = 0.0;
var<private> kept_dark: f32 = 0.0;
var<private> kept_from: f32 = 0.0;
fn march_walls(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t0: f32, t1: f32, jitter: f32, res_in: Result) -> Result {
    var r = res_in;
    let sun = p.sun.xyz;
    let sun_up = dot(sun, p.up.xyz);
    let cos_t = dot(dir, sun);
    let phases = vec3f(1.0, 0.5, 0.25) * vec3f(mix(hg(cos_t, -0.2), hg(cos_t, 0.65), 0.7),
                                               mix(hg(cos_t, -0.1), hg(cos_t, 0.325), 0.7),
                                               mix(hg(cos_t, -0.05), hg(cos_t, 0.1625), 0.7));
    let flat_ray = max(sqrt(max(1.0 - dir_up * dir_up, 0.0)), 0.05);
    let strike_t = vec2f(distance(o, p.strikes[0].at.xyz), distance(o, p.strikes[1].at.xyz));
    let within = wall_density(o, alt0, wall_away(wall_at(horizontal(o)), horizontal(o), alt0), true, 0.0).x;
    let hazy = unshoulder(min(sky_toward(dir), vec3f(0.98)));
    let air = select(0.0, storm_at(horizontal(o)), weathered());
    let brisk = is_brisk();
    let end = walls_end();
    var next_sheet = array<i32, 2>(0, 0);
    var short = 0.0;
    var last = 0.0;
    var t = t0 + 8.0 * jitter;
    let most = select(165, 240, rift_strength() > 0.0);
    for (var i = 0; i < most; i++) {
        if (rift_strength() > 0.0) {
            for (var k = 0; k < 2; k++) {
                while (p.eyes[k].w > 0.0 && next_sheet[k] < SwirlLayers) {
                    var at = 1e9;
                    let sheet = swirl(o, dir, p.eyes[k], next_sheet[k], &at);
                    if (sheet.a > 0.0 && at > t) {
                        break;
                    }
                    next_sheet[k]++;
                    if (sheet.a > 0.0 && at < t1) {
                        let solid = sheet.a * smoothstep(5500.0, 3500.0, at);
                        let piece = r.trans * solid;
                        r.colour += sheet.rgb * select(vec3f(1.0), vec3f(0.40, 0.48, 0.92), k == 1) * mix(0.5, 1.0, smoothstep(60.0, 480.0, at)) * piece;
                        r.dist += at * piece;
                        r.weight += piece;
                        r.trans *= 1.0 - solid;
                        black_part += piece;
                    }
                }
            }
        }
        if (t >= t1 || r.trans < 0.01) {
            break;
        }
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        let m = wall_at(horizontal(w));
        let off = wall_away(m, horizontal(w), alt);
        let away = off.x;
        let fine = (2.2 + 0.0140 * min(t, 600.0) + 0.0080 * max(t - 600.0, 0.0)) * select(1.0, select(1.3, 1.7, brisk), off.y > 0.5);
        let inside = select(0.0, (1.0 - smoothstep(0.7, 1.0, length(rift_middle(horizontal(w))) / RiftRing)) * (1.0 - smoothstep(-150.0, 0.0, alt - rift_top())) , rift_strength() > 0.0);
        let far = max(away - WallSwell, fine);
        let stride = select(far, min(far, 120.0), inside > 0.0);
        if (inside > 0.0) {
            let smoke = smoothstep(0.38, 0.66, textureSampleLevel(noise_tex, noise_smp, w / 1200.0 + vec3f(0.0, -0.012 * p.depth.w, 0.43), 0.0).g);
            let ext = exp(-mix(0.0006, 0.0026, smoke) * inside * smoothstep(40.0, 700.0, t) * select(fine, stride, away > WallSwell));
            let piece = r.trans * (1.0 - ext);
            r.colour += storm_sky_in(1.0) * mix(0.05, 0.13, smoke) * RiftLight * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.trans *= ext;
            black_part += piece;
        }
        if (away > WallSwell) {
            last = stride + fine * jitter;
            short = 0.0;
            t += last;
            continue;
        }
        let near = 1.0 - smoothstep(250.0, 900.0, t) - select(smoothstep(1000.0, 2400.0, t), 1.6 * smoothstep(900.0, 2200.0, t), off.y > 0.5);
        let there = wall_density(w, alt, off, false, near);
        let dens = there.x;
        let depth = there.y - away;
        if (short < 0.0 && depth > 0.0 && off.y <= 0.5) {
            t -= 0.98 * last * depth / (depth - short);
            short = 0.0;
            continue;
        }
        let dt = select(fine, max(fine, 0.5 * (away - there.y)), off.y > 0.5 && dens <= 0.002);
        let seen = 1.0 - select(smoothstep(0.64 * end, end, t * flat_ray), smoothstep(0.76 * RiftSeen, 0.97 * RiftSeen, t * flat_ray), off.y > 0.5);
        let rooted = seen * smoothstep(-500.0, -200.0, alt - m.y);
        if (dens > 0.002 && select(rooted, seen, off.y > 0.5) > 0.0) {
            var od = 0.0;
            var ls = 14.0;
            var lt = 13.0;
            for (var k = 0; k < select(5, 0, off.y > 0.5); k++) {
                let lw = w + sun * lt;
                let la = alt + sun_up * lt;
                let lh = horizontal(lw);
                od += wall_density(lw, la, wall_away(wall_at(lh), lh, la), true, near).x * ls;
                lt += ls * 1.4;
                ls *= 1.9;
            }
            let sigma = dens * mix(0.045, 0.13, max(near, 0.0)) * smoothstep(14.0, 80.0, t) * select(rooted * rooted * rooted, seen, off.y > 0.5);
            od *= 0.026;
            let scattered = 12.566 * dot(phases, exp(-od * vec3f(1.0, 0.4, 0.16)));
            let bent = min(scattered, 0.85) + 0.4 * (1.0 - exp(-max(scattered - 0.85, 0.0) / 0.4));
            var sunlight = select(bent / 12.566, 0.0, off.y > 0.5);
            let hf = clamp(select((alt - m.y) / max(m.z - m.y + 200.0, 1.0), (alt + 500.0) / 1700.0, off.y > 0.5), 0.0, 1.0);
            var open = mix(0.30, 1.0, smoothstep(-80.0, 80.0, there.y)) * mix(0.66, 1.08, smoothstep(-26.0, 26.0, there.z));
            sunlight *= mix(0.28, 0.66, open);
            open = mix(open, 0.92, 0.8 * within * (1.0 - smoothstep(200.0, 700.0, t)));
            var ambient = mix(st.sky.rgb * 0.75, mix(st.sky.rgb, vec3f(1.0), 0.35), hf) * p.sunc.w * open;
            var lum: vec3f;
            var haze = hazy;
            if (weathered()) {
                let storm = storm_at(horizontal(w));
                let gloom = max(gloom_at(horizontal(w)), 0.86 * off.y * rift_strength());
                sunlight *= (1.0 - 0.9 * storm) * (1.0 - gloom);
                ambient = mix(ambient, storm_sky_in(gloom) * mix(0.32, 0.62, hf) * open * mix(vec3f(0.80, 0.94, 1.14), RiftLight, rift_from(horizontal(w)).z), max(storm, gloom));
                haze = mix(hazy, min(hazy, storm_sky_in(gloom) * vec3f(0.34, 0.38, 0.45)), max(max(storm, gloom), air));
            }
            lum = (p.sunc.rgb * p.sun.w * sunlight * 12.566 + ambient) * p.look.rgb;
            if (weathered()) {
                lum += lightning(w, dens);
                if (off.y > 0.5) {
                    lum *= mix(0.22, 0.95, smoothstep(-40.0, 95.0, there.y)) * mix(0.75, 1.15, smoothstep(-20.0, 24.0, there.z));
                    let side = w + to_side() * 85.0;
                    let beside = rift_wall(side, dot(side, p.up.xyz), away, true, near).y;
                    lum *= mix(1.0, clamp(1.0 + (there.y - there.z - beside) / 80.0, 0.45, 1.9), smoothstep(9000.0, 2500.0, t));
                    lum *= 1.0 + 0.9 * smoothstep(250.0, 1100.0, alt);
                    let spray = smoothstep(-90.0, -520.0, alt - 2.2 * (there.y - there.z - 40.0)) * smoothstep(-10.0, 90.0, there.y - there.z) * mix(0.55, 1.0, max(near, 0.0));
                    lum = mix(lum, storm_sky_in(0.0) * vec3f(0.42, 0.42, 0.54) * mix(0.45, 1.0, open), 0.6 * spray);
                    lum += rift_glow(w) * open;
                }
                for (var k = 0; k < 2; k++) {
                    if (p.eyes[k].w > 0.0) {
                        let off = distance(w, p.eyes[k].xyz) / p.eyes[k].w;
                        lum += vec3f(0.62, 0.60, 0.80) * 0.55 * open * exp(-0.9 * off * off);
                    }
                }
            }
            lum = mix(lum, haze, mix(0.55, 0.80, air) * smoothstep(0.47 * end, 0.94 * end, t * flat_ray) * (1.0 - off.y));
            lum = mix(lum, min(lum, storm_sky_in(0.6) * vec3f(0.34, 0.38, 0.45)), kept_dark * (1.0 - off.y) * step(kept_from, t));
            let ext = exp(-sigma * dt);
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.trans *= ext;
            black_part += piece * off.y;
            r.front = select(r.front, vec2f(r.trans), vec2f(t) < strike_t);
        }
        short = min(depth, 0.0);
        last = dt;
        t += dt;
    }
    return r;
}
const TwisterFoot = -460.0;
const TwisterTop = 1150.0;
fn twister_pipe(alt: f32, k: f32) -> vec3f {
    let up = clamp((alt - TwisterFoot) / (TwisterTop - TwisterFoot), 0.0, 1.0);
    let sway = p.depth.w * 0.32 + k * 2.1;
    let bend = (1.0 - up) * vec2f(sin(sway + 2.6 * up), cos(0.8 * sway + 2.1 * up)) * 0.55 +
               0.12 * vec2f(sin(sway * 1.9 + 9.0 * up), cos(sway * 1.6 + 8.0 * up)) * up * (1.0 - up) * 4.0;
    let wide = 0.20 + 0.18 * up + 0.95 * up * up * up * up + 1.25 * exp(-up * 14.0);
    return vec3f(bend, wide);
}
fn march_twisters(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t0: f32, t1: f32, jitter: f32, res_in: Result) -> Result {
    var r = res_in;
    let along = horizontal(dir);
    let flat2 = max(dot(along, along), 1e-6);
    let strike_t = vec2f(distance(o, p.strikes[0].at.xyz), distance(o, p.strikes[1].at.xyz));
    let brisk = is_brisk();
    var after = -1.0;
    let whole = p.ceiling.xy - horizontal(o);
    if (length(whole - along * clamp(dot(whole, along) / flat2, t0, t1)) > p.ceiling.z) {
        return r;
    }
    for (var n = 0; n < 10; n++) {
        var span = vec2f(1e9, 1e9);
        var which = -1;
        for (var k = 0; k < 10; k++) {
            let c = p.twisters[k];
            if (c.w <= 0.0) {
                continue;
            }
            let to = c.xy - horizontal(o);
            let middle = dot(to, along) / flat2;
            let miss = to - along * middle;
            let hold = 2.0 * c.z;
            let half2 = (hold * hold - dot(miss, miss)) / flat2;
            if (half2 > 0.0 && middle > after && middle < span.x) {
                span = vec2f(middle, sqrt(half2));
                which = k;
            }
        }
        if (which < 0) {
            break;
        }
        after = span.x;
        let start = max(span.x - span.y, t0);
        let stop = min(span.x + span.y, t1);
        if (stop <= start) {
            continue;
        }
        let c = p.twisters[which];
        let seed = f32(which);
        let near = 1.0 - smoothstep(500.0, 2500.0, span.x);
        // As at its middle: a funnel is narrow beside the storm it hangs from.
        let storm = storm_at(c.xy);
        let gloom = gloom_at(c.xy);
        let shade = storm_sky_in(gloom) * 0.60 * vec3f(0.88, 0.97, 1.08);
        let lit = mix(mix(st.sky.rgb, vec3f(1.0), 0.30) * p.sunc.w, shade, max(storm, gloom));
        let shone = p.sunc.rgb * p.sun.w * 1.15 * (1.0 - 0.9 * storm) * (1.0 - gloom);
        let sun_flat = horizontal(p.sun.xyz) / max(length(horizontal(p.sun.xyz)), 1e-3);
        let spin = p.depth.w * 1.7;
        let spun = vec2f(cos(spin), sin(spin));
        var t = start;
        var landed = false;
        for (var i = 0; i < select(72, 40, brisk); i++) {
            if (r.trans < 0.01 || t >= stop) {
                break;
            }
            apart_there = samples_apart(t);
            let w = o + dir * t;
            let alt = alt0 + dir_up * t;
            let pipe = twister_pipe(alt, seed);
            let off = horizontal(w) - c.xy - pipe.xy * c.z;
            let away = length(off);
            let wide = pipe.z * c.z;
            let fine = select(min(0.07 * wide, 26.0), 0.17 * wide, brisk);
            if (away > 1.5 * wide) {
                t += max((away - 1.45 * wide) * 0.8, fine);
                continue;
            }
            if (!landed) {
                landed = true;
                t += fine * jitter;
                continue;
            }
            let dt = fine;
            let up = clamp((alt - TwisterFoot) / (TwisterTop - TwisterFoot), 0.0, 1.0);
            let turned = vec2f(off.x * spun.x - off.y * spun.y, off.y * spun.x + off.x * spun.y);
            let heap = textureSampleLevel(noise_tex, noise_smp, vec3f(turned.x, 0.7 * alt - p.depth.w * 30.0, turned.y) / (2.1 * c.z) + vec3f(0.13 + 0.29 * seed), noise_lod(0.0328 * c.z));
            let heaped = (heap.g - 0.5) * 0.55 + (heap.b - 0.5) * 0.26;
            let skirt = exp(-up * 13.0);
            if (brisk && 0.98 + (heaped + 0.27) * mix(1.05, 1.9, skirt) <= away / wide) {
                t += dt;
                continue;
            }
            let turn = (atan2(off.y, off.x) + spin) / 6.2831853 - alt / (3.1 * c.z) + 0.30 * (heap.g - 0.5);
            let n1 = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 2.0, alt / (9.0 * c.z) - p.depth.w * 0.03, 0.31 + 0.17 * seed), noise_lod(0.08 * c.z));
            let n2 = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 5.0, alt / (3.2 * c.z) - p.depth.w * 0.09, 0.73 + away / (4.0 * c.z)), noise_lod(0.03 * c.z));
            let band = (n1.g - 0.5) * 0.66 + (n2.g - 0.5) * 0.30 + (n2.b - 0.5) * 0.12 * near + heaped;
            var skin = 0.98 + band * mix(1.05, 1.9, skirt) - away / wide;
            let edge = mix(mix(0.42, 0.60, up * up), 0.85, skirt);
            if (skin <= 0.0) {
                t += dt;
                continue;
            }
            let shred = textureSampleLevel(noise_tex, noise_smp, vec3f(turn * 9.0, alt / (1.7 * c.z) - p.depth.w * 0.16, 0.41 + away / (1.6 * c.z)), noise_lod(0.016 * c.z));
            var puff = 0.5;
            if (near > 0.0) {
                puff = mix(0.5, textureSampleLevel(noise_tex, noise_smp, vec3f(turned.x, alt - p.depth.w * 40.0, turned.y) / (0.55 * c.z) + vec3f(0.37 * seed), noise_lod(0.0086 * c.z)).g, near);
            }
            var torn = 0.60 * shred.g + 0.40 * puff;
            let close = 1.0 - smoothstep(160.0, 620.0, t);
            if (close > 0.0 && !brisk) {
                let wound = turn * 6.2831853;
                let thread = textureSampleLevel(noise_tex, noise_smp, vec3f(cos(wound) * away, 0.55 * alt - p.depth.w * 45.0, sin(wound) * away) / (0.21 * c.z) + vec3f(0.19 * seed), 0.0);
                torn += close * ((thread.g - 0.5) * 0.75 + (thread.b - 0.5) * 0.30);
            }
            skin -= 0.55 * smoothstep(0.62, 0.30, torn) * smoothstep(0.75, 0.10, skin);
            let dens = smoothstep(0.0, edge, skin) * c.w * smoothstep(1.0, 0.72, up) * smoothstep(14.0, 110.0, t);
            if (dens <= 0.002) {
                t += dt;
                continue;
            }
            let out = off / max(away, 1e-3);
            let side = 0.5 + 0.5 * dot(out, sun_flat);
            let hollow = smoothstep(-0.34, 0.30, band);
            let open = mix(0.36, 1.05, hollow) * mix(1.0, 0.55, smoothstep(0.55, 1.0, up));
            let pale = max(0.62 * smoothstep(0.0, 0.34, band + 0.5 * (torn - 0.5)), smoothstep(0.04, 0.35, skirt));
            let blue = mix(vec3f(0.42, 0.50, 0.57), vec3f(1.02, 1.04, 1.06), pale);
            let lum = (shone * side * side + lit) * open * blue * p.look.rgb + lightning(w, dens);
            let ext = exp(-dens * dt * mix(4.6, 3.4, skirt) / wide);
            let piece = r.trans * (1.0 - ext);
            r.colour += lum * piece;
            r.dist += t * piece;
            r.weight += piece;
            r.storm += 0.6 * piece;
            r.trans *= ext;
            r.front = select(r.front, vec2f(r.trans), vec2f(t) < strike_t);
            t += dt;
        }
    }
    return r;
}
fn slab(alt0: f32, dir_up: f32, lo: f32, hi: f32, reach: f32) -> vec2f {
    if (abs(dir_up) < 1e-5) {
        if (alt0 >= lo && alt0 <= hi) {
            return vec2f(0.0, reach);
        }
        return vec2f(1.0, 0.0);
    }
    let a = (lo - alt0) / dir_up;
    let b = (hi - alt0) / dir_up;
    return vec2f(max(min(a, b), 0.0), min(max(a, b), reach));
}
fn rain_shafts(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32, res_in: Result) -> Result {
    var r = res_in;
    var s = slab(alt0, dir_up, p.deck.y - 200.0, p.front.z + 300.0, min(t_hi, 14000.0));
    s.x = max(s.x, t_lo);
    if (s.y <= s.x || p.weather.w <= 0.0) {
        return r;
    }
    if (p.weather.z < 0.35 && storm_near(horizontal(o), horizontal(dir), s.x, s.y, 1300.0) <= 0.0) {
        return r;
    }
    let steps = i32(select(44.0, 16.0, is_brisk()) * share_of_steps);
    let thin = 1.0 - 0.72 * p.weather.x;
    let dt = (s.y - s.x) / f32(steps);
    var od = 0.0;
    var lit = vec3f(0.0);
    var far = 0.0;
    var dark = 0.0;
    for (var i = 0; i < steps; i++) {
        let t = s.x + (f32(i) + 0.4 + 0.2 * jitter) * dt;
        apart_there = samples_apart(t);
        let w = o + dir * t;
        let h = horizontal(w);
        let storm = storm_seen(storm_alone(ragged(h)), t) * (1.0 - rift_from(h).z);
        if (storm <= 0.0) {
            continue;
        }
        let alt = alt0 + dir_up * t;
        let lean = h + vec2f(0.22, 0.08) * (alt - p.front.z);
        let n = textureSampleLevel(noise_tex, noise_smp, vec3f(lean.x / 3300.0, p.depth.w * 0.006, lean.y / 2900.0), noise_lod(24.0));
        let piece = smoothstep(0.35, 1.0, storm) * (0.12 + smoothstep(0.30, 0.62, n.g)) * dt * 0.00042 * p.weather.w * thin;
        od += piece;
        far += t * piece;
        dark += dark_at(h) * piece;
        lit += lightning(w, 0.5) * piece;
    }
    if (od <= 1e-5) {
        return r;
    }
    let behind = smoothstep(500.0, 3000.0, r.dist / max(r.weight, 1e-3) - far / od) * r.weight * smoothstep(-0.05, 0.0, dir_up);
    let trans = exp(-od * (1.0 + 1.3 * behind));
    let pale = 1.0 - dark / od;
    let veil = storm_sky_in(1.0 - pale * pale * pale) * vec3f(0.28, 0.35, 0.44) + 0.5 * lit / od;
    r.colour = veil * (1.0 - trans) + r.colour * trans;
    r.dist = r.dist * trans + far / od * (1.0 - trans);
    r.weight = r.weight * trans + (1.0 - trans);
    r.storm = r.storm * trans + (1.0 - trans);
    r.trans *= trans;
    r.front *= sqrt(trans);
    return r;
}
fn shoulder(c: vec3f) -> vec3f {
    return (1.0 - exp(-c * 1.4)) / (1.0 - exp(-1.4));
}
fn unshoulder(c: vec3f) -> vec3f {
    return -log(1.0 - c * (1.0 - exp(-1.4))) / 1.4;
}
fn sunbeams(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32) -> vec3f {
    var s = slab(alt0, dir_up, p.deck.y - 250.0, p.front.z + 250.0, min(t_hi, 9000.0));
    if (s.y <= max(s.x, t_lo)) {
        return vec3f(0.0);
    }
    let steps = 64;
    var od = 0.0;
    var nearer = 0.0;
    var before = s.x;
    for (var i = 0; i < steps; i++) {
        let k = (f32(i) + jitter) / f32(steps);
        let t = s.x + (s.y - s.x) * k * k;
        let w = o + dir * t;
        let alt = alt0 + dir_up * t;
        let storm = storm_at(horizontal(w));
        if (storm > 0.2) {
            let high = clamp((alt - p.deck.y) / (p.front.z - p.deck.y), 0.0, 1.0);
            od += sunbreak(w, alt).x * smoothstep(0.2, 0.8, storm) * (t - before) * mix(0.45, 1.0, high) * exp(-t / 5000.0);
        }
        before = t;
        nearer = select(nearer, od, t < t_lo);
    }
    let toward = 0.62 + 0.38 * pow(max(dot(dir, p.sun.xyz), 0.0), 4.0);
    return Gold * toward * 0.85 * (exp(-nearer * 0.0019) - exp(-od * 0.0019));
}
fn in_haze(o: vec3f, dir: vec3f, res: Result, cover: f32) -> vec4f {
    if (cover <= 1e-4) {
        return vec4f(0.0);
    }
    let d = res.dist / max(res.weight, 1e-6);
    let clear = p.march.w * (1.0 + 2.2 * res.storm / max(res.weight, 1e-6)) *
                (1.0 + 3.0 * max(gloom_at(horizontal(o + dir * d)), dark_across(horizontal(o), horizontal(dir), d)) +
                 3.0 * rift_from(horizontal(o + dir * d)).z);
    let fog = 1.0 - exp(-d / clear) * (1.0 - smoothstep(0.6, 1.0, d / p.march.z));
    let c = res.colour / cover;
    let haze = select(fog, 0.0, p.look.w > 0.5);
    let sky = min(sky_toward(dir), vec3f(0.98));
    let sky_most = max(sky.r, max(sky.g, sky.b));
    let each = shoulder(mix(c, unshoulder(sky), haze));
    let w = mix(c, sky * (unshoulder(vec3f(sky_most)).x / max(sky_most, 1e-4)), haze);
    let most = max(w.r, max(w.g, w.b));
    let whole = w * (shoulder(vec3f(most)).x / max(most, 1e-4));
    return vec4f(min(mix(each, whole, min(3.0 * p.look2.y, 1.0)), vec3f(1.0)) * cover, fog);
}
var<private> banked: f32 = 0.0;
var<private> cloud_from: vec2f = vec2f(0.0);
fn march_span(o: vec3f, dir: vec3f, alt0: f32, dir_up: f32, t_lo: f32, t_hi: f32, jitter: f32) -> Result {
    var res = Result(vec3f(0.0), 1.0, 0.0, 0.0, 0.0, vec2f(1.0));
    if (weathered() && sun_breaks() > 0.0) {
        sun_ahead = sun_toward(dir);
    }
    let deck = Layer(p.deck.x, p.deck.y, p.deck.z, p.deck.w, true);
    var cu = Layer(p.cu.x, p.cu.y, p.cu.z, p.cu.w, false);
    if (weathered()) {
        cu.base = min(cu.base, p.front.z - RagsBelow);
        cu.top = max(cu.top, p.front.w);
    }
    var sd = slab(alt0, dir_up, deck.base, deck.top, t_hi);
    var sc = slab(alt0, dir_up, cu.base, cu.top, t_hi);
    sd.x = max(sd.x, t_lo);
    sc.x = max(sc.x, t_lo);
    let sd_whole = sd.y - sd.x;
    let sc_whole = sc.y - sc.x;
//@long
    var ahead = res;
    if (weathered() && (rift_strength() > 0.0 || twisting())) {
        var sw = slab(alt0, dir_up, -950.0, 1650.0, min(t_hi, RiftSeen));
        sw.x = max(sw.x, t_lo);
        if (sw.y > sw.x) {
            var walls = res;
            var to = sw.y;
            if (p.snow.x >= 0.57) {
                to = min(to, max(SnowHides, 2350.0) / max(length(horizontal(dir)), 1e-3));
            }
            if (rift_strength() > 0.0 || (!Lean && p.walls.w > 0.5)) {
                black_part = 0.0;
                walls = march_walls(o, dir, alt0, dir_up, sw.x, to, jitter, res);
                let left = rift_left(horizontal(o + dir * (walls.dist / max(walls.weight, 1e-5))));
                let shown = mix(1.0, left, clamp(black_part / max(walls.weight, 1e-5), 0.0, 1.0));
                walls.colour *= shown;
                walls.dist *= shown;
                walls.weight *= shown;
                walls.trans = 1.0 - (1.0 - walls.trans) * shown;
                walls.front = 1.0 - (1.0 - walls.front) * shown;
            }
            if (twisting()) {
                let tall = slab(alt0, dir_up, TwisterFoot, TwisterTop, sw.y);
                let wall_from = walls.dist / max(walls.weight, 1e-5);
                let twister = march_twisters(o, dir, alt0, dir_up, max(tall.x, sw.x), min(tall.y, select(sw.y, wall_from, walls.trans < 0.5)), jitter, res);
                walls.colour = twister.colour + twister.trans * walls.colour;
                walls.dist = twister.dist + twister.trans * walls.dist;
                walls.weight = twister.weight + twister.trans * walls.weight;
                walls.storm = twister.storm + twister.trans * walls.storm;
                walls.trans *= twister.trans;
                walls.front *= twister.front;
            }
            walls.trans = max(walls.trans - 0.01, 0.0) / 0.99;
            if (walls.trans < 0.999) {
                let at = walls.dist / max(walls.weight, 1e-5);
                res = march_layer(o, dir, alt0, dir_up, sd.x, min(sd.y, at), clamp(at - sd.x, 0.35 * sd_whole, sd_whole), deck, jitter, res);
                res = march_layer(o, dir, alt0, dir_up, sc.x, min(sc.y, at), sc_whole, cu, jitter, res);
                ahead = res;
                walls.colour *= ahead.trans;
                walls.dist *= ahead.trans;
                walls.weight *= ahead.trans;
                walls.trans *= ahead.trans;
                walls.front *= ahead.front;
                res = walls;
                sd.x = max(sd.x, at);
                sc.x = max(sc.x, at);
            }
        }
    }
    if (!(Stormy && Lean) && p.walls.w > 0.5 && rift_strength() <= 0.0 && !(weathered() && twisting())) {
        var sw = slab(alt0, dir_up, -900.0, 900.0, min(t_hi, walls_end() / max(length(horizontal(dir)), 1e-3)));
        sw.x = max(sw.x, t_lo);
        if (sw.y > sw.x) {
            res = march_walls(o, dir, alt0, dir_up, sw.x, sw.y, jitter, res);
            res.trans = max(res.trans - 0.01, 0.0) / 0.99;
        }
    }
    let near = res;
    let through = res.trans;
    banked = ahead.trans - through;
    if (rift_strength() > 0.0) {
        banked *= 1.0 - smoothstep(500.0, 1200.0, near.dist / max(near.weight, 1e-5));
    }
    res = Result(vec3f(0.0), res.trans, 0.0, 0.0, 0.0, res.front);
    if (sd.x <= sc.x) {
        res = march_layer(o, dir, alt0, dir_up, sd.x, sd.y, sd_whole, deck, jitter, res);
        res = march_layer(o, dir, alt0, dir_up, sc.x, sc.y, sc_whole, cu, jitter, res);
    } else {
        res = march_layer(o, dir, alt0, dir_up, sc.x, sc.y, sc_whole, cu, jitter, res);
        res = march_layer(o, dir, alt0, dir_up, sd.x, sd.y, sd_whole, deck, jitter, res);
    }
//@short
    var ahead = res;
    var walls = res;
    var split = false;
    if (weathered() && (rift_strength() > 0.0 || twisting())) {
        var sw = slab(alt0, dir_up, -950.0, 1650.0, min(t_hi, RiftSeen));
        sw.x = max(sw.x, t_lo);
        if (sw.y > sw.x) {
            var to = sw.y;
            if (p.snow.x >= 0.57) {
                to = min(to, max(SnowHides, 2350.0) / max(length(horizontal(dir)), 1e-3));
            }
            if (rift_strength() > 0.0 || p.walls.w > 0.5) {
                black_part = 0.0;
                walls = march_walls(o, dir, alt0, dir_up, sw.x, to, jitter, res);
                let left = rift_left(horizontal(o + dir * (walls.dist / max(walls.weight, 1e-5))));
                let shown = mix(1.0, left, clamp(black_part / max(walls.weight, 1e-5), 0.0, 1.0));
                walls.colour *= shown;
                walls.dist *= shown;
                walls.weight *= shown;
                walls.trans = 1.0 - (1.0 - walls.trans) * shown;
                walls.front = 1.0 - (1.0 - walls.front) * shown;
            }
            if (twisting()) {
                let tall = slab(alt0, dir_up, TwisterFoot, TwisterTop, sw.y);
                let wall_from = walls.dist / max(walls.weight, 1e-5);
                let twister = march_twisters(o, dir, alt0, dir_up, max(tall.x, sw.x), min(tall.y, select(sw.y, wall_from, walls.trans < 0.5)), jitter, res);
                walls.colour = twister.colour + twister.trans * walls.colour;
                walls.dist = twister.dist + twister.trans * walls.dist;
                walls.weight = twister.weight + twister.trans * walls.weight;
                walls.storm = twister.storm + twister.trans * walls.storm;
                walls.trans *= twister.trans;
                walls.front *= twister.front;
            }
            walls.trans = max(walls.trans - 0.01, 0.0) / 0.99;
            split = walls.trans < 0.999;
        }
    }
    if (!(Stormy && Lean) && p.walls.w > 0.5 && rift_strength() <= 0.0 && !(weathered() && twisting())) {
        var sw = slab(alt0, dir_up, -900.0, 900.0, min(t_hi, walls_end() / max(length(horizontal(dir)), 1e-3)));
        sw.x = max(sw.x, t_lo);
        if (sw.y > sw.x) {
            res = march_walls(o, dir, alt0, dir_up, sw.x, sw.y, jitter, res);
            res.trans = max(res.trans - 0.01, 0.0) / 0.99;
        }
    }
    var near = res;
    var through = res.trans;
    let at = walls.dist / max(walls.weight, 1e-5);
    var deck_first = true;
    for (var k = select(2, 0, split); k < 4; k++) {
        if (k == 2) {
            if (split) {
                ahead = res;
                walls.colour *= ahead.trans;
                walls.dist *= ahead.trans;
                walls.weight *= ahead.trans;
                walls.trans *= ahead.trans;
                walls.front *= ahead.front;
                near = walls;
                sd.x = max(sd.x, at);
                sc.x = max(sc.x, at);
            }
            through = near.trans;
            banked = ahead.trans - through;
            if (rift_strength() > 0.0) {
                banked *= 1.0 - smoothstep(500.0, 1200.0, near.dist / max(near.weight, 1e-5));
            }
            res = Result(vec3f(0.0), near.trans, 0.0, 0.0, 0.0, near.front);
            deck_first = sd.x <= sc.x;
        }
        let before = k < 2;
        let of_deck = select((k == 2) == deck_first, k == 0, before);
        if (of_deck) {
            res = march_layer(o, dir, alt0, dir_up, sd.x, select(sd.y, min(sd.y, at), before), select(sd_whole, clamp(at - sd.x, 0.35 * sd_whole, sd_whole), before), deck, jitter, res);
        } else {
            res = march_layer(o, dir, alt0, dir_up, sc.x, select(sc.y, min(sc.y, at), before), sc_whole, cu, jitter, res);
        }
    }
//@both
    if (weathered()) {
        res = rain_shafts(o, dir, alt0, dir_up, t_lo, t_hi, jitter, res);
    }
    var beams = vec3f(0.0);
    if (weathered() && sun_breaks() > 0.0) {
        let gap = sun_gap(dir);
        let hidden = (1.0 - through) * (1.0 - clamp(black_part / max(near.weight, 1e-5), 0.0, 1.0));
        let lit_to = mix(min(t_hi, 9000.0), min(t_hi, near.dist / max(near.weight, 1e-5)), hidden);
        beams = sunbeams(o, dir, alt0, dir_up, t_lo, lit_to, jitter) * (1.0 - 0.65 * gap.x);
        let shown = p.weather.x * sun_breaks() * sun_ahead * (1.0 - hidden);
        if (t_hi >= p.march.z * 0.99) {
            beams += res.trans * (gap.x * vec3f(0.30, 0.42, 0.37) * exp(-gap.y * 1.6) +
                                  shown * vec3f(1.0, 0.97, 0.92) * exp(-pow(gap.y / 0.034, 2.0)));
        }
        beams += step(t_lo, 0.0) * shown * vec3f(1.0, 0.76, 0.62) * (0.34 * exp(-pow(gap.y / 0.045, 2.0)) + 0.42 * exp(-pow(gap.y / 0.10, 2.0)) + 0.12 * exp(-gap.y * 3.5));
    }
    cloud_from = vec2f(ahead.dist + near.dist + res.dist, ahead.weight + near.weight + res.weight);
    let cover = 1.0 - res.trans;
    if (cover <= 1e-4) {
        res.colour = beams;
        return res;
    }
    let far = in_haze(o, dir, res, through - res.trans);
    res.colour = far.rgb;
    if (p.look.w > 0.5) {
        res.colour *= 1.0 - far.a;
        res.trans = mix(res.trans, 1.0, far.a);
    }
    if (through < ahead.trans) {
        res.colour += in_haze(o, dir, near, ahead.trans - through).rgb;
    }
    if (ahead.trans < 1.0) {
        res.colour += in_haze(o, dir, ahead, 1.0 - ahead.trans).rgb;
    }
    res.colour += beams * (1.0 - res.colour);
    return res;
}
// The sample this invocation marches: with fewer than all in a picture they take turns (ResolveShader has the others).
fn sample_of(id: vec2u) -> vec2u {
    let first = vec2u(p.turn.zw);
    if (p.turn.x < 1.5) {
        return id;
    }
    if (p.turn.y < 1.5) {
        return vec2u(id.x * 2u + ((id.y + first.x) & 1u), id.y); // as a chessboard
    }
    return id * 2u + first;
}

@compute @workgroup_size(8, 8)
fn march(@builtin(global_invocation_id) turn_id: vec3u) {
    let id = vec3u(sample_of(turn_id.xy), 0u);
    let lw = u32(p.size.z);
    let lh = u32(p.size.w);
    if (id.x >= lw || id.y >= lh) {
        return;
    }
    let uv = (vec2f(id.xy) + 0.5) / p.size.zw;
    let full = clamp(vec2i(uv * p.size.xy), vec2i(0), vec2i(p.size.xy) - vec2i(1));
    let nfull = clamp(vec2i(uv * vec2f(textureDimensions(normal_tex))), vec2i(0), vec2i(textureDimensions(normal_tex)) - vec2i(1));
    var vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    var fog = 0.0;
    if (!is_sky(vd)) {
        fog = fog_of(textureLoad(normal_tex, nfull, 0));
        vd = select(vd, 1e30, lost_in(fog) >= 1.0);
    }
    textureStore(dist_out, id.xy, vec4f(vd, 0.0, 0.0, 0.0));
    if (st.seen.x < 0.5) {
        textureStore(cloud_out, id.xy, vec4f(0.0, 0.0, 0.0, 1.0));
        textureStore(behind_out, id.xy, vec4f(0.0, 0.0, 0.0, 1.0));
        textureStore(front_out, id.xy, vec4f(1.0));
        return;
    }
    let vray = view_ray(uv);
    let dir = normalize(to_world(vray));
    let scale = p.row0.w;
    let sky = is_sky(vd);
    var reach = p.march.z;
    if (!sky) {
        reach = min(reach, vd / max(-vray.z, 1e-4) / scale);
    }
    let o = p.cam.xyz;
    let up = p.up.xyz;
    let alt0 = dot(o, up);
    let dir_up = dot(dir, up);
    let frame = f32(u32(p.depth.w * 60.0) % 64u);
    let jitter = fract(52.9829189 * fract(dot(vec2f(id.xy) + frame * vec2f(5.588, 3.391), vec2f(0.06711056, 0.00583715))));
//@long
    var res = march_span(o, dir, alt0, dir_up, 0.0, reach, jitter);
    let cloud_at = min(cloud_from.x / max(cloud_from.y, 1e-5), 60000.0);
    let fine = select(banked, 0.0, is_brisk());
    var behind = vec4f(0.0, 0.0, 0.0, 1.0);
    if (sky) {
        behind = vec4f(res.colour, res.trans);
    } else {
        if (weathered()) {
            behind = vec4f(res.colour, res.trans);
        }
        if (fog > select(0.004, 0.04, weathered())) {
            if (weathered()) {
                share_of_steps = mix(0.45, 1.0, smoothstep(0.25, 0.70, fog));
                kept_dark = max(murk(), 1.0 - sun_may(horizontal(o + dir * reach))) * (1.0 - smoothstep(0.62, 0.90, fog));
                kept_from = reach;
            }
            let back = march_span(o, dir, alt0, dir_up, select(reach, 0.0, weathered()), p.march.z, jitter);
            if (weathered()) {
                behind = mix(behind, vec4f(back.colour, back.trans), smoothstep(0.04, 0.10, fog));
            } else {
                behind = vec4f(back.colour, back.trans);
            }
        }
    }
//@short
    var res = Result(vec3f(0.0), 1.0, 0.0, 0.0, 0.0, vec2f(1.0));
    var behind = vec4f(0.0, 0.0, 0.0, 1.0);
    var cloud_at = 60000.0;
    var fine = 0.0;
    var from_t = 0.0;
    var to_t = reach;
    let twice = !sky && fog > select(0.004, 0.04, weathered());
    for (var pass_of = 0; pass_of < 2; pass_of++) {
        let got = march_span(o, dir, alt0, dir_up, from_t, to_t, jitter);
        if (pass_of == 0) {
            res = got;
            cloud_at = min(cloud_from.x / max(cloud_from.y, 1e-5), 60000.0);
            fine = select(banked, 0.0, is_brisk());
            if (sky || weathered()) {
                behind = vec4f(res.colour, res.trans);
            }
            if (!twice) {
                break;
            }
            if (weathered()) {
                share_of_steps = mix(0.45, 1.0, smoothstep(0.25, 0.70, fog));
                kept_dark = max(murk(), 1.0 - sun_may(horizontal(o + dir * reach))) * (1.0 - smoothstep(0.62, 0.90, fog));
                kept_from = reach;
            }
            from_t = select(reach, 0.0, weathered());
            to_t = p.march.z;
        } else if (weathered()) {
            behind = mix(behind, vec4f(got.colour, got.trans), smoothstep(0.04, 0.10, fog));
        } else {
            behind = vec4f(got.colour, got.trans);
        }
    }
//@both
    if (p.row2.w > 5.5 && (any(res.colour != res.colour) || res.trans != res.trans)) {
        res.colour = vec3f(1.0, 0.0, 1.0);
        res.trans = 0.0;
    }
    textureStore(cloud_out, id.xy, vec4f(res.colour, res.trans));
    textureStore(behind_out, id.xy, behind);
    textureStore(front_out, id.xy, vec4f(res.front, fine, cloud_at));
}
)";
/* After that march's text, whose functions it calls: the tornadoes along each sample's ray and nothing else, for the march that lays them among
 * its clouds (carded_march, real_clouds.cpp). */
const char *const CardShader = R"(
@compute @workgroup_size(8, 8)
fn draw_cards(@builtin(global_invocation_id) turn_id: vec3u) {
    let id = sample_of(turn_id.xy);
    if (id.x >= u32(p.size.z) || id.y >= u32(p.size.w)) {
        return;
    }
    let uv = (vec2f(id) + 0.5) / p.size.zw;
    let full = clamp(vec2i(uv * p.size.xy), vec2i(0), vec2i(p.size.xy) - vec2i(1));
    let vd = view_distance_of(textureLoad(depth_tex, full, 0).r);
    let vray = view_ray(uv);
    let dir = normalize(to_world(vray));
    var reach = p.march.z;
    if (!is_sky(vd)) {
        // Behind scenery they are wanted where the fog has begun to hide it (march's second march_span).
        let size = vec2i(textureDimensions(normal_tex));
        let fog = fog_of(textureLoad(normal_tex, clamp(vec2i(uv * vec2f(size)), vec2i(0), size - vec2i(1)), 0));
        reach = select(reach, min(reach, vd / max(-vray.z, 1e-4) / p.row0.w), fog <= 0.04);
    }
    let o = p.cam.xyz;
    let alt0 = dot(o, p.up.xyz);
    let dir_up = dot(dir, p.up.xyz);
    let frame = f32(u32(p.depth.w * 60.0) % 64u);
    let jitter = fract(52.9829189 * fract(dot(vec2f(id) + frame * vec2f(5.588, 3.391), vec2f(0.06711056, 0.00583715))));
    var card = vec4f(0.0, 0.0, 0.0, 1.0);
    var at = 60000.0;
    let tall = slab(alt0, dir_up, TwisterFoot, TwisterTop, min(reach, RiftSeen));
    if (st.seen.x > 0.5 && twisting() && tall.y > tall.x) {
        let r = march_twisters(o, dir, alt0, dir_up, tall.x, tall.y, jitter, Result(vec3f(0.0), 1.0, 0.0, 0.0, 0.0, vec2f(1.0)));
        // The march stops at a hundredth.
        let trans = max(r.trans - 0.01, 0.0) / 0.99;
        if (trans < 0.999) {
            card = vec4f(in_haze(o, dir, r, 1.0 - trans).rgb, trans);
            at = r.dist / max(r.weight, 1e-5);
        }
    }
    textureStore(cloud_out, id, card);
    textureStore(front_out, id, vec4f(at, 0.0, 0.0, 0.0));
}
)";
/* The march's text with the one or the other of the parts it has twice. */
std::string tornado_march(bool loops) {
    std::string text;
    bool taken = true;
    for (const char *line = TornadoMarchShader; *line != 0;) {
        const char *const end = strchr(line, '\n');
        const std::string_view here(line, end != nullptr ? size_t(end + 1 - line) : strlen(line));
        if (here.starts_with("//@")) {
            taken = here == "//@both\n" || (here == "//@short\n") == loops;
        } else if (taken) {
            text += here;
        }
        line += here.size();
    }
    return text;
}
} // namespace
