// Test de volumen: busca las bocinas en una grabación y saca el sonido de los vídeos .mov del iPhone.
(function (raiz) {
  "use strict";

  function mediana(a, n) {
    // Ordenación por inserción para ventanas pequeñas.
    for (var i = 1; i < n; i++) {
      var v = a[i], j = i;
      while (j > 0 && a[j - 1] > v) {
        a[j] = a[j - 1];
        j--;
      }
      a[j] = v;
    }
    var k = n >> 1;
    return n & 1 ? a[k] : (a[k - 1] + a[k]) * 0.5;
  }

  function potenciasA(x, hz) {
    // Polos de la ponderación A y transformación bilineal.
    var f = [20.598997, 20.598997, 107.65265, 737.86223,
             12194.217, 12194.217];
    var p = new Float64Array(6);
    var w = Math.tan(Math.PI * 1000 / hz);
    var ganancia = 1;

    for (var i = 0; i < 6; i++) {
      var t = Math.PI * f[i] / hz;
      p[i] = (1 - t) / (1 + t);

      // Cuatro pasos altos y dos pasos bajos, a 0 dB en 1 kHz.
      ganancia *= Math.sqrt(t * t + w * w) /
                  ((1 + t) * (i < 4 ? w : 1));
    }

    var p0 = p[0], p1 = p[1], p2 = p[2];
    var p3 = p[3], p4 = p[4], p5 = p[5];
    var z0 = 0, z1 = 0, z2 = 0, z3 = 0, z4 = 0, z5 = 0;
    var tam = Math.round(hz / 20);
    var n = Math.floor(x.length / tam);
    var pot = new Float64Array(n);
    var factor = ganancia * ganancia / tam;
    var pos = 0;

    // Cascada IIR en doble precisión, sin copiar el audio.
    for (var b = 0; b < n; b++) {
      var suma = 0;
      var fin = pos + tam;

      while (pos < fin) {
        var a = x[pos++];
        var y0 = a + z0;
        z0 = p0 * y0 - a;

        var y1 = y0 + z1;
        z1 = p1 * y1 - y0;

        var y2 = y1 + z2;
        z2 = p2 * y2 - y1;

        var y3 = y2 + z3;
        z3 = p3 * y3 - y2;

        var y4 = y3 + z4;
        z4 = p4 * y4 + y3;

        var y5 = y4 + z5;
        z5 = p5 * y5 + y4;

        suma += y5 * y5;
      }
      pot[b] = suma * factor;
    }

    return pot;
  }

  function analizarBocinas(x, hz, momentos) {
    var corta = { ok: false, motivo: "corta" };
    var silencio = { ok: false, motivo: "silencio" };
    var cantidad = momentos.length;
    var duracion = x.length / hz;

    if (!cantidad) return silencio;

    var ultimo = momentos[cantidad - 1];
    if (duracion < ultimo + 1.5) return corta;

    var pot = potenciasA(x, hz);
    var n = pot.length;
    var m = new Int32Array(cantidad);
    var i, k, j;

    for (k = 0; k < cantidad; k++) {
      m[k] = Math.round(momentos[k] * 20);
    }

    // El percentil bajo estima el ruido sin incluir las bocinas.
    var orden = new Float64Array(pot);
    orden.sort();
    var minimo = 1e-30;
    var base = Math.max(minimo, orden[Math.floor(n * 0.2)]);
    if (orden[n - 1] <= minimo) return silencio;

    var auxiliar = new Float64Array(15);

    function fondo(t) {
      var desde = Math.max(0, t - 18);
      var hasta = Math.min(n, t - 3);
      var cuenta = 0;

      for (var u = desde; u < hasta; u++) {
        auxiliar[cuenta++] = pot[u];
      }
      return cuenta ? Math.max(minimo, mediana(auxiliar, cuenta)) : base;
    }

    // Actividad acotada para que los picos no dominen el ajuste.
    var actividad = new Float64Array(n + 1);
    var log10 = 10 / Math.LN10;

    for (i = 0; i < n; i++) {
      var nivel = log10 * Math.log(Math.max(minimo, pot[i]) / base);
      var valor = Math.min(1, Math.max(0, (nivel - 4) / 18));
      actividad[i + 1] = actividad[i] + valor;
    }

    function media(a, b) {
      var izq = Math.max(0, a);
      var der = Math.min(n, b);
      return der > izq ? (actividad[der] - actividad[izq]) / (b - a) : 0;
    }

    // Puntúa cada posible ataque respecto a su fondo cercano.
    var ataque = new Float64Array(n);
    var sostenido = new Float64Array(n);

    for (i = 0; i < n; i++) {
      var ruido = fondo(i);
      var temprano = 0, cuerpo = 0, previo = 0;

      for (j = -7; j < 24 && i + j < n; j++) {
        if (i + j < 0) continue;

        var dbRel = log10 * Math.log(
          Math.max(minimo, pot[i + j]) / ruido
        );
        var act = Math.min(1, Math.max(0, (dbRel - 4) / 16));

        if (j < 0) {
          previo += act;
        } else {
          cuerpo += act;
          if (j < 9) temprano += act;
        }
      }

      temprano /= 9;
      cuerpo /= 24;
      previo /= 7;

      ataque[i] = 0.55 * temprano + 0.45 * cuerpo - 0.45 * previo;
      sostenido[i] = cuerpo;
    }

    // Se admiten desplazamientos parciales para detectar recortes.
    var minimoOidas = Math.ceil(cantidad / 2);
    var primero = -m[cantidad - minimoOidas] - 6;
    var limite = n - m[minimoOidas - 1] - 6;
    var mejor = -Infinity;
    var mejorT = 0;
    var mejorCuenta = 0;

    for (var t = primero; t <= limite; t++) {
      var puntos = 0;
      var oidas = 0;

      for (k = 0; k < cantidad; k++) {
        var s = t + m[k];

        if (s >= 0 && s < n) {
          puntos += ataque[s];

          // Favorece ataques seguidos de sonido sostenido.
          if (ataque[s] >= 0.22 && sostenido[s] >= 0.12) {
            oidas++;
          }

          puntos += 0.12 * media(s, s + 20);
          puntos -= 0.12 * media(s - 10, s);
        }

        // Los huecos irregulares también forman parte del patrón.
        if (k + 1 < cantidad) {
          var a = s + 42;
          var b = t + m[k + 1] - 3;

          if (b > a) {
            puntos -= 0.65 * media(a, b);
          }
        }
      }

      if (puntos > mejor) {
        mejor = puntos;
        mejorT = t;
        mejorCuenta = oidas;
      }
    }

    if (mejorCuenta < minimoOidas || mejor < 0.16 * cantidad) {
      return silencio;
    }

    // El ataque acústico llega hasta 300 ms después de la orden.
    var inicio = mejorT / 20 - 0.15;
    var maxInicio = duracion - ultimo - 1.5;

    if (inicio < -0.2 || inicio > maxInicio + 0.2) {
      return corta;
    }

    inicio = Math.max(0, Math.min(maxInicio, inicio));

    var bocinas = new Array(cantidad);
    var detectadas = 0;

    for (k = 0; k < cantidad; k++) {
      var inicioTrozo = Math.round((inicio + momentos[k]) * 20);
      var fondoLocal = fondo(inicioTrozo);
      var finalTrozo = Math.min(n, inicioTrozo + 38);

      // Máxima potencia media de seis trozos consecutivos.
      var ventana = 0;
      var maxima = 0;

      for (j = inicioTrozo; j < finalTrozo; j++) {
        ventana += pot[j];
        if (j >= inicioTrozo + 6) ventana -= pot[j - 6];

        if (j >= inicioTrozo + 5 && ventana > maxima) {
          maxima = ventana;
        }
      }

      var sonido = maxima / 6;
      var destaca = log10 * Math.log(
        Math.max(minimo, sonido) / fondoLocal
      );
      var db = null;

      if (destaca >= 8 && sonido > fondoLocal) {
        db = log10 * Math.log(sonido - fondoLocal);
        detectadas++;
      }

      bocinas[k] = { db: db, destaca: destaca };
    }

    if (detectadas < minimoOidas) return silencio;

    return { ok: true, inicio: inicio, bocinas: bocinas };
  }

  if (typeof module !== "undefined" && module.exports) {
    module.exports = { analizarBocinas: analizarBocinas };
  } else {
    raiz.analizarBocinas = analizarBocinas;
  }
})(typeof globalThis !== "undefined" ? globalThis : this);

