// Saca de la web y del programa los textos que ve la gente y los deja en idiomas/es.json.
//   node --expose-internals idiomas/extraer.js
// Lo variable queda como {0}, {1}…; el orden es el de aparición, que da contexto al traducir.
"use strict";
const fs = require("fs"), path = require("path"), crypto = require("crypto");
const acorn = require("internal/deps/acorn/acorn/dist/acorn");
const raiz = path.join(__dirname, "..");
const textos = new Map();
const atributos = /\b(?:title|aria-label|placeholder|alt|label)=(?:"([^"]*)"|'([^']*)')/g;
const entidades = {amp: "&", lt: "<", gt: ">", quot: '"', nbsp: "\u00a0", middot: "·", rarr: "→", hellip: "…", times: "×"};
const limpia = t => t.replace(/&(\w+);/g, (m, e) => entidades[e] ?? m).replace(/\s+/g, " ").trim();

function mete(t, de, suelto) {
  t = limpia(t);
  const letras = t.replace(/\{\d+\}/g, "").match(/\p{L}/gu)?.length || 0;
  if (letras < (de === "sueltos.json" ? 1 : 2) || t.length > 1500) return;
  const sin = t.replace(/\{\d+\}/g, "");
  if (/^(https?:|\/|#|\.[a-z]|data:|image\/|application\/|text\/|M\d|rgb|var\(|\[)/.test(t)) return;
  if (/[{};]\s*[\w-]+:|=>|===|&&|:not\(|\bcalc\(|px\b.*px|^[\w-]+:[^ ]|\w\(\)|^\w+="/.test(sin)) return;
  if (/^[A-Z]{2}\d+[A-Z]?$/.test(t) || /^\{0\}([A-Z]\w+|px)$/.test(t)) return;   // desvíos del plano, nombres de campos
  if (suelto) {
    // Literales de programa: fuera identificadores, selectores, clases y propiedades CSS.
    if (!/\{\d+\}/.test(t) && /^[a-z][\w.:#>-]*$/.test(t) && !/[áéíóúñü]/.test(t)) return;
    if (/^[A-Z][a-zA-Z]*$/.test(t) && /[a-z][A-Z]/.test(t)) return;
    if (/^[A-Z_]+$/.test(t) || /^[\w-]+(\.[\w-]+)+$/.test(t)) return;
    if (/^[.#]?[\w-]+([ ,>.#]+[.#\w-]+)*$/.test(t) && /[.#>]|--/.test(t) && !/\. |\.$/.test(t)) return;
    if (/\{\d+\}/.test(t) && !/\p{L}{2}/u.test(sin)) return;
  }
  const n = [];                                       // huecos seguidos desde 0
  t = t.replace(/\{(\d+)\}/g, (m, i) => { if (!n.includes(i)) n.push(i); return "{" + n.indexOf(i) + "}"; });
  if (!textos.has(t)) textos.set(t, de);
}
function html(t, de, suelto) {
  if (!/<[a-z/!]/i.test(t)) return mete(t, de, suelto);
  t = t.replace(/<(style|script)[^]*?<\/\1>/gi, "").replace(/<!--[^]*?-->/g, "");
  for (const m of t.matchAll(atributos)) mete(m[1] ?? m[2], de);
  // Un «>» dentro de un atributo no aparece en estas páginas.
  for (const x of t.split(/<[^>]*>/)) mete(x, de);
}
function guion(codigo, de) {
  const partes = n => {
    if (n.type === "Literal") return typeof n.value === "string" ? [n.value] : [n];
    if (n.type === "TemplateLiteral") return n.quasis.flatMap((q, i) => [q.value.cooked, ...(n.expressions[i] ? partes(n.expressions[i]) : [])]);
    if (n.type === "BinaryExpression" && n.operator === "+") return [...partes(n.left), ...partes(n.right)];
    return [n];
  };
  const mira = n => {
    if (!n || typeof n !== "object") return;
    if (Array.isArray(n)) return n.forEach(mira);
    if (n.type === "ImportDeclaration" || n.type === "Property" && !n.computed && n.key === n.value) return;
    if (n.type === "Property" && !n.computed) return mira(n.value);
    if (n.type === "Literal" && typeof n.value === "string" || n.type === "TemplateLiteral" || n.type === "BinaryExpression" && n.operator === "+") {
      const p = partes(n);
      if (p.some(x => typeof x === "string")) {
        let i = 0;
        html(p.map(x => typeof x === "string" ? x : "{" + i++ + "}").join(""), de, true);
        return p.forEach(x => typeof x === "string" || mira(x));
      }
    }
    if (n.type === "CallExpression" && /^(getElementById|querySelector(All)?|closest|matches|addEventListener|createElement(NS)?|getItem|setItem|removeItem|toLocale\w*|matchMedia)$/.test(n.callee.property?.name || "")) return n.arguments.slice(1).forEach(mira);
    for (const k in n) if (k !== "type" && typeof n[k] === "object") mira(n[k]);
  };
  mira(acorn.parse(codigo, {ecmaVersion: "latest", sourceType: "script", allowReturnOutsideFunction: true, allowAwaitOutsideFunction: true}));
}
for (const f of ["mandos.html", "trenes.html", "tracks.html", "editor.html", "demo.html", "tele.html", "index.html", "circuitos.js", "vias.js", "programas.js", "volumen.js", "pie.js"]) {
  const t = fs.readFileSync(path.join(raiz, "web", f), "utf8");
  if (f.endsWith(".js")) { guion(t, f); continue; }
  html(t.replace(/<head>/, "<head>"), f);
  for (const m of t.matchAll(/<script>([^]*?)<\/script>/g)) guion(m[1], f);
}
(function json(x) {
  if (typeof x === "string") mete(x, "trenes.json", true);
  else if (x && typeof x === "object") for (const k in x) json(x[k]);
})(JSON.parse(fs.readFileSync(path.join(raiz, "web/trenes.json"), "utf8")));
for (const f of fs.readdirSync(path.join(raiz, "src")).filter(f => f.endsWith(".cpp"))) {
  const t = fs.readFileSync(path.join(raiz, "src", f), "utf8").replace(/^\s*(\/\/|#).*$/gm, "");
  for (const m of t.matchAll(/"(?:[^"\\\n]|\\.)*"(?:\s*"(?:[^"\\\n]|\\.)*")*/g)) {
    const s = m[0].replace(/"\s*"/g, "").slice(1, -1).replace(/\\"/g, '"');
    if (/^\p{Lu}.*( |\p{L}{4})/u.test(s) && !/%|\\|^[A-Z][\w-]*$|: ?$/.test(s) && !/Serial\.print\w*\($/.test(t.slice(0, m.index).trimEnd())) mete(s, f, true);
  }
}
for (const t of JSON.parse(fs.readFileSync(path.join(__dirname, "sueltos.json"), "utf8"))) mete(t, "sueltos.json");
fs.writeFileSync(path.join(__dirname, "es.json"), JSON.stringify([...textos].map(([texto, de]) => ({id: crypto.createHash("sha1").update(texto).digest("hex").slice(0, 8), de, texto})), null, 1) + "\n");
const cuenta = {}; for (const de of textos.values()) cuenta[de] = (cuenta[de] || 0) + 1;
console.log(textos.size + " textos, " + [...textos.keys()].join("").length + " letras", cuenta);
