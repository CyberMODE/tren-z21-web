# Tren · Controlador web para maquetas con Z21

[Galego](README.md) · [English](README.en.md) · **Español**

<img src="docs/icono.svg" width="120" alt="Icono de Tren: una A formada por una vía de tren, con pistas de circuito a los lados">

Una placa ESP32 con conexión de red que lleva una maqueta de tren digital desde el navegador del móvil, la tableta o el ordenador, sin instalar nada. Se conecta por cable a una central Roco/Fleischmann Z21 y por WiFi a tu red.

Es un proyecto de [A Industriosa](https://aindustriosa.org), asociación sin ánimo de lucro y Fab Lab de Vigo.

![Desvíos y rutas sobre el plano de la maqueta](docs/desvios.jpg)

## Qué hace

- **Mandos.** Conduce varias locomotoras a la vez, con luces, motor y bocinas, y un STOP general siempre a la vista. Si el móvil se apaga o pierde la conexión, los trenes que llevaba se paran en unos 3 segundos.
- **Desvíos y rutas.** Se mueven tocándolos en el plano, y una ruta pone de una vez todos los de un camino. Admite desvíos triples y varios motores con la misma dirección.
- **Detectores de vía.** Muestra qué tramos están ocupados y, con RailCom, qué locomotora hay. Lee detectores por CAN y por R-BUS, y permite ponerles su número.
- **Plano de la maqueta.** Cantones, cortes de carril, tomas de corriente y direcciones de los desvíos.
- **Editor de circuitos.** Dibuja maquetas de escala N con piezas de Fleischmann piccolo (con balasto), Kato Unitrack y Peco (Setrack y Streamline). Las piezas encajan solas, cierra huecos con vía fija o flexible, lleva alturas y pendientes, y saca la lista de piezas (`/editor`). Antes de comprar nada puedes probar el dibujo con trenes: mueve los desvíos, mira si un tren cabe en el apartadero y lleva hasta cuatro a la vez. Con «Ver en 3D» lo ves en relieve, con sus alturas, y puedes seguir a un tren o ir en su cabina.
- **Proponer circuitos.** Apuntas las vías que tienes y el tamaño del tablero, y te propone circuitos que encajan, en una o dos plantas. También los diseña comprando lo que falte, con la lista de materiales.
- **Programas.** Simulador de recorridos con señales y placa giratoria. De momento no mueve trenes de verdad.
- **Demo.** Hasta 4 trenes circulan solos, por turnos o a la vez.
- **Decodificadores.** Lee CV y ajusta el volumen de las locomotoras con sonido.
- **Pantalla para la tele.** Enseña en grande el tren que circula, con su foto y su velocidad (`/tele`).
- **Tres idiomas.** Español, gallego e inglés, con fondo claro u oscuro. Cada aparato recuerda lo suyo.
- **Registro.** Guarda en la microSD lo que va pasando y permite descargar un diagnóstico.
- **Actualizaciones.** La web avisa cuando hay una versión nueva y la instala por WiFi. Si la nueva no arranca bien, la placa vuelve sola a la anterior.

## Qué está probado

| Parte | Estado |
|---|---|
| Mandos, volumen, actualización por WiFi | En uso con trenes de verdad |
| Desvíos, rutas, detectores, demo | Probados en simulación; falta la maqueta |
| Programas de recorridos | Solo simulación |

## Material

- Placa **Waveshare ESP32-S3-ETH** (16 MB de flash y PSRAM). Otras placas necesitan cambiar las patillas de la red.
- Central **Z21** (blanca, negra o z21 start con el código de desbloqueo de la red).
- Opcional: microSD de hasta 32 GB en FAT32 para las fotos de los trenes, detectores 10808 o 10819 y decodificadores de desvíos.

## Instalación

1. Instala [PlatformIO](https://platformio.org) y descarga este repositorio.
2. Conecta la placa por USB y grábala:

   ```bash
   pio run -t upload
   ```

3. Abre el monitor serie con `pio device monitor`. Ahí aparecen el nombre y la clave de la red WiFi que crea la placa la primera vez.
4. Conéctate a esa red, abre `http://192.168.4.1` y pon tu WiFi y la IP de la Z21.
5. Desde entonces, la web está en `http://tren.local`.

Para las siguientes versiones no hace falta el cable: **Ajustes → Actualizar el programa → Buscar versión nueva**.

## Claves y seguridad

- El repositorio no lleva ninguna contraseña. Cada placa crea la clave de su red la primera vez que arranca.
- En Ajustes se ponen dos claves: la de `tren`, que conduce, y la de `cybermode`, que además cambia los ajustes.
- La web va por HTTP, sin cifrar: úsala solo en una red de confianza y no la abras a internet.
- Un STOP desde la web no sustituye a poder cortar la corriente a mano.

## Tus trenes y tu maqueta

- Los trenes están en `web/trenes.json`, y sus fotos, en `web/fotos`. Las de este repositorio son un dibujo: cambia las tuyas desde la página **Listado**; se guardan en la microSD.
- El plano de vías está en `web/circuitos.js`. El de ejemplo es una maqueta de escala N de 170 × 75 cm.

## Probarlo sin placa

```bash
python3 test/servidor_prueba.py
```

Abre `http://localhost:8123`: es la misma web con una placa y una Z21 simuladas.

## Licencia

Libre, con mención. El código va con la licencia [Apache 2.0](LICENSE), y la documentación y el icono, con [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.es). Puedes usarlo, cambiarlo y compartirlo, también con fines comerciales, si conservas el archivo [NOTICE](NOTICE) y mencionas a **A Industriosa**.

Z21, Roco, Fleischmann y los demás nombres son marcas de sus dueños. Este proyecto no tiene relación con ellos. Se apoya en el protocolo LAN de la Z21 que publica Roco.
