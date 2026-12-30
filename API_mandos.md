# API de los mandos (común a las dos piezas)
Todas son POST con `X-Tren: 1` y `Content-Type: application/json`. `cliente`: 8 cifras hexadecimales al azar, nuevas en cada carga de la página
(nunca 00000000). Velocidad 0–126 (0 = parada). Errores: `{"error":"texto para el usuario","campo":""}` con 400, 409 o 503.
- `/api/mandos/latido` `{"cliente":"a1b2c3d4","locos":[3,44]}` (máx. 8; las que la página tiene en pantalla) -> 200
  `{"responde":bool,"via":"encendida|apagada|parada|cortocircuito|programacion|desconocida","detenida":bool,"tensionV":17.9,"corrienteA":0.12,
  "locos":[{"loco":3,"conocida":bool,"velocidad":0,"adelante":true,"funciones":1,"mia":bool,"ajena":bool,"sinConfirmar":bool}]}`
  (`funciones`: bit 0 = F0 luces, bit 1 = F1…; `mia`: la conduce este cliente; `ajena`: la conduce otro cliente de la web)
- `/api/mandos/conducir` `{"cliente":"…","n":17,"loco":3,"velocidad":40,"adelante":true}` (`n` crece siempre en cada cliente) -> `{"ok":true}`
- `/api/mandos/funcion` `{"cliente":"…","loco":3,"funcion":0,"encendida":true}` -> `{"ok":true}`
- `/api/mandos/stop` `{}` -> `{"ok":true}`. Parada de emergencia de TODO. Se acepta siempre.
- `/api/mandos/reanudar` `{}` -> quita la parada o devuelve la corriente; todas las locomotoras quedan a velocidad 0.
- `/api/mandos/corriente` `{"encendida":false}` -> corta la corriente de la vía.
**Hombre muerto**: si la placa pasa 3 s sin `latido` de quien conduce una locomotora (o esta ya no está en su lista `locos`), la para.

## Demo
- `GET /api/demo` -> `{"activa":bool,"preparando":bool,"acabando":bool,"fin":"|tiempo|pedido|stop|central|pagina|rechazo","restanteS":n,"sinPagina":bool,"responde":bool,"via":"…","detenida":bool,
  "trenes":[{"loco":10,"fase":"fuera|espera|aviso|acelera|marcha|frena|parado","velocidad":0}]}`. Pedirlo mantiene viva la demo cuando `sinPagina` es falso (5 s sin página: los trenes frenan).
- `POST /api/demo` `{"trenes":[{"loco":10,"velocidad":44,"adelante":true,"luces":0,"motor":1,"bocina":3}],"porTurnos":true,"sinPagina":false,"marchaS":60,"paradaS":20,"duracionS":900}` (máx. 4 trenes).
  Pide la vía encendida y todos los trenes parados.
- `POST /api/demo/acabar` `{}` -> los trenes frenan poco a poco y acaba. STOP (`/api/mandos/stop`) la corta en el acto.

## Usuarios

- `tren`: conduce, mira los circuitos y maneja la demo. `cybermode`: además cambia los ajustes.
- Mientras no haya clave de administración, `tren` puede con todo.
- Solo `cybermode` (401 si no, y el navegador pide otro usuario): `/api/config`, buscar WiFi y Z21, `/api/cv/leer`,
  guardar y borrar circuitos, `/api/reiniciar`, `/api/fabrica`, `/api/programa` y `/api/tarjeta`.
- `GET /api/yo` → `{"administra": true|false}`.

## Actualizar el programa por WiFi

`POST /api/programa` con el `.bin` tal cual, `Content-Type: application/octet-stream` y `X-Tren: 1`.

- Hace falta que haya alguna clave puesta, que nada esté en marcha y que el archivo lleve la ficha `TREN-FW1` en el
  byte 288 (versión en el 296, fecha en el 312). La placa comprueba la suma SHA-256 antes de cambiar de programa.
- El programa nuevo arranca «a prueba» (`aPrueba` en `/api/estado`). Se da por bueno a los 15 s si hay WiFi o punto
  de acceso; si se cuelga antes, o pasa 5 min sin red, la placa vuelve sola al anterior.
- El paquete se prepara con `python3 actualizacion.py [versión]`.

## Tarjeta microSD

