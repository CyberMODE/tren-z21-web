// programas.js
var Programas = (function () {
    "use strict";

    const EPS = 1e-8;

    function clave(i, d) {
        return i * 2 + (d === 1 ? 0 : 1);
    }

    function distancia(a, b) {
        return Math.hypot(b[0] - a[0], b[1] - a[1]);
    }

    function unidad(a, b) {
        const l = distancia(a, b);
        return l > 0.05
            ? [(b[0] - a[0]) / l, (b[1] - a[1]) / l]
            : null;
    }

    function tangente(puntos, principio) {
        if (principio) {
            for (let k = 1; k < puntos.length; k++) {
                const u = unidad(puntos[k - 1], puntos[k]);
                if (u) return u;
            }
        } else {
            for (let k = puntos.length - 1; k > 0; k--) {
                const u = unidad(puntos[k - 1], puntos[k]);
                if (u) return u;
            }
        }
        return null;
    }

    function invertir(u) {
        return u && [-u[0], -u[1]];
    }

    // Cola de prioridad estable para Dijkstra.
    class Cola {
        constructor() {
            this.datos = [];
            this.orden = 0;
        }

        menor(a, b) {
            return a.largo < b.largo ||
                (a.largo === b.largo && a.orden < b.orden);
        }

        poner(elemento) {
            elemento.orden = this.orden++;
            const a = this.datos;
            let n = a.length;
            a.push(elemento);

            while (n > 0) {
                const padre = (n - 1) >> 1;
                if (!this.menor(elemento, a[padre])) break;
                a[n] = a[padre];
                n = padre;
            }

            a[n] = elemento;
        }

        sacar() {
            const a = this.datos;
            if (!a.length) return null;

            const primero = a[0];
            const ultimo = a.pop();

            if (a.length) {
                let n = 0;

                while (true) {
                    let hijo = n * 2 + 1;
                    if (hijo >= a.length) break;

                    if (
                        hijo + 1 < a.length &&
                        this.menor(a[hijo + 1], a[hijo])
                    ) {
                        hijo++;
                    }

                    if (!this.menor(a[hijo], ultimo)) break;
                    a[n] = a[hijo];
                    n = hijo;
                }

                a[n] = ultimo;
            }

            return primero;
        }
    }

    // juntos (opcional): {desvío:{r:[[otro,posición]…],d:[…]}}, los que se mueven con él.
    // placa (opcional): {centro:[x,y], puente:cm, nodos:[nodo de cada vía que llega]}.
    // El puente es un bloque más («placa») con una vía recta por salida: la misma
    // vía física vista en cada posición. Se entra por una y, tras el giro, se sale por otra.
    function red({ vias, de, bloques, ramas = {}, juntos = {}, placa = null }) {
        const salidas = [];
        let bloquePlaca = -1;

        if (placa) {
            vias = vias.slice();
            de = Array.from(de);
            bloques = bloques.slice();
            bloquePlaca = bloques.length;
            bloques.push({ num: "placa", desv: false, detector: true, placa: true });

            const [cx, cy] = placa.centro;
            const radio = placa.puente / 2;

            for (const nodo of placa.nodos) {
                const i = vias.findIndex(v => v[0] === nodo || v[1] === nodo);
                if (i < 0) continue;

                const haciaPlaca = vias[i][1] === nodo;
                const puntos = vias[i][4];
                const borde = haciaPlaca ? puntos[puntos.length - 1] : puntos[0];
                const angulo = Math.atan2(borde[1] - cy, borde[0] - cx);
                const ux = Math.cos(angulo), uy = Math.sin(angulo);
                const q = [cx + radio * ux, cy + radio * uy];
                const k = salidas.length;
                const via = vias.length;

                // Trozo fijo entre la vía y el foso, del mismo cantón que la vía.
                vias.push([
                    nodo, "placa>" + nodo, distancia(borde, q), 0, [borde, q],
                    haciaPlaca ? vias[i][5] : -vias[i][5]
                ]);
                de.push(de[i]);

                vias.push([
                    "placa>" + nodo, "placa<" + nodo, placa.puente, 0,
                    [q, [cx - radio * ux, cy - radio * uy]], 1
                ]);
                de.push(bloquePlaca);

                salidas.push({ k, nodo, angulo, fija: via, puente: via + 1 });
            }
        }

        const porNumero = new Map();
        const porNodo = new Map();
        const estados = new Array(vias.length * 2);
        const longitudes = bloques.map(() => 0);
        const extremos = bloques.map(() => ({}));
        const geometria = new Array(vias.length);
        const cacheRutas = new Map();

        bloques.forEach((b, k) => {
            porNumero.set(String(b.num), k);
        });

        function indice(num) {
            return porNumero.get(String(num));
        }

        function agregarNodo(nodo, estado) {
            if (!porNodo.has(nodo)) porNodo.set(nodo, []);
            porNodo.get(nodo).push(estado);
        }

        for (let i = 0; i < vias.length; i++) {
            const [a, b, largo, grupo, puntos, lado] = vias[i];
            const inicio = tangente(puntos, true);
            const final = tangente(puntos, false);
            const acumulado = [0];

            for (let j = 1; j < puntos.length; j++) {
                acumulado.push(
                    acumulado[j - 1] + distancia(puntos[j - 1], puntos[j])
                );
            }

            geometria[i] = {
                puntos,
                acumulado,
                total: acumulado[acumulado.length - 1] || 0,
                largo: Number(largo)
            };

            longitudes[de[i]] += Number(largo);

            for (const d of [1, -1]) {
                const e = {
                    i,
                    d,
                    id: clave(i, d),
                    bloque: de[i],
                    largo: Number(largo),
                    sentido: d * lado > 0 ? 1 : -1,
                    origen: d === 1 ? a : b,
                    destino: d === 1 ? b : a,
                    entrada: d === 1 ? inicio : invertir(final),
                    salida: d === 1 ? final : invertir(inicio),
                    siguientes: [],
                    anteriores: [],
                    extremo: false,
                    rama: ramas[i] || null
                };

                estados[e.id] = e;
                agregarNodo(e.origen, e);
            }
        }

        for (const e of estados) {
            const candidatos = porNodo.get(e.destino) || [];

            for (const otro of candidatos) {
                if (e.i === otro.i || !e.salida || !otro.entrada) continue;

                const producto =
                    e.salida[0] * otro.entrada[0] +
                    e.salida[1] * otro.entrada[1];

                if (producto > 0.8) {
                    e.siguientes.push(otro);
                    otro.anteriores.push(e);
                }
            }

            e.siguientes.sort((a, b) => a.i - b.i || b.d - a.d);
        }

        // Desde el puente, con giro, se puede salir por cualquiera de las vías.
        for (const x of salidas) {
            const e = estados[clave(x.puente, 1)];
            e.salidaPlaca = x.k;
            e.giros = salidas.map(y => ({ k: y.k, e: estados[clave(y.fija, -1)] }));
        }

        for (const e of estados) {
            e.anteriores.sort((a, b) => a.i - b.i || b.d - a.d);

            e.extremo = !e.siguientes.length ||
                e.siguientes.some(s => s.bloque !== e.bloque);

            if (e.extremo) {
                const tabla = extremos[e.bloque];
                const anterior = tabla[e.sentido];

                if (!anterior || e.i < anterior.i) {
                    tabla[e.sentido] = e;
                }
            }
        }

        function sentidos(num) {
            const k = indice(num);
            const resultado = {};

            if (k === undefined) return resultado;

            for (const d of [1, -1]) {
                const e = extremos[k][d];
                if (e) resultado[d] = { i: e.i, d: e.d };
            }

            return resultado;
        }

        // Una etiqueta domina a otra si impone menos restricciones
        // y llega al mismo estado con una distancia igual o menor.
        function compatiblePorInclusion(a, b) {
            if (a === b) return true;
            if (a.size > b.size) return false;

            for (const [id, posicion] of a) {
                if (b.get(id) !== posicion) return false;
            }

            return true;
        }

        function buscarRuta(origen, destino, conPlaca, forzar) {
            const cola = new Cola();
            const etiquetas = new Map();
            const vacio = new Map();

            function insertar(e, anterior, largo, posiciones, fuera, giro, giradoAntes) {
                if (e.bloque === bloquePlaca && !conPlaca) return;

                if (e.rama) {
                    const id = String(e.rama[0]);
                    const posicion = e.rama[1];
                    const previa = posiciones.get(id);

                    if (previa !== undefined && previa !== posicion) return;

                    if (previa === undefined) {
                        posiciones = new Map(posiciones);
                        posiciones.set(id, posicion);
                    }
                }

                const salio = fuera || e.bloque !== origen.bloque;
                const girado = !!giradoAntes || giro !== undefined;
                const claveEstado = e.id * 4 + (salio ? 1 : 0) + (girado ? 2 : 0);
                let lista = etiquetas.get(claveEstado);

                if (!lista) {
                    lista = [];
                    etiquetas.set(claveEstado, lista);
                }

                for (const otra of lista) {
                    if (
                        !otra.descartada &&
                        otra.largo <= largo &&
                        compatiblePorInclusion(otra.posiciones, posiciones)
                    ) {
                        return;
                    }
                }

                for (const otra of lista) {
                    if (
                        !otra.descartada &&
                        largo <= otra.largo &&
                        compatiblePorInclusion(posiciones, otra.posiciones)
                    ) {
                        otra.descartada = true;
                    }
                }

                const etiqueta = {
                    e,
                    anterior,
                    largo,
                    posiciones,
                    salio,
                    giro,
                    girado,
                    descartada: false
                };

                lista.push(etiqueta);
                cola.poner(etiqueta);
            }

            for (const s of origen.siguientes) {
                insertar(s, null, s.largo, vacio, false);
            }

            while (cola.datos.length) {
                const actual = cola.sacar();
                if (actual.descartada) continue;

                const e = actual.e;
                const enDestino = (!forzar || actual.girado) && e.bloque === destino &&
                    (destino !== origen.bloque || actual.salio);

                if (enDestino && e.extremo) {
                    const pasos = [];
                    const numeros = [];
                    let cursor = actual;

                    while (cursor) {
                        const p = { i: cursor.e.i, d: cursor.e.d };
                        if (cursor.giro !== undefined) p.giro = cursor.giro;
                        pasos.push(p);
                        cursor = cursor.anterior;
                    }

                    pasos.reverse();

                    let anterior = origen.bloque;

                    for (const p of pasos) {
                        const k = de[p.i];

                        if (k !== anterior) {
                            numeros.push(bloques[k].num);
                            anterior = k;
                        }
                    }

                    return {
                        pasos,
                        desvios: Object.fromEntries(actual.posiciones),
                        bloques: numeros,
                        largo: pasos.reduce((t, p) => t + estados[clave(p.i, p.d)].largo, 0)
                    };
                }

                for (const s of e.siguientes) {
                    if (enDestino && s.bloque !== destino) continue;

                    insertar(
                        s,
                        actual,
                        actual.largo + s.largo,
                        actual.posiciones,
                        actual.salio,
                        undefined,
                        actual.girado
                    );
                }

                // Solo se pasa por la placa si no hay otro camino. Con el tren
                // entero en el puente, los desvíos de antes ya se pueden mover.
                for (const g of e.giros || []) {
                    insertar(
                        g.e,
                        actual,
                        actual.largo + g.e.largo + 100000,
                        vacio,
                        actual.salio,
                        g.k
                    );
                }
            }

            return null;
        }

        // «ocupa»: largo del tren más el margen; si no cabe en el puente, no pasa por la placa.
        // «forzar»: tiene que pasar por la placa (para dar la vuelta a la locomotora).
        function ruta(estado, numDestino, ocupa = 0, forzar = false) {
            if (!estado || (estado.d !== 1 && estado.d !== -1)) return null;

            const origen = estados[clave(estado.i, estado.d)];
            const destino = indice(numDestino);

            if (!origen || destino === undefined || bloques[destino].desv || destino === bloquePlaca) {
                return null;
            }

            const conPlaca = !!placa && ocupa <= placa.puente + EPS;
            const llave = origen.id + "/" + destino + "/" + conPlaca + "/" + forzar;

            if (!cacheRutas.has(llave)) {
                cacheRutas.set(llave, buscarRuta(origen, destino, conPlaca, forzar));
            }

            const resultado = cacheRutas.get(llave);
            if (!resultado) return null;

            return {
                pasos: resultado.pasos.map(p => ({ ...p })),
                desvios: { ...resultado.desvios },
                bloques: resultado.bloques.slice(),
                largo: resultado.largo
            };
        }

        // Convierte centímetros de vía en una posición de la polilínea.
        function posicion(e, desplazamiento) {
            const g = geometria[e.i];
            const puntos = g.puntos;
            const acumulado = g.acumulado;

            if (puntos.length < 2 || !g.total || !g.largo) {
                const p = puntos[0] || [0, 0];
                return { x: p[0], y: p[1], angulo: 0 };
            }

            const proporcion = Math.max(
                0,
                Math.min(1, desplazamiento / g.largo)
            );

            const s = (e.d === 1 ? proporcion : 1 - proporcion) * g.total;

            let izquierda = 0;
            let derecha = puntos.length - 1;

            while (derecha - izquierda > 1) {
                const medio = (izquierda + derecha) >> 1;

                if (acumulado[medio] <= s) izquierda = medio;
                else derecha = medio;
            }

            while (
                derecha < puntos.length - 1 &&
                acumulado[derecha] - acumulado[izquierda] < EPS
            ) {
                derecha++;
            }

            while (
                izquierda > 0 &&
                acumulado[derecha] - acumulado[izquierda] < EPS
            ) {
                izquierda--;
            }

            const a = puntos[izquierda];
            const b = puntos[derecha];
            const l = acumulado[derecha] - acumulado[izquierda];
            const f = l > EPS ? (s - acumulado[izquierda]) / l : 0;

            return {
                x: a[0] + (b[0] - a[0]) * f,
                y: a[1] + (b[1] - a[1]) * f,
                angulo: Math.atan2(
                    (b[1] - a[1]) * e.d,
                    (b[0] - a[0]) * e.d
                )
            };
        }

        function dibujarTrozo(e, desde, hasta, puntos) {
            const g = geometria[e.i];
            const a = posicion(e, desde);
            const b = posicion(e, hasta);

            function agregar(x, y) {
                const ultimo = puntos[puntos.length - 1];

                if (
                    !ultimo ||
                    Math.abs(ultimo[0] - x) > EPS ||
                    Math.abs(ultimo[1] - y) > EPS
                ) {
                    puntos.push([x, y]);
                }
            }

            agregar(a.x, a.y);

            if (g.total > EPS) {
                const n = g.puntos.length;

                for (
                    let j = e.d === 1 ? 1 : n - 2;
                    j > 0 && j < n - 1;
                    j += e.d
                ) {
                    const s = (
                        e.d === 1
                            ? g.acumulado[j]
                            : g.total - g.acumulado[j]
                    ) * g.largo / g.total;

                    if (s > desde + EPS && s < hasta - EPS) {
                        agregar(g.puntos[j][0], g.puntos[j][1]);
                    }
                }
            }

            agregar(b.x, b.y);
        }

        const resultado = { sentidos, ruta };

        Object.defineProperty(resultado, "_datos", {
            value: {
                vias,
                de,
                bloques,
                ramas,
                juntos,
                estados,
                indice,
                extremos,
                longitudes,
                posicion,
                dibujarTrozo,
                placa,
                salidas,
                bloquePlaca
            }
        });

        return resultado;
    }

    function simulador(red, programa, opciones = {}) {
        const {
            bloques,
            estados,
            indice,
            extremos,
            longitudes,
            posicion,
            dibujarTrozo,
            placa,
            salidas,
            bloquePlaca,
            juntos
        } = red._datos;

        const aceleracion = Number(opciones.aceleracion ?? 8);
        const margen = Number(opciones.margen ?? 3);
        const segundosVuelta = Number(opciones.vueltaPlaca ?? 60);
        const definiciones = programa.trenes || [];
        const errores = [];
        const eventos = [];
        const trenes = [];
        const internos = [];
        const desvios = {};
        const propietarios = new Int32Array(bloques.length);
        const iniciales = new Map();

        propietarios.fill(-1);

        // Ángulo del puente (radianes) y adónde gira, si está girando.
        const puente = { angulo: salidas.length ? salidas[0].angulo : 0, meta: null };

        let tiempo = 0;
        let tiempoBloqueado = 0;

        const sim = {
            errores,
            trenes,
            eventos,
            desvios,
            placa: placa ? { angulo: puente.angulo, gira: false } : null,
            paso,
            ocupados,
            // Para las pruebas: desvíos mal puestos bajo un tren o en su camino.
            enFalso: () => internos.flatMap(t => t.piezas.filter(q =>
                q.fin > t.s - t.largo + EPS && q.e.rama &&
                desvios[String(q.e.rama[0])] !== q.e.rama[1] &&
                desvios[String(q.e.rama[0])] !== undefined
            )).length,
            senales: verSenales,
            usados: () => Array.from(usados.values()),
            t: 0,
            fin: false,
            bloqueo: false
        };

        if (!Number.isFinite(aceleracion) || aceleracion <= 0) {
            errores.push("La aceleración debe ser mayor que cero.");
        }

        if (!Number.isFinite(margen) || margen < 0) {
            errores.push("El margen debe ser un número no negativo.");
        }

        function error(tren, texto) {
            const mensaje = tren.nombre + ": " + texto;
            if (!errores.includes(mensaje)) errores.push(mensaje);
        }

        function evento(tren, tipo, datos = {}) {
            eventos.push({
                t: tiempo,
                tren: tren.id,
                tipo,
                ...datos
            });

            if (eventos.length > 200) {
                eventos.splice(0, eventos.length - 200);
            }
        }

        function ocupados() {
            const resultado = {};

            for (let k = 0; k < propietarios.length; k++) {
                if (propietarios[k] >= 0) {
                    resultado[bloques[k].num] = propietarios[k];
                }
            }

            return resultado;
        }

        // Una señal está en verde mientras un tren que aún no la ha pasado tiene el
        // camino apartado más allá; si no, en rojo.
        function verSenales() {
            const verdes = new Set();

            for (const tren of internos) {
                for (let j = tren.cabeza; j + 1 < tren.piezas.length; j++) {
                    if (tren.piezas[j].e.bloque !== tren.piezas[j + 1].e.bloque) {
                        verdes.add(tren.piezas[j].e.id);
                    }
                }
            }

            return Array.from(senales.values(), x => ({ ...x, verde: verdes.has(x.id) }));
        }

        function comprobarCanton(tren, num, inicio) {
            const k = indice(num);

            if (k === undefined) {
                error(tren, "El cantón " + num + " no existe.");
                return false;
            }

            if (bloques[k].desv) {
                error(
                    tren,
                    inicio
                        ? "El cantón inicial " + num + " es una zona de desvíos."
                        : "No se puede parar en el cantón de desvíos " + num + "."
                );
                return false;
            }

            if (tren.largo + margen > longitudes[k] + EPS) {
                error(
                    tren,
                    "El tren no cabe en el cantón " + num +
                    " con el margen de parada de " + margen + " cm."
                );
                return false;
            }

            return true;
        }

        // Desvíos que mueven los programas y en qué posición los piden.
        const usados = new Map();

        // Azar propio, con semilla: la misma simulación se puede repetir.
        let semilla = (Number(opciones.semilla ?? 1) >>> 0) || 1;

        function azar() {
            semilla ^= semilla << 13;
            semilla ^= semilla >>> 17;
            semilla ^= semilla << 5;
            return (semilla >>> 0) / 4294967296;
        }

        // Trenes que dan la vuelta: el mismo trozo, recorrido al revés.
        function reves(e) {
            return estados[clave(e.i, -e.d)];
        }

        // Diferencia entre dos ángulos, de -vuelta/2 a vuelta/2.
        function diferencia(hasta, desde, vuelta) {
            const x = (hasta - desde) / vuelta;
            return (x - Math.round(x)) * vuelta;
        }

        // El puente vacío vale en sus dos posiciones: gira lo menos posible.
        function alinear(angulo) {
            const falta = diferencia(angulo, puente.angulo, Math.PI);
            if (Math.abs(falta) < 1e-6) return true;
            puente.meta = puente.angulo + falta;
            return false;
        }

        function girarPuente(dt) {
            if (puente.meta === null) return;

            const falta = puente.meta - puente.angulo;
            const avance = 2 * Math.PI / segundosVuelta * dt;

            if (Math.abs(falta) <= avance) {
                puente.angulo = puente.meta;
                puente.meta = null;
            } else {
                puente.angulo += Math.sign(falta) * avance;
            }
        }

        // Cambio de sentido: la cola pasa a ser la cabeza, en el mismo sitio.
        function invertirTren(tren) {
            const s = tren.s;
            const cola = s - tren.largo;
            const vuelta = x => s + cola - x;

            tren.piezas = tren.piezas
                .filter(q => q.fin > cola + EPS && q.inicio < s - EPS)
                .reverse()
                .map(q => ({
                    e: reves(q.e),
                    inicio: vuelta(q.fin),
                    fin: vuelta(q.inicio)
                }));
            tren.reservas = tren.reservas.reverse().map(q => ({
                k: q.k,
                inicio: vuelta(q.fin),
                fin: vuelta(q.inicio)
            }));
            tren.cabeza = tren.piezas.length - 1;
            tren.finalReservado = tren.piezas[tren.cabeza].fin;
            tren.bloqueCabeza = tren.piezas[tren.cabeza].e.bloque;
            tren.publico.num = bloques[tren.bloqueCabeza].num;
            evento(tren, "invierte");
        }

        function empezarGiro(tren, p) {
            liberarCola(tren);

            const e = tren.piezas[tren.cabeza].e;
            const cabeza = salidas[e.salidaPlaca].angulo + Math.PI;

            tren.giro = p;
            tren.giroDesde = puente.angulo;
            puente.meta = puente.angulo +
                diferencia(salidas[p.salida].angulo, cabeza, 2 * Math.PI);
            tren.publico.estado = "espera";
            tren.publico.motivo = "Girando";
            evento(tren, "gira", { salida: salidas[p.salida].nodo });
        }

        function acabarGiro(tren) {
            const pieza = tren.piezas[tren.cabeza];

            pieza.e = estados[clave(salidas[tren.giro.salida].puente, -1)];
            tren.instruccion = tren.giro.siguiente;
            tren.giro = null;
            iniciarInstruccion(tren);
        }

        function motivoVia(tren) {
            if (tren.obstaculo === null) return "Esperando vía libre";
            if (tren.obstaculo !== "placa") return "Esperando el cantón " + tren.obstaculo;
            return propietarios[bloquePlaca] === tren.id
                ? "Esperando a que gire la placa"
                : "Esperando la placa giratoria";
        }

        // Agrupa la ruta en reservas indivisibles que terminan
        // en el siguiente cantón donde es posible detenerse.
        function dividirRuta(ruta, origen, instruccion) {
            const grupos = [];
            let grupo = null;

            for (const p of ruta.pasos) {
                const e = estados[clave(p.i, p.d)];

                if (!grupo || grupo.k !== e.bloque) {
                    grupo = {
                        k: e.bloque,
                        piezas: [],
                        largo: 0
                    };
                    grupos.push(grupo);
                }

                grupo.piezas.push(e);
                grupo.largo += e.largo;
            }

            const tramos = [];
            let tramo = null;

            for (const g of grupos) {
                if (!tramo) {
                    tramo = {
                        grupos: [],
                        largo: 0,
                        cambios: new Map(),
                        instruccion,
                        ultimo: false
                    };
                }

                tramo.grupos.push(g);
                tramo.largo += g.largo;

                for (const e of g.piezas) {
                    if (e.rama) {
                        tramo.cambios.set(String(e.rama[0]), e.rama[1]);
                    }
                }

                // Desvíos que se mueven a la vez: el triple tiene dos motores, y dos
                // desvíos con la misma dirección van siempre a una. Lo que pide la
                // propia ruta manda.
                for (const [id, posicion] of Array.from(tramo.cambios)) {
                    for (const [otro, suya] of (juntos[id] || {})[posicion] || []) {
                        if (!tramo.cambios.has(otro)) tramo.cambios.set(otro, suya);
                        else if (tramo.cambios.get(otro) !== suya) tramo.choque = true;
                    }
                }

                const continuacionInicial =
                    g === grupos[0] &&
                    g.k === origen.bloque &&
                    grupos.length > 1;

                if (!bloques[g.k].desv && !continuacionInicial) {
                    tramos.push(tramo);
                    tramo = null;
                }
            }

            if (tramo) tramos.push(tramo);

            if (tramos.length) {
                tramos[tramos.length - 1].ultimo = true;
            }

            return tramos;
        }

        // Señales: el final de cada cantón por el que algún programa sale.
        const senales = new Map();

        function apuntarSenales(origen, pasosOrden) {
            let e = origen;

            for (const q of pasosOrden) {
                const sigue = estados[clave(q.i, q.d)];

                if (
                    sigue.bloque !== e.bloque && !bloques[e.bloque].desv &&
                    e.bloque !== bloquePlaca && !senales.has(e.id)
                ) {
                    const p = posicion(e, e.largo);
                    senales.set(e.id, {
                        id: e.id, num: bloques[e.bloque].num,
                        x: p.x, y: p.y, angulo: p.angulo
                    });
                }
                e = sigue;
            }
        }

        // Cada paso se compila una vez por cada situación en la que se llega a él
        // (vía, sentido y, si el tren da la vuelta, lo que tiene debajo). Así valen
        // las repeticiones y las órdenes con varios destinos posibles.
        function compilar(tren, origen) {
            const pasos = tren.def.pasos || [];
            const repite = !!tren.def.repite;

            if (!pasos.length) return null;

            const invierte = pasos.some(p => p.a === "invierte");
            const hechas = new Map();
            const pendientes = [];

            // Vía que hay bajo el tren, sin lo que ya queda detrás de la cola.
            function recortar({ actual, camino, sobra }) {
                let falta = sobra + tren.largo;
                let n = camino.length;
                while (n > 0 && falta > EPS) falta -= camino[--n].largo;
                return { actual, camino: camino.slice(n), sobra };
            }

            function invertir({ camino, sobra }) {
                let n = camino.length - 1;
                let x = sobra;
                while (n > 0 && camino[n].largo <= x + EPS) x -= camino[n--].largo;

                const nuevo = [];
                let y = x + tren.largo;
                while (n > 0 && y > camino[n].largo + EPS) {
                    nuevo.push(reves(camino[n]));
                    y -= camino[n--].largo;
                }
                nuevo.push(reves(camino[n]));

                const actual = nuevo[nuevo.length - 1];
                return { actual, camino: nuevo, sobra: Math.max(0, actual.largo - y) };
            }

            function pedir(j, estado) {
                if (j === pasos.length) {
                    if (!repite) return null;
                    j = 0;
                }

                if (invierte) estado = recortar(estado);

                const llave = j + "/" + estado.actual.id + (invierte
                    ? "/" + estado.sobra.toFixed(2) + "/" + estado.camino.map(e => e.id).join()
                    : "");
                let x = hechas.get(llave);

                if (!x) {
                    const p = pasos[j];
                    x = {
                        a: p.a, indice: j, c: p.c, v: Number(p.v), s: Number(p.s ?? 0),
                        f: p.f, tramos: [], siguiente: null
                    };
                    hechas.set(llave, x);
                    pendientes.push([x, estado]);
                }

                return x;
            }

            // Rellena «orden» para ir al cantón c; devuelve false si no hay camino.
            function ir(orden, c, estado) {
                const p = pasos[orden.indice];
                const desde = { i: estado.actual.i, d: estado.actual.d };
                const r = red.ruta(desde, c, tren.largo + margen, !!p.placa);

                if (!r || !r.pasos.length) {
                    error(
                        tren,
                        placa && red.ruta(desde, c, 0, !!p.placa)
                            ? "Para ir al cantón " + c + " en el paso " + (orden.indice + 1) +
                            " hay que pasar por la placa giratoria, y el tren no cabe en el puente (" +
                            String(placa.puente).replace(".", ",") + " cm)."
                            : "No hay ruta posible desde el cantón " +
                            bloques[estado.actual.bloque].num +
                            " hasta el cantón " + c +
                            " en el paso " + (orden.indice + 1) + "."
                    );
                    return false;
                }

                let actual = estado.actual;
                let camino = estado.camino.slice();
                let tramo = [];

                // Cada paso por la placa parte la orden: llegar al puente, girar y seguir.
                const cerrar = () => {
                    apuntarSenales(actual, tramo);
                    orden.tramos = dividirRuta({ pasos: tramo }, actual, orden);

                    if (orden.tramos.some(t => t.choque)) {
                        error(
                            tren,
                            "En el paso " + (orden.indice + 1) + ", la ruta pide posiciones " +
                            "distintas a dos desvíos que se mueven a la vez."
                        );
                    }

                    for (const t of orden.tramos) {
                        for (const [id, posicion] of t.cambios) {
                            usados.set(id + "/" + posicion + "/" + tren.id, {
                                id, posicion, tren: tren.id
                            });
                        }
                    }

                    camino.push(...tramo.map(q => estados[clave(q.i, q.d)]));
                    actual = camino[camino.length - 1];
                    tramo = [];
                };

                for (const q of r.pasos) {
                    if (q.giro !== undefined) {
                        cerrar();
                        actual = estados[clave(salidas[q.giro].puente, -1)];
                        camino = [actual];

                        const sigue = { ...orden, c, tramos: [], siguiente: null };

                        orden.c = "placa";
                        orden.siguiente = {
                            a: "giro", indice: orden.indice, salida: q.giro, s: 0, siguiente: sigue
                        };
                        orden = sigue;
                    }
                    tramo.push(q);
                }

                cerrar();
                orden.siguiente = pedir(orden.indice + 1, { actual, camino, sobra: margen });
                return true;
            }

            const primero = pedir(0, {
                actual: origen, camino: tren.piezas.map(q => q.e), sobra: margen
            });

            while (pendientes.length) {
                const [x, estado] = pendientes.shift();

                if (hechas.size > 5000) {
                    error(tren, "El programa es demasiado complicado.");
                    break;
                }

                if (x.a === "ir" && Array.isArray(pasos[x.indice].cs)) {
                    // Se elige al llegar el momento, entre las que estén libres.
                    x.a = "elige";
                    x.opciones = [];

                    for (const c of pasos[x.indice].cs) {
                        const o = {
                            ...x, a: "ir", c, opciones: null, tramos: [], siguiente: null
                        };
                        if (ir(o, c, estado)) x.opciones.push({ k: indice(c), orden: o });
                    }
                } else if (x.a === "ir") {
                    ir(x, x.c, estado);
                } else {
                    x.siguiente = pedir(
                        x.indice + 1, x.a === "invierte" ? invertir(estado) : estado
                    );
                }
            }

            return primero;
        }

        // Las posiciones longitudinales son absolutas dentro del
        // recorrido de cada tren, incluso después de varias vueltas.
        function colocarInicial(tren, extremo) {
            const piezas = [];
            const vistos = new Set();

            let e = extremo;
            let final = margen;
            let inicio = final;

            while (e && !vistos.has(e.id)) {
                vistos.add(e.id);
                inicio = final - e.largo;

                piezas.push({
                    e,
                    inicio,
                    fin: final
                });

                if (inicio <= -tren.largo + EPS) break;

                final = inicio;

                e = e.anteriores.find(
                    a => a.bloque === extremo.bloque &&
                        !vistos.has(a.id) &&
                        a.sentido === extremo.sentido
                ) || e.anteriores.find(
                    a => a.bloque === extremo.bloque &&
                        !vistos.has(a.id)
                );
            }

            if (inicio > -tren.largo + EPS) {
                error(
                    tren,
                    "No hay longitud continua suficiente para colocar el tren " +
                    "en el cantón inicial " + bloques[extremo.bloque].num + "."
                );
            }

            tren.piezas = piezas.reverse();
            tren.reservas.push({
                k: extremo.bloque,
                inicio,
                fin: margen
            });

            tren.cuentas.set(extremo.bloque, 1);
            tren.finalReservado = margen;
            tren.bloqueCabeza = extremo.bloque;
            tren.cabeza = 0;

            while (
                tren.cabeza + 1 < tren.piezas.length &&
                tren.piezas[tren.cabeza].fin <= EPS
            ) {
                tren.cabeza++;
            }
        }

        for (let id = 0; id < definiciones.length; id++) {
            const def = definiciones[id];
            const nombre = def.nombre || "Tren " + (id + 1);

            const publico = {
                dir: def.dir,
                nombre,
                x: 0,
                y: 0,
                angulo: 0,
                v: 0,
                num: def.inicio,
                estado: "parado",
                motivo: "",
                paso: 0,
                cuerpo: []
            };

            const tren = {
                id,
                def,
                nombre,
                publico,
                largo: Number(def.largo),
                s: 0,
                v: 0,
                piezas: [],
                cabeza: 0,
                reservas: [],
                cuentas: new Map(),
                finalReservado: 0,
                bloqueCabeza: -1,
                instruccion: null,
                pendiente: null,
                indiceTramo: 0,
                planes: [],
                espera: 0,
                esperandoVia: false,
                terminado: false,
                giro: null,
                giroDesde: 0,
                obstaculo: null
            };

            trenes.push(publico);
            internos.push(tren);

            if (!Number.isFinite(tren.largo) || tren.largo <= 0) {
                error(tren, "La longitud del tren debe ser mayor que cero.");
            }

            const k = indice(def.inicio);
            comprobarCanton(tren, def.inicio, true);

            if (k !== undefined) {
                if (iniciales.has(k)) {
                    const otro = iniciales.get(k);

                    error(
                        tren,
                        "Comparte el cantón inicial " + def.inicio +
                        " con " + otro.nombre + "."
                    );

                    error(
                        otro,
                        "Comparte el cantón inicial " + def.inicio +
                        " con " + nombre + "."
                    );
                } else {
                    iniciales.set(k, tren);
                    propietarios[k] = id;
                }
            }

            const pasos = Array.isArray(def.pasos) ? def.pasos : [];

            for (let j = 0; j < pasos.length; j++) {
                const p = pasos[j];

                if (p.a === "ir") {
                    const velocidad = Number(p.v);

                    if (!Number.isFinite(velocidad) || velocidad <= 0) {
                        error(
                            tren,
                            "La velocidad del paso " + (j + 1) +
                            " debe ser mayor que cero."
                        );
                    }

                    const siguiente = pasos[j + 1] ||
                        (def.repite ? pasos[0] : null);

                    if (Array.isArray(p.cs) && !p.cs.length) {
                        error(tren, "En el paso " + (j + 1) + " no hay ninguna vía para elegir.");
                    }

                    for (const c of Array.isArray(p.cs) ? p.cs : [p.c]) {
                        if (indice(c) === undefined) {
                            error(tren, "El cantón " + c + " no existe.");
                        } else if (bloques[indice(c)].desv) {
                            error(tren, "El destino " + c + " es una zona de desvíos.");
                        } else if (
                            !siguiente || siguiente.a !== "ir" || Array.isArray(siguiente.cs)
                        ) {
                            comprobarCanton(tren, c, false);
                        }
                    }
                } else if (p.a === "invierte") {
                    continue;
                } else if (p.a === "espera" || p.a === "funcion") {
                    const segundos = Number(p.s ?? 0);

                    if (!Number.isFinite(segundos) || segundos < 0) {
                        error(
                            tren,
                            "La duración del paso " + (j + 1) +
                            " debe ser no negativa."
                        );
                    }
                } else {
                    error(tren, "Acción desconocida en el paso " + (j + 1) + ".");
                }
            }

            if (k === undefined || bloques[k].desv) continue;

            const extremo = extremos[k][def.sentido];

            if (!extremo) {
                error(
                    tren,
                    "No hay salida en el sentido indicado desde el cantón " +
                    def.inicio + "."
                );
                continue;
            }

            if (Number.isFinite(tren.largo) && tren.largo > 0) {
                colocarInicial(tren, extremo);
            }

            tren.instruccion = compilar(tren, extremo);

            if (
                def.repite &&
                pasos.length &&
                !pasos.some(p => p.a === "ir" || Number(p.s) > 0)
            ) {
                error(tren, "La repetición no consume tiempo ni recorre vía.");
            }
        }

        function actualizarDibujo(tren) {
            if (!tren.piezas.length) return;

            const publico = tren.publico;
            const pieza = tren.piezas[tren.cabeza];

            if (!pieza) return;

            const p = posicion(pieza.e, tren.s - pieza.inicio);

            publico.x = p.x;
            publico.y = p.y;
            publico.angulo = p.angulo;
            publico.v = tren.v;
            publico.num = bloques[pieza.e.bloque].num;

            const cuerpo = [];
            const cola = tren.s - tren.largo;

            for (let j = 0; j <= tren.cabeza; j++) {
                const parte = tren.piezas[j];

                if (parte.fin < cola - EPS) continue;
                if (parte.inicio > tren.s + EPS) break;

                const desde = Math.max(0, cola - parte.inicio);
                const hasta = Math.min(
                    parte.e.largo,
                    tren.s - parte.inicio
                );

                if (hasta >= desde - EPS) {
                    dibujarTrozo(parte.e, desde, hasta, cuerpo);
                }
            }

            if (tren.giro) {
                const a = puente.angulo - tren.giroDesde;
                const [cx, cy] = placa.centro;
                const co = Math.cos(a), se = Math.sin(a);
                const gira = (x, y) => [
                    cx + (x - cx) * co - (y - cy) * se,
                    cy + (x - cx) * se + (y - cy) * co
                ];

                [publico.x, publico.y] = gira(publico.x, publico.y);
                publico.angulo += a;
                publico.cuerpo = cuerpo.map(q => gira(q[0], q[1]));
                return;
            }

            publico.cuerpo = cuerpo;
        }

        function terminar(tren) {
            tren.terminado = true;
            tren.esperandoVia = false;
            tren.v = 0;
            tren.publico.v = 0;
            tren.publico.estado = "fin";
            tren.publico.motivo = "";
        }

        function iniciarInstruccion(tren) {
            let limite = (tren.def.pasos || []).length + 3;

            while (!tren.terminado && limite-- > 0) {
                const p = tren.instruccion;

                if (!p) {
                    terminar(tren);
                    return;
                }

                tren.publico.paso = p.indice;
                tren.esperandoVia = false;
                tren.publico.motivo = "";

                if (p.a === "ir") {
                    tren.pendiente = p;
                    tren.indiceTramo = 0;
                    tren.publico.estado = "parado";
                    return;
                }

                tren.v = 0;
                tren.publico.v = 0;

                if (p.a === "giro") {
                    empezarGiro(tren, p);
                    return;
                }

                if (p.a === "elige") {
                    const libres = p.opciones.filter(o => propietarios[o.k] === -1);

                    if (!libres.length) {
                        tren.esperandoVia = true;
                        tren.publico.estado = "parado";
                        tren.publico.motivo = "Esperando una vía libre";
                        return;
                    }

                    tren.instruccion = libres[Math.floor(azar() * libres.length)].orden;
                    evento(tren, "elige", { num: tren.instruccion.c });
                    continue;
                }

                if (p.a === "invierte") {
                    invertirTren(tren);
                    tren.instruccion = p.siguiente;
                    continue;
                }

                tren.espera = p.s;
                tren.publico.estado = "espera";

                if (p.a === "funcion") {
                    tren.publico.motivo = "Función " + p.f;
                    evento(tren, "funcion", { f: p.f, s: p.s });
                } else {
                    tren.publico.motivo = "Espera programada";
                    evento(tren, "espera", { s: p.s });
                }

                if (tren.espera > EPS) return;

                tren.instruccion = p.siguiente;
            }

            if (!tren.instruccion) terminar(tren);
        }

        // Comprueba toda la reserva antes de modificar ningún bloque.
        function reservar(tren) {
            const p = tren.pendiente;
            if (!p || p.a !== "ir") return false;

            const tramo = p.tramos[tren.indiceTramo];
            if (!tramo) return false;

            for (const grupo of tramo.grupos) {
                const propietario = propietarios[grupo.k];

                if (propietario !== -1 && propietario !== tren.id) {
                    tren.obstaculo = bloques[grupo.k].num;
                    return false;
                }
            }

            // Un desvío no cambia de posición bajo un tren ni en el camino que otro ya
            // tiene apartado (puede estar lejos, si comparte dirección con el que se pide).
            for (const [id, posicionNueva] of tramo.cambios) {
                if (desvios[id] === posicionNueva) continue;

                for (const pieza of internos.flatMap(
                    t => t.piezas.filter(q => q.fin > t.s - t.largo + EPS)
                )) {

                    const rama = pieza.e.rama;

                    if (
                        rama &&
                        String(rama[0]) === id &&
                        rama[1] !== posicionNueva
                    ) {
                        tren.obstaculo = bloques[pieza.e.bloque].num;
                        return false;
                    }
                }
            }

            // Antes de entrar en el puente hay que ponerlo a su vía. Mientras gira, el
            // camino entero queda apartado para este tren.
            const alPuente = tramo.grupos.find(g => g.k === bloquePlaca);

            if (alPuente) {
                const x = salidas[alPuente.piezas[0].salidaPlaca];

                if (puente.meta !== null || !alinear(x.angulo)) {
                    for (const grupo of tramo.grupos) propietarios[grupo.k] = tren.id;
                    tren.obstaculo = "placa";
                    return false;
                }
            }

            let cursor = tren.finalReservado;

            for (const grupo of tramo.grupos) {
                propietarios[grupo.k] = tren.id;

                tren.cuentas.set(
                    grupo.k,
                    (tren.cuentas.get(grupo.k) || 0) + 1
                );

                const inicioGrupo = cursor;

                for (const e of grupo.piezas) {
                    tren.piezas.push({
                        e,
                        inicio: cursor,
                        fin: cursor + e.largo
                    });

                    cursor += e.largo;
                }

                tren.reservas.push({
                    k: grupo.k,
                    inicio: inicioGrupo,
                    fin: cursor
                });
            }

            // Primero los que van rectos: en el triple nunca hay dos desviados a la vez.
            const orden = Array.from(tramo.cambios).sort((a, b) => (a[1] === "d") - (b[1] === "d"));

            for (const [id, valor] of orden) {
                desvios[id] = valor;

                evento(tren, "desvio", {
                    id,
                    posicion: valor
                });
            }

            tren.finalReservado = cursor;
            tren.obstaculo = null;

            const siguiente = p.siguiente;
            const para = tramo.ultimo &&
                (!siguiente || siguiente.a !== "ir");

            tren.planes.push({
                fin: cursor,
                objetivo: para ? cursor - margen : cursor,
                p,
                ultimo: tramo.ultimo,
                para
            });

            if (tramo.ultimo) {
                tren.pendiente = siguiente && siguiente.a === "ir"
                    ? siguiente
                    : null;

                tren.indiceTramo = 0;
            } else {
                tren.indiceTramo++;
            }

            return true;
        }

        function pedirVia(tren, dt) {
            const v = tren.v;
            const alcance =
                v * v / (2 * aceleracion) +
                margen +
                v * dt +
                aceleracion * dt * dt +
                EPS;

            while (
                tren.pendiente &&
                tren.finalReservado - tren.s <= alcance
            ) {
                const anterior = tren.finalReservado;

                if (!reservar(tren)) break;
                if (tren.finalReservado <= anterior + EPS) break;
            }
        }

        function actualizarCabeza(tren) {
            const piezas = tren.piezas;

            while (
                tren.cabeza + 1 < piezas.length &&
                tren.s >= piezas[tren.cabeza].fin - EPS
            ) {
                tren.cabeza++;

                const k = piezas[tren.cabeza].e.bloque;

                if (k !== tren.bloqueCabeza) {
                    tren.bloqueCabeza = k;
                    tren.publico.num = bloques[k].num;
                    evento(tren, "entra", { num: bloques[k].num });
                }
            }
        }

        function liberarCola(tren) {
            const cola = tren.s - tren.largo;

            while (
                tren.reservas.length > 1 &&
                tren.reservas[0].fin <= cola + EPS
            ) {
                const reserva = tren.reservas.shift();
                const k = reserva.k;
                const cantidad = tren.cuentas.get(k) - 1;

                if (cantidad > 0) {
                    tren.cuentas.set(k, cantidad);
                } else {
                    tren.cuentas.delete(k);

                    if (propietarios[k] === tren.id) {
                        propietarios[k] = -1;
                    }
                }

                evento(tren, "sale", { num: bloques[k].num });
            }

            let quitar = 0;

            while (
                quitar < tren.cabeza &&
                tren.piezas[quitar].fin <= cola + EPS
            ) {
                quitar++;
            }

            if (quitar) {
                tren.piezas.splice(0, quitar);
                tren.cabeza -= quitar;
            }
        }

        function completarPlanes(tren) {
            while (tren.planes.length) {
                const plan = tren.planes[0];

                if (tren.s < plan.objetivo - EPS) break;

                tren.planes.shift();

                if (!plan.ultimo) continue;

                evento(tren, "llega", {
                    num: plan.p.c,
                    c: plan.p.c
                });

                tren.instruccion = plan.p.siguiente;

                if (plan.para) {
                    tren.s = plan.objetivo;
                    tren.v = 0;
                    tren.publico.v = 0;
                    tren.pendiente = null;
                    iniciarInstruccion(tren);
                    return;
                }

                if (tren.instruccion) {
                    tren.publico.paso = tren.instruccion.indice;
                    tren.v = Math.min(tren.v, tren.instruccion.v);
                }
            }
        }

        // Velocidad final admisible tras un paso de integración.
        // Incluye el espacio recorrido durante ese mismo paso.
        function limiteFrenado(v, distanciaRestante, velocidadFinal, dt) {
            const a = aceleracion;
            const h = a * dt / 2;

            return Math.max(
                0,
                Math.sqrt(Math.max(
                    0,
                    h * h +
                    velocidadFinal * velocidadFinal +
                    2 * a * distanciaRestante -
                    a * dt * v
                )) - h
            );
        }

        function mover(tren, dt) {
            if (tren.terminado) return;

            if (tren.giro) {
                if (puente.meta === null) acabarGiro(tren);
                return;
            }

            if (tren.espera > EPS) {
                const consumido = Math.min(dt, tren.espera);

                tren.espera -= consumido;
                dt -= consumido;

                if (tren.espera > EPS) return;

                tren.espera = 0;
                tren.instruccion = tren.instruccion.siguiente;
                iniciarInstruccion(tren);

                if (tren.terminado || dt <= EPS || tren.espera > EPS) {
                    return;
                }
            }

            if (tren.instruccion && tren.instruccion.a === "elige") iniciarInstruccion(tren);
            if (!tren.instruccion || tren.instruccion.a !== "ir") return;

            pedirVia(tren, dt);

            const publico = tren.publico;
            const v0 = tren.v;

            let limite = tren.finalReservado - margen;
            let paradaProgramada = false;

            const ultimoPlan = tren.planes[tren.planes.length - 1];

            if (ultimoPlan && ultimoPlan.para) {
                limite = ultimoPlan.objetivo;
                paradaProgramada = true;
            }

            const restante = Math.max(0, limite - tren.s);

            if (restante <= EPS) {
                tren.v = 0;
                publico.v = 0;

                if (paradaProgramada) {
                    completarPlanes(tren);
                } else {
                    tren.esperandoVia = true;
                    publico.estado = "parado";
                    publico.motivo = motivoVia(tren);
                }

                return;
            }

            tren.esperandoVia = false;
            publico.estado = "marcha";
            publico.motivo = "";

            let v1 = Math.min(
                tren.instruccion.v,
                v0 + aceleracion * dt,
                limiteFrenado(v0, restante, 0, dt)
            );

            // Anticipa las reducciones de velocidad entre órdenes enlazadas.
            for (const plan of tren.planes) {
                if (!plan.ultimo || plan.para) continue;

                const siguiente = plan.p.siguiente;

                if (siguiente && siguiente.a === "ir") {
                    const distanciaCambio = Math.max(0, plan.fin - tren.s);

                    v1 = Math.min(
                        v1,
                        limiteFrenado(
                            v0,
                            distanciaCambio,
                            siguiente.v,
                            dt
                        )
                    );
                }
            }

            v1 = Math.max(0, v1);

            let avance = (v0 + v1) * dt / 2;

            // Resuelve el último intervalo de frenada sin sobrepasar
            // el punto de parada ni dejar una distancia residual.
            if (
                avance >= restante - EPS ||
                (v1 <= EPS && restante <= aceleracion * dt * dt / 2 + EPS)
            ) {
                avance = restante;
                v1 = 0;
            }

            tren.s += Math.min(avance, restante);
            tren.v = v1;
            publico.v = v1;

            actualizarCabeza(tren);
            liberarCola(tren);
            completarPlanes(tren);

            if (
                !tren.terminado &&
                tren.instruccion &&
                tren.instruccion.a === "ir" &&
                tren.v <= EPS &&
                tren.s >= tren.finalReservado - margen - EPS &&
                tren.pendiente
            ) {
                tren.esperandoVia = true;
                publico.estado = "parado";
                publico.motivo = motivoVia(tren);
            }
        }

        function actualizarEstado(dt) {
            let activos = 0;
            let detenidos = 0;

            for (const tren of internos) {
                if (tren.terminado) continue;

                activos++;

                if (tren.esperandoVia && tren.v <= EPS) {
                    detenidos++;
                }
            }

            sim.fin = activos === 0;

            if (activos > 0 && activos === detenidos && puente.meta === null) {
                tiempoBloqueado += dt;
            } else {
                tiempoBloqueado = 0;
            }

            sim.bloqueo = tiempoBloqueado >= 5 - EPS;
        }

        function paso(dt) {
            if (errores.length || !Number.isFinite(dt) || dt <= 0) return;

            let restante = dt;

            while (restante > EPS) {
                const h = Math.min(0.05, restante);

                tiempo += h;
                restante -= h;

                girarPuente(h);

                for (const tren of internos) {
                    mover(tren, h);
                }

                actualizarEstado(h);

                if (sim.fin) {
                    tiempo += Math.max(0, restante);
                    break;
                }
            }

            sim.t = tiempo;

            if (sim.placa) {
                sim.placa.angulo = puente.angulo;
                sim.placa.gira = puente.meta !== null;
            }

            for (const tren of internos) {
                actualizarDibujo(tren);
            }
        }

        for (const tren of internos) {
            actualizarDibujo(tren);
        }

        if (!errores.length) {
            for (const tren of internos) {
                iniciarInstruccion(tren);
            }

            actualizarEstado(0);
        }

        return sim;
    }

    return { red, simulador };
})();

if(typeof module!=="undefined")module.exports=Programas;
