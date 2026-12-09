# cHive

Un IDS (sistema de detección de intrusos) para la terminal. Es un solo programa con dos modos:

- **Servidor**: un dashboard estilo k9s que muestra los agentes conectados, alertas y tráfico.
- **Agente**: corre en cada máquina y le manda telemetría al servidor.

Hecho en C++20 con Qt6 (Core, Network) y FTXUI.

## Requisitos

- CMake
- Un compilador con soporte para C++20
- Qt6: en macOS, `brew install qt`
- FTXUI se descarga solo al compilar (FetchContent)

## Compilar

```bash
cmake -S . -B build
cmake --build build
```

O abrir la carpeta en CLion y darle a Build.

## Ejecutar

```bash
./build/chive --server   # o -S, modo servidor
./build/chive --agent    # o -A, modo agente
./build/chive            # sin flags: te pregunta el modo
./build/chive --help
```

`q` para salir.

## Ejecutar con Docker

Levanta 1 servidor y 3 agentes en una red propia, cada uno con su IP. Sirve para probar la cuarentena: la lista negra es por IP, y en una sola máquina todos los agentes serían `127.0.0.1`.

| Contenedor | IP |
|---|---|
| `chive-servidor` | 172.28.0.10 |
| `chive-agente-1` | 172.28.0.11 |
| `chive-agente-2` | 172.28.0.12 |
| `chive-agente-3` | 172.28.0.13 |

Requisito: Docker Desktop abierto (en Windows, con contenedores Linux, que es el modo por defecto).

1. Compilar la imagen y levantar los contenedores (la primera vez tarda unos minutos):

   ```bash
   docker compose -f docker/compose.yml up -d --build
   ```

2. Abrir cada pantalla en su propia terminal:

   ```bash
   docker attach chive-servidor
   docker attach chive-agente-1
   docker attach chive-agente-2
   docker attach chive-agente-3
   ```

   Para salir de una pantalla sin cerrar el programa: `Ctrl-P` y luego `Ctrl-Q`. Con `q` o `Ctrl-C` se cierra el programa de ese contenedor.

3. Probar la cuarentena:
   - En el servidor, tecla `3` (nivel 3).
   - En `chive-agente-2`, tecla `f` (flood): solo 172.28.0.12 queda en cuarentena; los otros agentes siguen conectados.
   - En el servidor, `↓` hasta la fila de agente-2 y `b` para desbloquearlo. Vuelve en unos 5 segundos.

4. Ver la bitácora y la lista negra, que quedan en `docker/data/`:

   ```bash
   cat docker/data/chive.log
   cat docker/data/blacklist.txt
   ```

5. Apagar todo:

   ```bash
   docker compose -f docker/compose.yml down
   ```

Después de cambiar el código, repetir el paso 1 (`--build` vuelve a compilar). Si algo falla: `docker compose -f docker/compose.yml logs servidor`.

## Estructura

```
main.cpp                lee los flags y la configuracion, y arranca el modo elegido
common/                 lo que usan los dos modos
  Types.h               enums: NodeStatus, AlertType, SeverityType, SecurityLevel
  Config                puertos, clave, umbrales y nivel (se leen de chive.conf)
  EventLog              bitacora: ultimas 50 lineas para la consola + archivo de auditoria
  TuiLoop               corre la pantalla FTXUI dentro del ciclo de eventos de Qt
protocol/               Message (parser y serializer), MessageBuffer (corta el stream TCP en lineas), Cipher (XOR)
structures/             estructuras hechas a mano, sin red (un .h y un .cpp por estructura)
  linkedlist/           ClientList: agentes registrados
  queue/                PacketQueue: cola FIFO de tramas (con QMutex, la comparten los hilos)
  stack/                AlertStack: pila LIFO de alertas
  matrix/               TelemetryMatrix: matriz dinamica NodeMetric** con las muestras de cada nodo
  iplist/               IpList: IPs con contador (AUTH fallidos y lista negra)
server/
  ServerState           todas las estructuras del servidor juntas (las crea IdsServer)
  IdsServer             red: acepta agentes, un QThread por agente, heartbeat y envio de ordenes
  SocketWorker          vive en el hilo de su agente: lee, parsea y encola
  RuleEngine            hilo principal: desencola, actualiza las estructuras y dispara alertas
  ServerView            dashboard FTXUI (solo dibuja y lee teclas)
agent/
  ClientAgent           conexion, telemetria y simulador de ataques
  AgentView             pantalla FTXUI del agente
docs/protocol.md        formato de las tramas, checksum y validacion
```

### Recorrido de una trama en el servidor

```
[hilo del SocketWorker]                  [hilo principal]
 readyRead -> MessageBuffer -> parse
   -> PacketQueue.enqueue  ------------>  RuleEngine (cada 50 ms) -> dequeue
      (protegida con QMutex)                 AUTH -> ClientList
                                             TEL  -> TelemetryMatrix
                                             PONG -> latencia
                                             regla rota -> AlertStack
                                                  | changed()
                                                  v
                                              ServerView
```

- Los hilos solo hablan con el hilo principal por señales con `Qt::QueuedConnection`.
- Para mandarle algo a un agente, `IdsServer` emite `sendRequested(socketDesc, datos)` y solo el worker dueño de ese socket lo escribe.
- Al desconectarse un agente, el worker emite `disconnected`, el hilo se detiene y el worker y el hilo se liberan con `deleteLater`.

Cada modo tiene una clase de logica (sin FTXUI) y una clase de vista que solo dibuja y lee teclas.

Las estructuras estan hechas a mano con punteros (sin `std::` ni contenedores de Qt). Cada una separa los datos (`NodeData`, `PacketData`, `AlertData`) del nodo que los enlaza; los dos `struct` estan en el `.h` de su estructura.

## Estado

- Nivel 1: listo (TCP con hilos, telemetria, heartbeat cada 2 s y desconexion a los 6 s).
- Nivel 2: pendiente (reglas en `RuleEngine`, bitacora en archivo, simulador de ataques).
- Nivel 3: pendiente (UDP, cifrado XOR, cuarentena y lista negra, selector de nivel).
