// Builds the live demo: the ESP32's own dashboard plus a simulated greenhouse.
// Run it with: node demo/build.mjs
import { mkdir, readFile, writeFile } from "node:fs/promises";

const read = (path) => readFile(new URL(path, import.meta.url), "utf8");

const header = await read("../web-controller/dashboard.h");
const page = header.match(/R"html\(([\s\S]*)\)html"/)?.[1];
if (!page) throw new Error("Can't find the page inside dashboard.h");

const [scene, style, simulation] = await Promise.all([read("scene.html"), read("demo.css"), read("simulation.js")]);
const demo = page
  .replace("</head>", () => `<style>\n${style}</style>\n<script>\n${simulation}</script>\n</head>`)
  .replace("<main>", () => `${scene}<main>`);

await mkdir(new URL("site/", import.meta.url), { recursive: true });
await writeFile(new URL("site/index.html", import.meta.url), demo);
console.log("Open demo/site/index.html in your browser");
