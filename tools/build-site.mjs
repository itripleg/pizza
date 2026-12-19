// Builds what we ship, from the handoff branch and site/:
//   index.html         the dashboard, one self-contained file with the firmware inside it
//   pizza-handoff.zip  the firmware, with that same page in it as "Start here.html"
// usage: node tools/build-site.mjs <output folder>
import { execFileSync } from "node:child_process";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.join(path.dirname(fileURLToPath(import.meta.url)), "..");
const out = process.argv[2];
if (!out) throw new Error("usage: node tools/build-site.mjs <output folder>");
const git = (...args) => execFileSync("git", args, { cwd: root, maxBuffer: 1 << 26 });
const read = (file) => readFileSync(path.join(root, file), "utf8");

const firmware = new Uint8Array(git("archive", "--format=zip", "--prefix=pizza/", "handoff"));
const fill = {
  ZIP_JS: read("site/zip.js"),
  FIRMWARE: Buffer.from(firmware).toString("base64"),
  CONFIG: JSON.stringify(git("show", "handoff:BottangoArduinoDriver/PizzaConfig.h").toString()),
  WIRING: "data:image/svg+xml;base64," + Buffer.from(read("docs/wiring.svg")).toString("base64"),
  BUILD: git("rev-parse", "--short", "handoff").toString().trim(),
};
const page = read("site/index.html").replace(/\{\{(\w+)\}\}/g, (_, key) => fill[key]);
const patchZip = new Function(`${fill.ZIP_JS}; return patchZip;`)();

mkdirSync(out, { recursive: true });
writeFileSync(path.join(out, "index.html"), page);
writeFileSync(path.join(out, "pizza-handoff.zip"), patchZip(firmware, { "pizza/Start here.html": new TextEncoder().encode(page) }));
console.log(`built ${fill.BUILD} in ${path.resolve(out)}`);
