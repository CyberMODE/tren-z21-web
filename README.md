# Tren · Controlador web para maquetas con Z21

**Galego** · [English](README.en.md) · [Español](README.es.md)

<img src="docs/icono.svg" width="120" alt="Icona de Tren: un A formado por unha vía de tren, con pistas de circuíto aos lados">

Unha placa ESP32 con conexión á rede que permite controlar unha maqueta de tren dixital desde o navegador do móbil, da tableta ou do ordenador, sen instalar nada. Conéctase por cable a unha central Roco/Fleischmann Z21 e por WiFi á túa rede.

É un proxecto de [A Industriosa](https://aindustriosa.org), asociación sen ánimo de lucro e Fab Lab de Vigo.

![Desvíos e rutas sobre o plano da maqueta](docs/desvios.jpg)

## Que fai

- **Mandos.** Conduce varias locomotoras á vez, con luces, motor e bucinas, e un STOP xeral sempre á vista. Se o móbil se apaga ou perde a conexión, os trens que controlaba paran nuns 3 segundos.
- **Desvíos e rutas.** Os desvíos móvense ao tocalos no plano e unha ruta coloca dunha soa vez todos os desvíos dun percorrido. Admite desvíos triplos e varios motores co mesmo enderezo.
- **Detectores de vía.** Amosa que tramos están ocupados e, con RailCom, que locomotora hai en cada un. Le detectores por CAN e por R-BUS e permite asignarlles un número.
- **Plano da maqueta.** Cantóns, cortes de carril, tomas de corrente e enderezos dos desvíos.
- **Editor de circuítos.** Debuxa maquetas de escala N con pezas de Fleischmann piccolo (con balastro), Kato Unitrack e Peco (Setrack e Streamline). As pezas encaixan soas, pecha ocos con vía fixa ou flexible, leva alturas e pendentes, e saca a lista de pezas (`/editor`). Antes de mercar nada podes probar o debuxo con trens: move os desvíos, mira se un tren cabe no apartadoiro e leva ata catro á vez. Con «Ver en 3D» velo en relevo, coas súas alturas, e podes seguir un tren ou ir na súa cabina.
- **Propoñer circuítos.** Apuntas as vías que tes e o tamaño do taboleiro, e propón circuítos que encaixan, nunha ou dúas plantas. Tamén os deseña mercando o que falte, coa lista de materiais.
- **Programas.** Simulador de percorridos con sinais e placa xiratoria. Polo momento non move trens de verdade.
- **Demo.** Ata 4 trens circulan sós, por quendas ou á vez.
- **Decodificadores.** Le CV e axusta o volume das locomotoras con son.
- **Pantalla para a tele.** Amosa en grande o tren que circula, coa súa foto e velocidade (`/tele`).
- **Tres idiomas.** Galego, español e inglés, con fondo claro ou escuro. Cada aparello lembra o seu.
- **Rexistro.** Garda na microSD o que vai pasando e permite descargar un diagnóstico.
- **Actualizacións.** A web avisa cando hai unha versión nova e instálaa por WiFi. Se a nova non arranca ben, a placa volve soa á anterior.

## Que está probado

| Parte | Estado |
|---|---|
| Mandos, volume, actualización por WiFi | En uso con trens de verdade |
| Desvíos, rutas, detectores, demo | Probados en simulación; falta probalos na maqueta |
| Programas de percorridos | Só simulación |

## Material

- Placa **Waveshare ESP32-S3-ETH** (16 MB de flash e PSRAM). Con outras placas hai que cambiar os pins da conexión de rede.
- Central **Z21** (branca, negra ou z21 start co código de desbloqueo da rede).
- Opcional: microSD de ata 32 GB en FAT32 para as fotos dos trens, detectores 10808 ou 10819 e decodificadores de desvíos.

## Instalación

1. Instala [PlatformIO](https://platformio.org) e descarga este repositorio.
2. Conecta a placa por USB e grava nela o programa:

   ```bash
   pio run -t upload
   ```

3. Abre o monitor serie con `pio device monitor`. Aí aparecen o nome e o contrasinal da rede WiFi que crea a placa a primeira vez que arranca.
4. Conéctate a esa rede, abre `http://192.168.4.1` e introduce os datos da túa WiFi e o IP da Z21.
5. A partir de aí, a web está en `http://tren.local`.

Para as seguintes versións non fai falta o cable: **Ajustes → Actualizar el programa → Buscar versión nueva**.

## Contrasinais e seguridade

- O repositorio non contén ningún contrasinal. Cada placa crea o contrasinal da súa rede a primeira vez que arranca.
- En Ajustes configúranse dous contrasinais: o de `tren`, que permite conducir, e o de `cybermode`, que ademais permite cambiar os axustes.
- A web funciona por HTTP, sen cifrar: úsaa só nunha rede de confianza e non a abras a internet.
- Aínda que poidas premer STOP desde a web, cómpre que poidas cortar a corrente á man.

## Os teus trens e a túa maqueta

- Os trens están en `web/trenes.json` e as súas fotos, en `web/fotos`. As deste repositorio son un debuxo: pon as túas desde a páxina **Listado**; gárdanse na microSD.
- O plano de vías está en `web/circuitos.js`. O do exemplo é unha maqueta a escala N de 170 × 75 cm.

## Probalo sen placa

```bash
python3 test/servidor_prueba.py
```

Abre `http://localhost:8123`: é a mesma web cunha placa e unha Z21 simuladas.

## Licenza

Libre, con recoñecemento da autoría. O código distribúese coa licenza [Apache 2.0](LICENSE) e a documentación e a icona, coa [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.es). Podes usalo, modificalo e compartilo, tamén con fins comerciais, se conservas o ficheiro [NOTICE](NOTICE) e mencionas a **A Industriosa**.

Z21, Roco, Fleischmann e os demais nomes son marcas dos seus respectivos propietarios. Este proxecto non ten relación con eles. Baséase no protocolo LAN da Z21 que publica Roco.