`GET /api/tarjeta` → `{"hay","lista","totalMB","usadoMB","cuantos","archivos":[{"nombre","carpeta","bytes"}]}`.
`POST /api/tarjeta/formatear` con `{"confirmar":"BORRAR"}`. Por USB: `sd` y `sd formatear BORRAR`.

## Fotos

- `GET /fotos/NOMBRE.jpg` (sin clave): la de la microSD si está; si no, la de serie, que va dentro del programa.
- `GET /api/fotos` → `{"tarjeta":true,"fotos":["321-022"]}`: las que hay en la microSD (`/fotos/NOMBRE.jpg`).
- `PUT /api/fotos` (cybermode) con el JPEG tal cual, `Content-Type: image/jpeg`, `X-Tren: 1` y `X-Foto: NOMBRE` (letras,
  números, `-` y `_`). Hasta 1 MB y con los trenes parados. `POST /api/fotos/borrar` con `{"nombre"}`.

## Detectores de vía

- `GET /api/detectores` → `{"responde","via","modulos":[{"dir","bus":"can"|"rbus","red","callado","entradas":[8]}]}`. Cada entrada:
  `{}` si aún no se sabe nada, o `{"ocupada"}`, y por CAN también `tension`, `sobrecarga` (0 a 3) y `locos` (RailCom).
  Uno del R-BUS solo sale cuando se ha ocupado alguna de sus entradas: la Z21 no dice cuáles existen.
- Detectores hechos en casa (`"bus":"propio"`): además `simula`, `barreras` [2] y `paso` {`kmh`,`sentido`,`haceS`}. Avisan por UDP, a toda la WiFi, puerto 21200, cada 0,5 s y al cambiar:
  `{"tren":"detectores","id":3,"n":7,"cantones":[1,0,1,0],"barreras":[0,1],"paso":{"n":2,"kmh":57.5,"sentido":-1}}`. Van sin clave: solo para enseñarlos, nunca para mover ni parar trenes
- `POST /api/detectores/numerar` (cybermode) con `{"direccion":1..255}`: manda el pulso de desvío (150 ms) que aprende el detector
  con el botón pulsado. Pide vía encendida y todo parado.
- `GET /api/desvios?d=1,2,7`: posición de cada uno (salida 0 o 1; si falta, no se sabe), `pendientes`, `enMarcha`, `via`
- `POST /api/desvios` con `{"ordenes":[{"d":7,"s":1}],"conTrenes":false}`: hasta 24, en ese orden. 409 si hay trenes en marcha y no se pide `conTrenes`, sin vía encendida o en una demo
- `GET /api/registro` (cybermode): avisos desde que se encendió y máximos
- `GET /api/registro/archivo?anterior=0&desde=0` (cybermode): el registro de la microSD, en texto y a trozos de 8 KB; `X-Largo` es el tamaño total. 404 sin microSD
- La placa no tiene reloj: la cabecera `X-Hora` (segundos desde 1970, en hora local) de cualquier petición con clave se la pone

## Tele e idiomas

- `GET /tele` (página sin clave; los datos la piden): solo lee `/api/trenes` y `/api/mandos/latido` con un `cliente` propio, así que no conduce ni mantiene en marcha los trenes de otro.
- `GET /idioma.js`, `/textos-gl.js`, `/textos-en.js`, `/tren.webmanifest`: sin clave.

## Editor de circuitos

- `GET /editor`, `/vias.js` (catálogo) y `/trazado.js` (geometría).
- `GET /api/disenos` → `{"tracks":[{"id","nombre"}]}`; con `?id=`, el dibujo. `PUT /api/disenos` (cybermode), hasta 64 KB y 20 dibujos. `POST /api/disenos/borrar` con `{"id"}`.
- Dibujo: `{"v":1,"id","nombre","ancho","alto","sistemas":[…],"piezas":[[sistema,referencia,x,y,ángulo,espejo,altura,pendiente %,(salida de la flexible: x,y,ángulo)]]}`, en milímetros y grados.

- «Mis vías» se guarda como un dibujo más, con `id` `mis-vias`, `piezas` y `sistemas` vacíos y `vias: {sistema: {referencia: cantidad}}`. La página lo quita de la lista de dibujos.
- `/proponer.js` (una planta), `/niveles.js` (dos alturas) y `/obrero.js` (los ejecuta en segundo plano en el navegador): la placa solo los sirve.
- `/circula.js`: los trenes de «Probar con trenes» del editor, también en el navegador. No mueve nada de la maqueta.
