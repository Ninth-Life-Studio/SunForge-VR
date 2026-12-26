// node Tools/Bake-Reality.cjs    Requires @napi-rs/canvas (tested with 0.1.100).
// Bake the approved location cue only. The room behind it comes from the headset.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const {createCanvas, loadImage} = require('@napi-rs/canvas');
require('../Docs/UI/Reality/v01/Motion/type.js');
require('../Docs/UI/Reality/v01/Motion/reality.js');

const output = path.resolve(__dirname, '../Content/SunForgeVR/Scenes/Reality/UI/Location.sfr');
const width = 960, height = 480, fps = 36, count = Math.ceil(4.6 * fps);
const left = 480, top = 200;

function rasterize(context, scene, time) {
    context.clearRect(left, top, width, height);
    scene.location(context, time);
    // getImageData returns unpremultiplied sRGB RGBA8, independent of the canvas transform.
    const {data} = context.getImageData(0, 0, width, height);
    const bytes = Buffer.from(data.buffer, data.byteOffset, data.byteLength);
    let visible = false;
    for (let i = 0; i < bytes.length; i += 4) {
        const r = bytes[i], g = bytes[i + 1], b = bytes[i + 2], a = bytes[i + 3];
        if (a < 3) {
            bytes[i] = bytes[i + 1] = bytes[i + 2] = bytes[i + 3] = 0;
            continue;
        }
        visible = true;
        // The soft vignette and text shadow are nearly the same ink. Use one
        // shade to avoid amplifying 8-bit rounding noise at their faint edges.
        const shadeError = Math.max(Math.abs(r - 15), Math.abs(g - 11), Math.abs(b - 8));
        if (a * shadeError <= 2 * 255) {
            bytes[i] = 8;
            bytes[i + 1] = 11;
            bytes[i + 2] = 15;
        } else {
            bytes[i] = b;
            bytes[i + 2] = r;
        }
    }
    return visible ? bytes : null;
}

async function bake() {
    const scene = makeSunForgeScene(createCanvas, null, await loadImage(sunForgeLocation));
    const canvas = createCanvas(width, height);
    const context = canvas.getContext('2d');
    context.translate(-left, -top);

    // SFR1, four little-endian uint32s, then one (absolute offset, compressed
    // size) uint32 pair per frame. A zero pair clears the layer. Each payload
    // is a self-contained zlib stream of width * height * 4 straight BGRA bytes.
    const directory = Buffer.alloc(20 + count * 8);
    directory.write('SFR1');
    [width, height, fps, count].forEach((v, i) => directory.writeUInt32LE(v, 4 + i * 4));
    const blocks = [directory];
    let offset = directory.length;
    let previous = null;
    for (let frame = 0; frame < count; ++frame) {
        const slot = 20 + 8 * frame;
        const pixels = rasterize(context, scene, frame / fps);
        if (pixels) {
            if (previous && pixels.equals(previous)) {
                directory.copy(directory, slot, slot - 8, slot);
            } else {
                const block = zlib.deflateSync(pixels, {level: 9});
                directory.writeUInt32LE(offset, slot);
                directory.writeUInt32LE(block.length, slot + 4);
                blocks.push(block);
                offset += block.length;
            }
        }
        previous = pixels;
    }
    if (blocks.length === 1) throw Error('Empty location sequence');
    fs.mkdirSync(path.dirname(output), {recursive: true});
    fs.writeFileSync(output, Buffer.concat(blocks));
    console.log(`${count} frames, ${blocks.length - 1} zlib blocks, ${offset} bytes: ${output}`);
}

bake().catch(error => { console.error(error); process.exitCode = 1; });
