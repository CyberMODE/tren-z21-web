// Pie con el estado de la ESP32, común a las páginas.
"use strict";
(() => {
  const pie = document.createElement("p");
  pie.id = "pie";
  pie.hidden = true;
  pie.style.cssText = "display:flex;flex-wrap:wrap;gap:2px 14px;margin:14px 0 0;color:var(--muted);font-size:.8rem;line-height:1.4;font-variant-numeric:tabular-nums";
  const main = document.querySelector("main");
  if(document.getElementById("dock")) main.append(pie);   // en Mandos, dentro: STOP taparía lo que va detrás
  else{
    const ancho = document.createElement("div");          // mismos márgenes que la página
    ancho.style.cssText = "width:min(1440px,100%);margin:auto;padding:0 clamp(10px,2vw,24px) 14px";
    main.after(ancho);
    ancho.append(pie);
    pie.style.marginTop = "0";
  }

  // Créditos: la licencia pide que se conserven.
  const creditos = document.createElement("p");
  creditos.style.cssText = "display:flex;align-items:center;gap:8px;margin:10px 0 0;color:var(--muted);font-size:.8rem;line-height:1.4";
  const icono = document.createElement("img");
  icono.src = "/icono.svg"; icono.alt = ""; icono.width = icono.height = 28;
  icono.style.cssText = "border-radius:7px;flex:none";
  const enlace = document.createElement("a");
  enlace.href = "https://aindustriosa.org"; enlace.rel = "noreferrer"; enlace.textContent = "A Industriosa";
  enlace.style.color = "inherit";
  const texto = document.createElement("span");
  texto.append("Tren, de ", enlace, ". Licencia libre Apache 2.0, con mención.");
  creditos.append(icono, texto);
  pie.after(creditos);

  // Fondo e idioma de este aparato: en el pie de todas las páginas y, más a la vista, en Ajustes.
  function aspecto(destino, id){
    const grupos = [
      ["Fondo", [["","Automático"],["light","Claro"],["dark","Oscuro"]], Idioma.fondoElegido(), v => {
        Idioma.fondo(v);
        for(const s of document.querySelectorAll("select[data-aspecto=fondo]")) s.value = v;
      }, "fondo"],
      ["Idioma", [["","Automático"],["es","Español"],["gl","Galego"],["en","English"]], Idioma.elegido(), v => Idioma.elige(v), "idioma"]
    ];
    for(const [nombre, opciones, valor, cambia, clase] of grupos){
      const etiqueta = document.createElement("label"), lista = document.createElement("select");
      lista.id = id + clase; lista.dataset.aspecto = clase;
      etiqueta.style.cssText = "display:inline-flex;align-items:center;gap:8px";
      lista.style.cssText = "min-height:44px;padding:0 10px;border:1px solid var(--line);background:var(--surface);color:var(--text);font:inherit;font-size:16px;width:auto";
      for(const [v, t] of opciones){
        const o = document.createElement("option");
        o.value = v; o.textContent = t;
        if(clase === "idioma" && v){o.lang = v; o.setAttribute("translate","no");}
        lista.append(o);
      }
      lista.value = valor;
      lista.addEventListener("change", () => cambia(lista.value));
      etiqueta.append(nombre, lista);
      destino.append(etiqueta);
    }
  }
  const elecciones = document.createElement("div");
  elecciones.style.cssText = "display:flex;flex-wrap:wrap;gap:8px 18px;margin:10px 0 0;color:var(--muted);font-size:.85rem";
  aspecto(elecciones, "pie-");
  const tele = document.createElement("a");
  tele.href = "/tele"; tele.textContent = "Pantalla para la tele";
  tele.style.cssText = "display:inline-flex;align-items:center;min-height:44px;color:inherit";
  const codigo = document.createElement("a");
  codigo.href = "https://github.com/CyberMODE/tren-z21-web"; codigo.rel = "noreferrer"; codigo.textContent = "Código en GitHub";
  codigo.style.cssText = tele.style.cssText;
  elecciones.append(tele, codigo);
  creditos.after(elecciones);
  const enAjustes = document.getElementById("aspecto");
  if(enAjustes) aspecto(enAjustes, "ajustes-");

  const numero = (n,d=0) => n.toLocaleString(Idioma.region,{minimumFractionDigits:d,maximumFractionDigits:d});
  const kb = n => numero(n / 1024);
  const mb = n => numero(n / 1048576,1);
  function tiempo(s){
    const d = Math.floor(s / 86400), h = Math.floor(s % 86400 / 3600), m = Math.floor(s % 3600 / 60);
    return d ? d + " d " + h + " h" : h ? h + " h " + m + " min" : m ? m + " min" : "menos de 1 min";
  }
  function pinta(x){
    const p = x.placa;
    const datos = ["ESP32"];
    if(Number.isFinite(p.temperaturaC)) datos.push("Temperatura: " + numero(p.temperaturaC) + " °C");
    datos.push("RAM libre: " + kb(p.ram.libre) + " de " + kb(p.ram.total) + " KB");
    if(p.psram.total) datos.push("PSRAM libre: " + mb(p.psram.libre) + " de " + mb(p.psram.total) + " MB");
    datos.push("Flash libre: " + mb(p.flash.total - p.flash.usada) + " de " + mb(p.flash.total) + " MB");
    if(x.wifi?.conectado) datos.push("WiFi: " + numero(x.wifi.senal) + " dBm");
    datos.push("Encendida hace " + tiempo(x.encendidoS));
    pie.replaceChildren(...datos.map((t,i) => {
      const e = document.createElement(i ? "span" : "strong");
      e.textContent = t;
      return e;
    }));
    pie.title = "Temperatura del chip. Flash: sitio para el programa y las fotos. Mínimo de RAM libre desde que se encendió: " + kb(p.ram.minima) + " KB";
    pie.hidden = false;
  }
  let pidiendo = false;
  async function mira(){
    if(pidiendo || document.hidden) return;
    pidiendo = true;
    try{
      const r = await fetch("/api/estado",{headers:{"X-Tren":"1","X-Hora":String(Math.floor(Date.now() / 1000) - new Date().getTimezoneOffset() * 60)},cache:"no-store",credentials:"same-origin",signal:AbortSignal.timeout(5000)});
      if(r.status === 401) clearInterval(reloj);      // no insistir: volvería a pedir la clave
      if(r.ok) pinta(await r.json());
      pie.style.opacity = r.ok ? "" : ".5";
    }catch{pie.style.opacity = ".5";}
    pidiendo = false;
  }
  const reloj = setInterval(mira,10000);
  document.addEventListener("visibilitychange",mira);
  setTimeout(mira,1500);                              // primero, los mandos
})();
