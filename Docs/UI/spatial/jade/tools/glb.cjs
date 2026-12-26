'use strict';

// glTF uses metres, column-major matrices, and a top-left texture origin.
const FLOAT = 5126, UBYTE = 5121, USHORT = 5123, UINT = 5125;
const ARRAY_BUFFER = 34962, ELEMENT_ARRAY_BUFFER = 34963;
const width = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4, MAT4: 16 };

function check(ok, message) {
  if (!ok) throw new RangeError(message);
}

function floats(values, length, name) {
  check(values?.length === length, `${name}: expected ${length} values`);
  const result = Float32Array.from(values);
  check(result.every(Number.isFinite), `${name}: non-finite component`);
  return result;
}

function unitGroups(data, name) {
  for (let i = 0; i < data.length; i += 4) {
    const length = Math.hypot(data[i], data[i + 1], data[i + 2], data[i + 3]);
    check(length > 0, `${name}: zero quaternion at key ${i / 4}`);
    for (let k = i; k < i + 4; ++k) data[k] /= length;
  }
  return data;
}

module.exports = function encodeHand(mesh, texturePngBuffer) {
  const { bones, indices, joints, animation } = mesh;
  const n = mesh.positions.length / 3;
  check(Number.isInteger(n) && n > 0, 'Expected XYZ positions');
  check(bones?.length > 0 && bones.length <= 65536, 'Expected 1–65536 bones');
  check(indices?.length > 0 && indices.length % 3 === 0, 'Expected triangle indices');
  check(joints?.length === 4 * n, 'Expected four joints per vertex');
  check(Buffer.isBuffer(texturePngBuffer) &&
    texturePngBuffer.subarray(0, 8).toString('hex') === '89504e470d0a1a0a', 'Expected a PNG Buffer');

  const positions = floats(mesh.positions, n * 3, 'positions');
  const normals = floats(mesh.normals, n * 3, 'normals');
  const uv = floats(mesh.uv, n * 2, 'uv');
  const weights = floats(mesh.weights, n * 4, 'weights');
  const jointIds = new Uint16Array(n * 4);
  const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  for (let v = 0; v < n; ++v) {
    for (let j = 0; j < 3; ++j) {
      const x = positions[3 * v + j];
      min[j] = Math.min(min[j], x);
      max[j] = Math.max(max[j], x);
    }
    const start = 4 * v;
    let sum = 0;
    for (let k = start; k < start + 4; ++k) {
      check(Number.isInteger(joints[k]) && joints[k] >= 0 && joints[k] < bones.length,
        `Invalid joint at vertex ${v}`);
      check(weights[k] >= 0, `Negative weight at vertex ${v}`);
      if (weights[k] !== 0) jointIds[k] = joints[k];
      sum += weights[k];
    }
    check(sum > 0, `Missing skin weights at vertex ${v}`);
    for (let k = start; k < start + 4; ++k) weights[k] /= sum;
  }
  let maxIndex = 0;
  for (const i of indices) {
    check(Number.isInteger(i) && i >= 0 && i < n, `Index out of range: ${i}`);
    maxIndex = Math.max(maxIndex, i);
  }

  // Bone i is both node i and entry i in the skin's joint table.
  bones.forEach(({ parent, origin }, i) => {
    check(Number.isInteger(parent) && parent >= -1 && parent < bones.length && parent !== i,
      `Invalid parent for bone ${i}`);
    floats(origin, 3, `bone ${i} origin`);
  });
  const roots = [], ibm = [];
  const nodes = bones.map(({ name, parent, origin }, i) => {
    const [x, y, z] = origin;
    const [px, py, pz] = parent < 0 ? [0, 0, 0] : bones[parent].origin;
    // With no rest rotations, the inverse world transform is simply -origin.
    ibm.push(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -x, -y, -z, 1);
    return { name: name || `Bone_${i}`, translation: [x - px, y - py, z - pz] };
  });
  bones.forEach(({ parent }, i) => {
    if (parent < 0) roots.push(i);
    else (nodes[parent].children ??= []).push(i);
  });
  const reachable = roots.slice();
  for (let i = 0; i < reachable.length; ++i) {
    for (const child of nodes[reachable[i]].children || []) reachable.push(child);
  }
  check(reachable.length === bones.length, 'Cyclic skeleton');
  const skeleton = roots.length === 1 ? roots[0] : nodes.push({ name: 'Armature', children: roots }) - 1;
  const hand = nodes.push({ name: 'Hand', mesh: 0, skin: 0 }) - 1;

  const parts = [], bufferViews = [], accessors = [];
  let byteLength = 0;
  function append(bytes, target) {
    const view = { buffer: 0, byteOffset: byteLength, byteLength: bytes.length };
    if (target) view.target = target;
    const padding = (4 - bytes.length % 4) % 4;
    parts.push(bytes, Buffer.alloc(padding));
    byteLength += bytes.length + padding;
    return bufferViews.push(view) - 1;
  }
  function accessor(values, type, componentType = FLOAT, target, bounds) {
    const size = componentType === UBYTE ? 1 : componentType === USHORT ? 2 : 4;
    const bytes = Buffer.alloc(values.length * size);
    for (let i = 0; i < values.length; ++i) {
      if (componentType === FLOAT) bytes.writeFloatLE(values[i], i * size);
      else bytes.writeUIntLE(values[i], i * size, size);
    }
    return accessors.push({ bufferView: append(bytes, target), componentType,
      count: values.length / width[type], type, ...bounds }) - 1;
  }

  const attributes = {
    POSITION: accessor(positions, 'VEC3', FLOAT, ARRAY_BUFFER, { min, max }),
    NORMAL: accessor(normals, 'VEC3', FLOAT, ARRAY_BUFFER),
    TEXCOORD_0: accessor(uv, 'VEC2', FLOAT, ARRAY_BUFFER),
    JOINTS_0: accessor(jointIds, 'VEC4', bones.length <= 256 ? UBYTE : USHORT, ARRAY_BUFFER),
    WEIGHTS_0: accessor(weights, 'VEC4', FLOAT, ARRAY_BUFFER)
  };
  // The largest value of each index type is reserved for primitive restart.
  // Separate palm and back for viewers that do not have the jade shader.
  // Never repeat the palmar creases or the transparent PNG border on the dorsum.
  const front = [], back = [], shade = [];
  for (let i = 0; i < indices.length; i += 3) {
    const a = indices[i], b = indices[i+1], c = indices[i+2];
    const facing = normals[3*a+2] + normals[3*b+2] + normals[3*c+2];
    (facing > .35 ? front : back).push(a, b, c);
  }
  for (let i = 0; i < n; ++i) {
    const t = Math.min(1, Math.max(0, (positions[3*i+1]+.079)/.063));
    const nx=normals[3*i], ny=normals[3*i+1], nz=normals[3*i+2];
    const u=positions[3*i], v=positions[3*i+1];
    const rim = Math.pow(1-Math.abs(nz), 2.2);
    const key = Math.max(0, .51*nx+.68*ny-.525*nz);
    const highlight = Math.pow(Math.max(0,.293*nx+.39*ny-.872*nz),17);
    const mist=.01*Math.sin(166*u+97*v+2*Math.sin(112*v));
    const lum = .115*key+.081*highlight+mist;
    shade.push(.023+lum+.56*rim,.079+lum*1.29+.37*rim,.075+lum*1.07+.12*rim,t*t*(3-2*t));
  }
  const primitives=[];
  for(const [id,group] of [front,back].entries()){
    if(!group.length) continue;
    const attrs={...attributes};
    if(id===1){
      delete attrs.TEXCOORD_0;
      attrs.COLOR_0=accessor(shade,'VEC4',FLOAT,ARRAY_BUFFER);
    }
    const elements=accessor(group,'SCALAR',maxIndex < 65535 ? USHORT : UINT,ELEMENT_ARRAY_BUFFER);
    primitives.push({attributes:attrs,indices:elements,material:id});
  }
  const inverseBindMatrices = accessor(ibm, 'MAT4');
  const image = append(texturePngBuffer);
  const gltf = {
    asset: { version: '2.0', generator: 'SunForgeVR' },
    scene: 0, scenes: [{ nodes: [skeleton, hand] }], nodes,
    meshes: [{ name: 'Hand', primitives }],
    skins: [{ skeleton, joints: bones.map((_, i) => i), inverseBindMatrices }],
    extensionsUsed: ['KHR_materials_unlit'],
    materials: ['Jade_Palm','Jade_Back'].map((name,i)=>({
      name,alphaMode:'BLEND',extensions:{KHR_materials_unlit:{}},
      pbrMetallicRoughness:{...(i?{}:{baseColorTexture:{index:0}}),metallicFactor:0,roughnessFactor:.64}
    })),
    textures: [{ sampler: 0, source: 0 }],
    samplers: [{ magFilter: 9729, minFilter: 9729, wrapS: 33071, wrapT: 33071 }],
    images: [{ mimeType: 'image/png', bufferView: image }],
    accessors, bufferViews
  };

  if (animation) {
    const count = animation.times?.length;
    check(count > 0 && animation.rotations?.length === bones.length, 'Expected one rotation track per bone');
    const times = floats(animation.times, count, 'times');
    check(times[0] >= 0 && times.every((t, i) => i === 0 || t > times[i - 1]),
      'Animation times must be nonnegative and strictly increasing');
    const input = accessor(times, 'SCALAR', FLOAT, undefined, { min: [times[0]], max: [times[count - 1]] });
    const samplers = [], channels = [];
    animation.rotations.forEach((track, i) => {
      const name = `rotations[${i}]`;
      const rotations = unitGroups(floats(track, count * 4, name), name);
      samplers.push({ input, output: accessor(rotations, 'VEC4'), interpolation: 'LINEAR' });
      channels.push({ sampler: i, target: { node: i, path: 'rotation' } });
    });
    gltf.animations = [{ name: 'Hand', channels, samplers }];
  }

  gltf.buffers = [{ byteLength }];
  const json = Buffer.from(JSON.stringify(gltf), 'utf8');
  const jsonLength = json.length + (4 - json.length % 4) % 4;
  const total = 12 + 8 + jsonLength + 8 + byteLength;
  const header = Buffer.alloc(20), binHeader = Buffer.alloc(8);
  header.write('glTF');
  header.writeUInt32LE(2, 4);
  header.writeUInt32LE(total, 8);
  header.writeUInt32LE(jsonLength, 12);
  header.write('JSON', 16);
  binHeader.writeUInt32LE(byteLength, 0);
  binHeader.writeUInt32LE(0x004e4942, 4);
  return Buffer.concat([header, json, Buffer.alloc(jsonLength - json.length, 0x20), binHeader, ...parts], total);
};
