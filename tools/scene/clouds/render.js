/*
 * Renders the real clouds' and the weather's own shaders over a made-up frame, on a software GPU in
 * Playwright's Chromium, so that a change can be looked at without the game or a disc.
 *
 *   NODE_PATH=$(npm root -g) node tools/scene/clouds/render.js <jobs.json> <out folder> [--png] [--gpu: on this machine's own GPU]
 *     [--loops: a handheld's tornadoes as an Odin 3 marches them]
 *
 * It takes the WGSL out of real_clouds.cpp, weather.cpp and light_beams.cpp of this tree. A job is one picture: name, w, h,
 * cam, yaw, pitch, fov, sun, sunc, low, fog, t, weather {on, here, every, storms, strikes, rain}, breaks,
 * night, handheld (its lines, steps and smoothing),
 * raw (the 140 floats of a picture of the game's, in place of the camera's and the rest; its depth's first three stay the scene's,
 * -N/(F-N), -FN/(F-N) and 0, and its sizes are the picture's),
 * rift, eyes and heat (as the uniforms), time (marches it that many times and tells the fastest, in ms), lines (the handheld's), stormy (the
 * storms' own march though there is no weather), full (the whole of the storms' march on a handheld, which has a shorter one),
 * unplain (the composite with all its code, where it would have the shorter one), sunny (with the sun's and the lightning's, where a storm has neither),
 * unsorted (the rain, the wet and the lightning with one shader),
 * walls (made-up sheets: x0, z0, x1, z1, foot, top, 1 for a dark one), wc (the middle of their map), wallsend (how far off they end, 2350), beams (lamps' beams: lamp, axis,
 * length, near and far radius, colour, as light_beams.cpp hands them to its shader); render() in
 * page.js has them all. jobs/same.json holds the two pictures that a change to the storms or the walls
 * must leave as they are, pixel for pixel: render them before and after with --png and compare.
 * near draws what stands nearer than that many units with the shader that has no fog in it (Near), and the rest apart (jobs/near.json: compare each with its twin).
 * onemarch has a handheld's tornadoes from one march with all of their code (Tunables::cards at 0), not drawn first and laid among the clouds.
 * repeat marches one picture that many times and tells which samples ever differ, for a real GPU (--gpu).
 * seq and share make a job the last picture of a flight whose pictures take turns at the march's samples (jobs/turns.json: compare
 * each with its share-1 twin).
 */
const {chromium} = require('playwright'), fs = require('fs'), path = require('path');
const root = path.join(__dirname, '../../..');
const [jobs, out] = process.argv.slice(2);
const png = process.argv.includes('--png');
const text = name => fs.readFileSync(path.join(root, name), 'utf8');
const clouds = text('src/features/graphics/real_clouds.cpp'), weather = text('src/features/worldmap/weather.cpp'),
      beams = text('src/features/graphics/light_beams.cpp');
const block = (source, name) => {
    const found = source.match(new RegExp('const char \\*const ' + name + ' = R"\\(([\\s\\S]*?)\\n\\)";'));
    if (!found) throw new Error('no shader ' + name);
    return found[1] + '\n';
};
/* Of what that march has twice (tornado_march), what an Odin 2 runs, or with --loops an Odin 3. */
const twice = source => source.replace(/^\/\/@long\n([\s\S]*?)^\/\/@short\n([\s\S]*?)^\/\/@both\n/gm, process.argv.includes('--loops') ? '$2' : '$1');
/* As carded_march has it. */
const carded = source => source.split('\n').filter(line => !line.includes('//@plain')).map(line => line.startsWith('//@card ') ? line.slice(8) : line).join('\n');
const tornado = text('src/features/graphics/real_clouds_tornado.hpp');
const shaders = {common: block(clouds, 'Common'), noise: block(clouds, 'NoiseShader'), halve: block(clouds, 'HalveShader'), sky: block(clouds, 'SkyShader'),
                 march: block(clouds, 'MarchShader'), tornado: twice(block(tornado, 'TornadoMarchShader')), cards: block(tornado, 'CardShader'), carded: carded(block(clouds, 'MarchShader')),
                 resolve: block(clouds, 'ResolveShader'), smooth: block(clouds, 'SmoothShader'),
                 comp: block(clouds, 'ShimmerShader') + block(clouds, 'CompositeShader'), wx: block(weather, 'Shader'),
                 beams: 'const BeamsMost = 12;\nconst LampGlow = 0.7;\nconst Strength = 0.6;\n' + block(beams, 'Shader')};
/* The Dark Rift's course, out of cloud_walls.cpp; a chain ends at 1e9. */
shaders.line = [...text('src/features/graphics/cloud_walls.cpp').match(/DarkLine\[\] = \{([\s\S]*?)\n\};/)[1]
    .matchAll(/\{(-?\d+|End), (-?\d+)\}/g)].map(m => [m[1] === 'End' ? 1e9 : +m[1], +m[2]]);
(async () => {
    const browser = await chromium.launch({channel: process.argv.includes('--gpu') ? 'chromium' : undefined,
                                           args: ['--enable-unsafe-webgpu', '--ignore-gpu-blocklist',
                                                  ...(process.argv.includes('--gpu') ? [] : ['--use-webgpu-adapter=swiftshader', '--enable-features=Vulkan'])]});
    const page = await browser.newPage();
    page.on('console', m => console.log(m.text().slice(0, 1500)));
    await page.route('**/*', r => r.fulfill({body: '<p>x', contentType: 'text/html'}));
    await page.goto('https://localhost/');
    await page.addScriptTag({path: path.join(__dirname, 'page.js')});
    await page.evaluate(s => init(s), shaders);
    fs.mkdirSync(out, {recursive: true});
    for (const job of JSON.parse(fs.readFileSync(jobs))) {
        const url = await page.evaluate(([j, p]) => render(j, p), [job, png]);
        fs.writeFileSync(path.join(out, job.name + (png ? '.png' : '.jpg')), Buffer.from(url.split(',')[1], 'base64'));
        console.log(job.name);
    }
    await browser.close();
})().catch(e => { console.error(e); process.exit(1); });