(function () {
  "use strict";

  const FRECUENCIAS = [
    96000, 88200, 64000, 48000, 44100, 32000, 24000,
    22050, 16000, 12000, 11025, 8000, 7350
  ];

  const MAX_LECTURA = 8 * 1024 * 1024;
  const MAX_HUECO = 1536;

  function comprobar(condicion) {
    if (!condicion) throw new Error("Archivo incoherente");
  }

  function tipo(v, p) {
    return String.fromCharCode(
      v.getUint8(p),
      v.getUint8(p + 1),
      v.getUint8(p + 2),
      v.getUint8(p + 3)
    );
  }

  function uint64(v, p) {
    const n = v.getUint32(p) * 4294967296 + v.getUint32(p + 4);
    comprobar(Number.isSafeInteger(n));
    return n;
  }

  async function leer(archivo, inicio, longitud) {
    comprobar(
      Number.isSafeInteger(inicio) &&
      Number.isSafeInteger(longitud) &&
      inicio >= 0 &&
      longitud >= 0 &&
      longitud <= MAX_LECTURA &&
      inicio <= archivo.size - longitud
    );

    const b = await archivo.slice(inicio, inicio + longitud).arrayBuffer();
    comprobar(b.byteLength === longitud);
    return new Uint8Array(b);
  }

  async function leerMoov(archivo, inicio, longitud) {
    if (longitud <= MAX_LECTURA) {
      return new DataView((await leer(archivo, inicio, longitud)).buffer);
    }

    const datos = new Uint8Array(longitud);

    for (let p = 0; p < longitud; p += MAX_LECTURA) {
      const n = Math.min(MAX_LECTURA, longitud - p);
      datos.set(await leer(archivo, inicio + p, n), p);
    }

    return new DataView(datos.buffer);
  }

  // Recorre las cabeceras sin cargar el contenido de mdat.
  async function indicePrincipal(archivo) {
    const fin = archivo.size;
    const mdats = [];
    let moov = null;
    let p = 0;

    while (p < fin) {
      comprobar(fin - p >= 8);

      const v = new DataView((await leer(archivo, p, 8)).buffer);
      const nombre = tipo(v, 4);
      let tam = v.getUint32(0);
      let cab = 8;

      if (tam === 1) {
        comprobar(fin - p >= 16);
        const ext = await leer(archivo, p + 8, 8);
        tam = uint64(new DataView(ext.buffer), 0);
        cab = 16;
      } else if (tam === 0) {
        tam = fin - p;
      }

      comprobar(tam >= cab && tam <= fin - p);

      if (nombre === "moov") {
        comprobar(moov === null && tam > cab);
        moov = { inicio: p + cab, longitud: tam - cab };
      } else if (nombre === "mdat") {
        mdats.push({ inicio: p + cab, fin: p + tam });
      }

      p += tam;
    }

    comprobar(moov !== null && mdats.length > 0);
    return { moov, mdats };
  }

  // Los límites de cada átomo quedan dentro de su padre.
  function* atomos(v, inicio, fin) {
    comprobar(inicio >= 0 && inicio <= fin && fin <= v.byteLength);

    let p = inicio;

    while (p < fin) {
      comprobar(fin - p >= 8);

      let tam = v.getUint32(p);
      const nombre = tipo(v, p + 4);
      let cab = 8;

      if (tam === 1) {
        comprobar(fin - p >= 16);
        tam = uint64(v, p + 8);
        cab = 16;
      } else if (tam === 0) {
        tam = fin - p;
      }

      comprobar(tam >= cab && tam <= fin - p);

      yield { nombre, inicio: p + cab, fin: p + tam };
      p += tam;
    }
  }

  function hijo(v, padre, nombre) {
    for (const a of atomos(v, padre.inicio, padre.fin)) {
      if (a.nombre === nombre) return a;
    }
    return null;
  }

  // Longitud MPEG-4 codificada en grupos de siete bits.
  function descriptor(v, p, fin) {
    comprobar(p < fin);
    const etiqueta = v.getUint8(p++);
    let longitud = 0;

    for (let i = 0; i < 4; i++) {
      comprobar(p < fin);
      const b = v.getUint8(p++);
      longitud = longitud * 128 + (b & 127);

      if (!(b & 128)) {
        comprobar(longitud <= fin - p);
        return { etiqueta, inicio: p, fin: p + longitud };
      }
    }

    throw new Error("Descriptor inválido");
  }

  function audioSpecificConfig(v, inicio, fin) {
    let pos = inicio * 8;
    const limite = fin * 8;

    function bits(n) {
      comprobar(n <= limite - pos);
      let resultado = 0;

      while (n > 0) {
        const desplazamiento = pos % 8;
        const cantidad = Math.min(n, 8 - desplazamiento);
        const b = v.getUint8(Math.floor(pos / 8));

        resultado = resultado * (1 << cantidad) +
          ((b >> (8 - desplazamiento - cantidad)) &
            ((1 << cantidad) - 1));

        pos += cantidad;
        n -= cantidad;
      }

      return resultado;
    }

    function objeto() {
      const t = bits(5);
      return t === 31 ? 32 + bits(6) : t;
    }

    function frecuencia() {
      const indice = bits(4);
      if (indice === 15) return FRECUENCIAS.indexOf(bits(24));
      return indice < FRECUENCIAS.length ? indice : -1;
    }

    let perfil = objeto();
    const indice = frecuencia();
    const canales = bits(4);

    // SBR y PS anuncian también la frecuencia de extensión.
    if (perfil === 5 || perfil === 29) {
      if (frecuencia() < 0) return null;
      perfil = objeto();
    }

    if (perfil !== 2 || indice < 0 || canales > 7) return null;

    return { perfil: perfil - 1, indice, canales };
  }

  function analizarEsds(v, esds) {
    comprobar(esds.fin - esds.inicio >= 4);

    function buscar(inicio, fin, nivel) {
      let p = inicio;

      while (p < fin) {
        const d = descriptor(v, p, fin);
        p = d.fin;
        let q = d.inicio;

        if (d.etiqueta === 3 && nivel === 0) {
          // ES_Descriptor y sus campos opcionales.
          comprobar(d.fin - q >= 3);
          const flags = v.getUint8(q + 2);
          q += 3;

          if (flags & 128) q += 2;

          if (flags & 64) {
            comprobar(q < d.fin);
            q += 1 + v.getUint8(q);
          }

          if (flags & 32) q += 2;
          comprobar(q <= d.fin);

          const config = buscar(q, d.fin, 1);
          if (config) return config;
        } else if (d.etiqueta === 4 && nivel <= 1) {
          // DecoderConfigDescriptor.
          comprobar(d.fin - q >= 13);

          const formato = v.getUint8(q);
          const flujo = v.getUint8(q + 1) >> 2;

          if (flujo !== 5 || (formato !== 0x40 && formato !== 0x67)) {
            continue;
          }

          const config = buscar(q + 13, d.fin, 2);
          if (config) return config;
        } else if (d.etiqueta === 5 && nivel === 2) {
          // DecoderSpecificInfo.
          return audioSpecificConfig(v, q, d.fin);
        }
      }

      return null;
    }

    return buscar(esds.inicio + 4, esds.fin, 0);
  }

  function analizarMp4a(v, entrada) {
    const p = entrada.inicio;
    comprobar(entrada.fin - p >= 28);

    const version = v.getUint16(p + 8);
    let extra;

    if (version === 0) extra = 0;
    else if (version === 1) extra = 16;
    else if (version === 2) extra = 36;
    else return null;

    const inicio = p + 28 + extra;
    comprobar(inicio <= entrada.fin);

    for (const a of atomos(v, inicio, entrada.fin)) {
      if (a.nombre === "esds") {
        const config = analizarEsds(v, a);
        if (config) return config;
      } else if (a.nombre === "wave") {
        for (const b of atomos(v, a.inicio, a.fin)) {
          if (b.nombre === "esds") {
            const config = analizarEsds(v, b);
            if (config) return config;
          }
        }
      }
    }

    return null;
  }

  function buscarPista(v) {
    for (const trak of atomos(v, 0, v.byteLength)) {
      if (trak.nombre !== "trak") continue;

      const mdia = hijo(v, trak, "mdia");
      if (!mdia) continue;

      const hdlr = hijo(v, mdia, "hdlr");
      if (!hdlr) continue;

      comprobar(hdlr.fin - hdlr.inicio >= 12);
      if (tipo(v, hdlr.inicio + 8) !== "soun") continue;

      const minf = hijo(v, mdia, "minf");
      if (!minf) continue;

      const stbl = hijo(v, minf, "stbl");
      if (!stbl) continue;

      const stsd = hijo(v, stbl, "stsd");
      if (!stsd) continue;

      comprobar(stsd.fin - stsd.inicio >= 8);

      const cantidad = v.getUint32(stsd.inicio + 4);
      const inicio = stsd.inicio + 8;

      comprobar(cantidad <= Math.floor((stsd.fin - inicio) / 8));

      let numero = 0;
      let seleccion = null;

      for (const entrada of atomos(v, inicio, stsd.fin)) {
        numero++;
        comprobar(numero <= cantidad);

        if (!seleccion && entrada.nombre === "mp4a") {
          const config = analizarMp4a(v, entrada);

          if (config) {
            seleccion = { stbl, config, descripcion: numero };
          }
        }
      }

      comprobar(numero === cantidad);
      if (seleccion) return seleccion;
    }

    return null;
  }

  function tabla(v, a, ancho) {
    comprobar(a && a.fin - a.inicio >= 8);

    const cantidad = v.getUint32(a.inicio + 4);
    const inicio = a.inicio + 8;

    comprobar(
      cantidad > 0 &&
      cantidad <= Math.floor((a.fin - inicio) / ancho)
    );

    return { inicio, cantidad };
  }

  function dentroDeMdat(mdats, inicio, longitud) {
    let izq = 0;
    let der = mdats.length - 1;

    while (izq <= der) {
      const medio = Math.floor((izq + der) / 2);
      const m = mdats[medio];

      if (inicio < m.inicio) {
        der = medio - 1;
      } else if (inicio >= m.fin) {
        izq = medio + 1;
      } else {
        return longitud <= m.fin - inicio;
      }
    }

    return false;
  }

  function prepararChunks(v, pista, mdats) {
    const { stbl, descripcion } = pista;
    const stsz = hijo(v, stbl, "stsz");
    const stsc = tabla(v, hijo(v, stbl, "stsc"), 12);
    const stco = hijo(v, stbl, "stco");
    const co64 = hijo(v, stbl, "co64");

    comprobar(!!stco !== !!co64);

    const ancho = co64 ? 8 : 4;
    const offsets = tabla(v, co64 || stco, ancho);

    comprobar(stsz && stsz.fin - stsz.inicio >= 12);

    const fijo = v.getUint32(stsz.inicio + 4);
    const muestras = v.getUint32(stsz.inicio + 8);
    const base = stsz.inicio + 12;

    comprobar(muestras > 0 && fijo <= 8184);

    if (fijo === 0) {
      comprobar(muestras <= Math.floor((stsz.fin - base) / 4));
    }

    const disponible = mdats.reduce(
      (suma, m) => suma + m.fin - m.inicio, 0
    );

    comprobar(
      muestras <= Math.floor(disponible / (fijo || 1)) &&
      offsets.cantidad <= muestras &&
      stsc.cantidad <= offsets.cantidad
    );

    function tamMuestra(i) {
      return fijo || v.getUint32(base + i * 4);
    }

    // Valida las series de stsc antes de crear los chunks.
    let previstas = 0;

    for (let i = 0; i < stsc.cantidad; i++) {
      const p = stsc.inicio + i * 12;
      const primero = v.getUint32(p);
      const porChunk = v.getUint32(p + 4);
      const id = v.getUint32(p + 8);
      const siguiente = i + 1 < stsc.cantidad
        ? v.getUint32(p + 12)
        : offsets.cantidad + 1;

      comprobar(
        (i !== 0 || primero === 1) &&
        primero >= 1 &&
        primero <= offsets.cantidad &&
        siguiente > primero &&
        siguiente <= offsets.cantidad + 1 &&
        porChunk > 0 &&
        id === descripcion &&
        porChunk <= Math.floor(
          (muestras - previstas) / (siguiente - primero)
        )
      );

      previstas += (siguiente - primero) * porChunk;
    }

    comprobar(previstas === muestras);

    const chunks = [];
    let muestra = 0;
    let salida = 0;
    let serie = 0;
    let cargaTotal = 0;

    for (let i = 0; i < offsets.cantidad; i++) {
      if (
        serie + 1 < stsc.cantidad &&
        v.getUint32(stsc.inicio + (serie + 1) * 12) === i + 1
      ) {
        serie++;
      }

      const cantidad = v.getUint32(stsc.inicio + serie * 12 + 4);
      const p = offsets.inicio + i * ancho;
      const inicio = co64 ? uint64(v, p) : v.getUint32(p);

      let longitud = fijo * cantidad;

      if (!fijo) {
        for (let j = 0; j < cantidad; j++) {
          const n = tamMuestra(muestra + j);
          comprobar(n > 0 && n <= 8184);
          longitud += n;
        }
      }

      comprobar(dentroDeMdat(mdats, inicio, longitud));

      cargaTotal += longitud;
      comprobar(cargaTotal <= disponible);

      chunks.push({
        inicio,
        fin: inicio + longitud,
        muestra,
        cantidad,
        salida
      });

      muestra += cantidad;
      salida += longitud + cantidad * 7;

      comprobar(Number.isSafeInteger(salida));
    }

    comprobar(muestra === muestras);

    // Conserva el orden lógico mediante la posición de salida.
    chunks.sort((a, b) => a.inicio - b.inicio);

    for (let i = 1; i < chunks.length; i++) {
      comprobar(chunks[i].inicio >= chunks[i - 1].fin);
    }

    return { chunks, total: salida, tamMuestra };
  }

  function cabeceraADTS(destino, p, config, longitud) {
    const { perfil, indice, canales } = config;

    destino[p] = 0xff;
    destino[p + 1] = 0xf1;
    destino[p + 2] =
      (perfil << 6) | (indice << 2) | (canales >> 2);
    destino[p + 3] =
      ((canales & 3) << 6) | ((longitud >> 11) & 3);
    destino[p + 4] = (longitud >> 3) & 255;
    destino[p + 5] = ((longitud & 7) << 5) | 0x1f;
    destino[p + 6] = 0xfc;
  }

  async function extraerChunks(archivo, plan, config) {
    const { chunks, total, tamMuestra } = plan;
    const resultado = new Uint8Array(total);

    let bloque = null;
    let inicioBloque = 0;
    let finBloque = 0;

    for (let i = 0; i < chunks.length; i++) {
      const chunk = chunks[i];
      let origen = chunk.inicio;
      let destino = chunk.salida;

      for (let j = 0; j < chunk.cantidad; j++) {
        const n = tamMuestra(chunk.muestra + j);

        if (!bloque || origen < inicioBloque || origen + n > finBloque) {
          inicioBloque = origen;
          const limite = origen + Math.min(
            MAX_LECTURA, archivo.size - origen
          );

          finBloque = Math.min(chunk.fin, limite);

          // Agrupa chunks próximos dentro del límite de lectura.
          for (let k = i + 1; k < chunks.length; k++) {
            const siguiente = chunks[k];

            if (
              finBloque >= limite ||
              siguiente.inicio - finBloque > MAX_HUECO ||
              siguiente.inicio >= limite
            ) {
              break;
            }

            finBloque = Math.min(siguiente.fin, limite);
          }

          comprobar(finBloque - origen >= n);
          bloque = await leer(archivo, origen, finBloque - origen);
        }

        cabeceraADTS(resultado, destino, config, n + 7);

        const pos = origen - inicioBloque;
        resultado.set(bloque.subarray(pos, pos + n), destino + 7);

        origen += n;
        destino += n + 7;
      }

      comprobar(origen === chunk.fin);
    }

    return resultado.buffer;
  }

  async function extraerAac(archivo) {
    try {
      if (
        !archivo ||
        typeof archivo.slice !== "function" ||
        !Number.isSafeInteger(archivo.size) ||
        archivo.size < 8
      ) {
        return null;
      }

      const { moov, mdats } = await indicePrincipal(archivo);
      const v = await leerMoov(archivo, moov.inicio, moov.longitud);
      const pista = buscarPista(v);

      if (!pista) return null;

      // Se incluyen todas las muestras, sin aplicar elst.
      const plan = prepararChunks(v, pista, mdats);
      return await extraerChunks(archivo, plan, pista.config);
    } catch (e) {
      return null;
    }
  }

  if (typeof module !== "undefined" && module.exports) {
    module.exports.extraerAac = extraerAac;
  } else {
    globalThis.extraerAac = extraerAac;
  }
})();
