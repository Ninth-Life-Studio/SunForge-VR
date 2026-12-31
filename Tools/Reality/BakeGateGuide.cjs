// Run with Node.js, Playwright, Chrome and the Chinese typefaces in GateGuideSand.js.
// SFG1: LE u32 magic, fps, frame count. For each frame: layout, byte offset,
// zlib length. Layout changes reset the buffer. Each frame stores indexed color
// differences to avoid duplicating stationary glyphs while the sand moves.
const fs = require('node:fs');
const path = require('node:path');
const {chromium} = require(process.env.PLAYWRIGHT_PATH || 'playwright');
const output = path.resolve(__dirname, '../../Content/SunForgeVR/Scenes/Reality/UI/Guide');
const fps = 24;
async function bake(page, index, seconds) {
    const count = Math.ceil(seconds * fps);
    const dir = Buffer.alloc(12 * (count + 1)), chunks = [];
    dir.write("SFG1"); dir.writeUInt32LE(fps, 4); dir.writeUInt32LE(count, 8);
    let offset = dir.length;
    for (let frame = 0; frame < count; ++frame) {
        const {kind, payload} = await page.evaluate(async ({t, index}) => {
            const kind = window.paint(index,t);
            const rect = [[220,596,640,160], [532,32,416,384], [60,232,960,448]][kind];
            const p = document.querySelector('#sand').getContext('2d').getImageData(...rect).data;
            // High three bits select an ink or gold swatch, low five hold sqrt(opacity).
            const plane = new Uint8Array(p.length / 4);
            for (let j = 0; j < p.length; j += 4) {
                if (p[j+3] < 3) continue;
                const r=p[j], g=p[j+1], b=p[j+2];
                const shade = r < 32 ? 0 : r < 85 ? 1 : r < 166 ? 2 : r < 222 ? 3 :
                    b < 98 ? 4 : b < 160 ? 5 : b < 202 ? 6 : 7;
                plane[j/4] = (shade << 5) | Math.round(Math.sqrt(p[j+3] / 255) * 31);
            }
            const words = new Uint32Array(plane.buffer);
            if (window.kind !== kind || window.clip !== index) window.prev = new Uint32Array(words.length);
            window.kind = kind;
            window.clip = index;
            const previous = window.prev;
            window.prev = words.slice();
            let changed = false;
            for (let i=0; i<words.length; ++i) {
                words[i] ^= previous[i];
                if (words[i]) changed = true;
            }
            if (!changed) return {kind, payload:''};
            const blob = new Blob([plane]);
            const stream = blob.stream().pipeThrough(new CompressionStream('deflate'));
            const packed = new Uint8Array(await new Response(stream).arrayBuffer());
            let str = '';
            for (let k = 0; k < packed.length; k += 16384)
                str += String.fromCharCode(...packed.subarray(k, k+16384));
            return {kind, payload: btoa(str)};
        }, {t:frame/fps, index});
        const block = Buffer.from(payload, 'base64');
        const at = 12 * (frame + 1);
        dir.writeUInt32LE(kind, at);
        dir.writeUInt32LE(offset, at+4);
        dir.writeUInt32LE(block.length, at+8);
        chunks.push(block);
        offset += block.length;
    }
    const filename = 'Guide0' + (index + 1) + '.sfg';
    fs.writeFileSync(path.join(output, filename), Buffer.concat([dir,...chunks]));
    console.log(filename, count, 'frames', offset, 'bytes');
}

(async () => {
    fs.mkdirSync(output, {recursive:true});
    const browser = await chromium.launch({channel:'chrome', headless:true, args:['--disable-gpu']});
    try {
        const page = await browser.newPage();
        await page.setContent('<canvas width="1080" height="912" id="sand"></canvas>');
        await page.addScriptTag({path:path.join(__dirname, 'GateGuideSand.js')});
        const lengths = await page.evaluate(() => window.clipLengths);
        if (lengths.length !== 7 || lengths.some(d => !(d > 0 && d <= 60)))
            throw new Error('Expected seven guide clips of at most 60 seconds each');
        for (const [index, seconds] of lengths.entries()) await bake(page, index, seconds);
    } finally { await browser.close(); }
})().catch(e => { console.error(e); process.exitCode=1; });