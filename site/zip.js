// Adds or replaces files in a zip, in the browser or in node. Every other file is copied as it is.
// files: { "path/in/zip": Uint8Array }. New data is stored, not compressed.
function patchZip(zip, files) {
  const crcTable = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
  const crc32 = (d) => { let c = ~0; for (const b of d) c = crcTable[(c ^ b) & 255] ^ (c >>> 8); return ~c >>> 0; };
  const view = new DataView(zip.buffer, zip.byteOffset, zip.byteLength);
  let end = zip.length - 22;
  while (view.getUint32(end, true) !== 0x06054b50) end--;
  const centralAt = view.getUint32(end + 16, true);

  const old = [];
  for (let i = 0, p = centralAt; i < view.getUint16(end + 10, true); i++) {
    const nameLength = view.getUint16(p + 28, true);
    const size = 46 + nameLength + view.getUint16(p + 30, true) + view.getUint16(p + 32, true);
    old.push({ name: new TextDecoder().decode(zip.subarray(p + 46, p + 46 + nameLength)), header: zip.slice(p, p + size), at: view.getUint32(p + 42, true) });
    p += size;
  }
  const starts = old.map((e) => e.at).concat(centralAt).sort((a, b) => a - b);

  const parts = [], central = [];
  let offset = 0;
  const push = (d) => { parts.push(d); offset += d.length; };
  for (const e of old) {
    if (e.name in files) continue;
    new DataView(e.header.buffer).setUint32(42, offset, true);
    central.push(e.header);
    push(zip.subarray(e.at, starts[starts.indexOf(e.at) + 1]));
  }
  const now = new Date();
  const time = (now.getHours() << 11) | (now.getMinutes() << 5) | (now.getSeconds() >> 1);
  const date = ((now.getFullYear() - 1980) << 9) | ((now.getMonth() + 1) << 5) | now.getDate();
  for (const [path, data] of Object.entries(files)) {
    const name = new TextEncoder().encode(path);
    const shared = new DataView(new ArrayBuffer(26)); // the fields both headers have in common
    [[0, 20], [2, 0x800], [4, 0], [6, time], [8, date], [22, name.length], [24, 0]].forEach(([at, v]) => shared.setUint16(at, v, true));
    [[10, crc32(data)], [14, data.length], [18, data.length]].forEach(([at, v]) => shared.setUint32(at, v, true));
    const bytes = new Uint8Array(shared.buffer);
    const header = new Uint8Array(46 + name.length);
    header.set([0x50, 0x4b, 1, 2, 20, 0]); header.set(bytes, 6); header.set(name, 46);
    new DataView(header.buffer).setUint32(42, offset, true);
    central.push(header);
    push(Uint8Array.of(0x50, 0x4b, 3, 4)); push(bytes); push(name); push(data);
  }
  const at = offset;
  central.forEach(push);
  const tail = new DataView(new ArrayBuffer(22));
  tail.setUint32(0, 0x06054b50, true);
  tail.setUint16(8, central.length, true); tail.setUint16(10, central.length, true);
  tail.setUint32(12, offset - at, true); tail.setUint32(16, at, true);
  push(new Uint8Array(tail.buffer));
  const out = new Uint8Array(offset);
  parts.reduce((p, d) => (out.set(d, p), p + d.length), 0);
  return out;
}
