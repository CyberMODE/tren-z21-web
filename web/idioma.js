// Fondo e idioma de la web, comunes a las cinco páginas. Va en la cabecera, antes que nada, para
// que la página no parpadee. Cada aparato recuerda lo suyo; sin elegir, manda lo que tenga puesto.
//
// Las páginas están escritas en español. Con otro idioma se cargan los textos (/textos-gl.js…) y se
// cambia lo que se ve, también lo que se va pintando después. El programa no se entera: si falla la
// carga, todo sigue en español.
"use strict";
var Idioma = (() => {
  const raiz = typeof document === "undefined" ? null : document.documentElement;
  const lee = k => {try{return localStorage.getItem(k) || "";}catch{return "";}};
  const pon = (k,v) => {try{v ? localStorage.setItem(k,v) : localStorage.removeItem(k);}catch{/* Solo en esta página */}};
  const FONDO = "tren.fondo", IDIOMA = "tren.idioma", regiones = {es:"es-ES", gl:"gl-ES", en:"en-GB"};

  function fondo(valor){
    if(valor !== undefined) pon(FONDO,valor);
    const v = lee(FONDO);
    if(v === "light" || v === "dark") raiz.dataset.theme = v; else delete raiz.dataset.theme;
    const barra = {light:"#2b2e33", dark:"#0f1114"};
    for(const m of document.querySelectorAll('meta[name="theme-color"]')){
      m.dataset.suyo ??= m.content;
      m.content = barra[v] || m.dataset.suyo;
    }
  }

  function delAparato(){
    for(const l of navigator.languages || [navigator.language || "es"]){
      const c = l.slice(0,2).toLowerCase();
      if(regiones[c]) return c;
    }
    return "en";
  }

  // Los textos llevan huecos: «Quedan {0} de {1}». Lo que hay en cada uno se traduce también.
  function traductor(tabla){
    const fijos = new Map(), moldes = [], vistos = new Map();
    for(const [es,otro] of Object.entries(tabla)){
      if(!/\{\d\}/.test(es)){fijos.set(es,otro); continue;}
      const trozos = es.split(/\{\d+\}/), letras = trozos.join("").match(/\p{L}/gu)?.length || 0;
      // Con muy pocas letras («{0} de {1}») solo vale entre cifras: si no, cambiaría nombres propios.
      const hueco = letras < 6 ? "(\\S*\\d\\S*(?: \\S{1,5})?|[IVX]+(?:-[IVX]+)?|—)" : "(.*?)";
      const escapa = t => t.replace(/[.*+?^${}()|[\]\\\/]/g,"\\$&").replace(/\s+/g,"\\s+");
      moldes.push({letras, inicio:trozos[0], fin:trozos[trozos.length - 1], otro, regla:new RegExp("^" + trozos.map(escapa).join(hueco) + "$","s")});
    }
    moldes.sort((a,b) => b.letras - a.letras);
    function busca(t,fondo){
      if(fijos.has(t)) return fijos.get(t);
      if(fondo > 3 || !/\p{L}/u.test(t)) return t;
      for(const m of moldes){
        if(!t.startsWith(m.inicio) || !t.endsWith(m.fin)) continue;
        const r = m.regla.exec(t);
        if(r) return m.otro.replace(/\{(\d+)\}/g,(_,i) => traduce(r[+i + 1],fondo + 1));
      }
      // Textos compuestos («Luces, F4», «3. Vía oculta (142 cm)»): trozo a trozo.
      for(const corte of [/( · |^· )/, /(^\d+\. | \(|\)$)/, /(: )/, /(, (?=[\dA-Z]))/]){
        const trozos = t.split(corte);
        if(trozos.length > 1) return trozos.map((x,i) => i % 2 ? x : traduce(x,fondo + 1)).join("");
      }
      return t;
    }
    function traduce(t,fondo = 0){
      const limpio = t.replace(/\s+/g," ").trim();
      if(!limpio) return t;
      let v = vistos.get(limpio);
      if(v === undefined){
        v = busca(limpio,fondo);
        if(vistos.size > 3000) vistos.clear();
        vistos.set(limpio,v);
      }
      return v === limpio ? t : t.match(/^\s*/)[0] + v + t.match(/\s*$/)[0];
    }
    return traduce;
  }

  const atributos = ["title","aria-label","placeholder","alt","label","aria-valuetext"];
  function vigila(traduce){
    const puesto = new WeakMap();                      // lo que hemos escrito: no volver sobre ello
    const texto = n => {
      const p = n.parentNode;
      if(!p || p.closest?.("script,style,textarea,[translate=no]")) return;
      if(puesto.get(n) === n.data) return;
      const v = traduce(n.data);
      if(v !== n.data){
        // Una opción sin «value» vale lo que pone: se conserva el valor de antes.
        if(p.localName === "option" && !p.hasAttribute("value")) p.setAttribute("value",p.value);
        n.data = v;
      }
      puesto.set(n,v);
    };
    const atributo = (e,a) => {
      const t = e.getAttribute(a);
      if(!t || e.closest("[translate=no]")) return;
      const antes = puesto.get(e);
      if(antes?.[a] === t) return;
      const v = traduce(t);
      puesto.set(e,{...antes,[a]:v});
      if(v !== t) e.setAttribute(a,v);
    };
    const todo = n => {
      if(n.nodeType === 3) return texto(n);
      if(n.nodeType !== 1) return;
      for(const a of atributos) if(n.hasAttribute(a)) atributo(n,a);
      for(const h of n.childNodes) todo(h);
      if(n.localName === "template") todo(n.content);
    };
    const mira = new MutationObserver(cambios => {
      for(const c of cambios){
        if(c.type === "characterData") texto(c.target);
        else if(c.type === "attributes") atributo(c.target,c.attributeName);
        else for(const n of c.addedNodes) if(n.isConnected || n.getRootNode() !== n) todo(n);
      }
    });
    mira.observe(document,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:atributos});
    if(raiz) todo(raiz);
    // Los avisos del navegador no son parte de la página.
    for(const f of ["alert","confirm","prompt"]){const suya = window[f].bind(window); window[f] = (t,...r) => suya(traduce(String(t ?? "")),...r);}
    return traduce;
  }

  const api = {codigo:"es", region:"es-ES", traduce:t => t, traductor, fondo,
    elegido:() => lee(IDIOMA), fondoElegido:() => lee(FONDO),
    elige(v){pon(IDIOMA,v); location.reload();},
    textos(tabla){api.traduce = vigila(traductor(tabla));}};
  if(!raiz) return api;
  fondo();
  const quiere = lee(IDIOMA);
  api.codigo = regiones[quiere] ? quiere : delAparato();
  api.region = regiones[api.codigo];
  raiz.lang = api.codigo;
  if(api.codigo !== "es") document.write('<script src="/textos-' + api.codigo + '.js"><\/script>');
  return api;
})();
if(typeof module !== "undefined") module.exports = Idioma;
