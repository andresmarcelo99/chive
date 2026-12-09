# Protocolo de mensajes de cHive

## Formato

```
TIPO|ID_NODO|CPU|RAM|LATENCIA|PAYLOAD|CHECKSUM\n
```

- Siempre 7 campos separados por `|`, sin espacios. Los que no aplican van en `0` o `-`.
- Cada mensaje termina en `\n` y no puede superar 512 bytes.

## Campos

| Campo | Regla | Ejemplo |
|---|---|---|
| `TIPO` | `AUTH`, `TEL`, `HB`, `PONG`, `ATK`, `CMD` o `MSG` | `TEL` |
| `ID_NODO` | 1–32 caracteres: letras, números y `-` | `agente-01` |
| `CPU` | entero 0–100 (%) | `45` |
| `RAM` | entero 0–100 (%) | `62` |
| `LATENCIA` | entero ≥ 0 (ms) | `12` |
| `PAYLOAD` | texto sin `\|` ni `\n`; `-` si va vacío | `CUARENTENA` |
| `CHECKSUM` | entero 0–255 | `58` |

En los mensajes del servidor, `ID_NODO` es el agente destino.

## Tipos

| Tipo | Dirección | Para qué | PAYLOAD |
|---|---|---|---|
| `AUTH` | agente → servidor | Registro al conectarse | `hostname:clave` |
| `TEL` | agente → servidor | Telemetría periódica (CPU, RAM y LATENCIA simuladas). En nivel 3 va por UDP | `-` |
| `HB` | servidor → agente | Heartbeat cada 2 s | marca de tiempo en ms |
| `PONG` | agente → servidor | Respuesta inmediata al `HB` | la misma marca de tiempo |
| `CMD` | servidor → agente | Orden remota | `ACEPTADO`, `NIVEL1`–`NIVEL3`, `CUARENTENA` o `ID_REPETIDO` |
| `MSG` | agente → servidor | Texto libre (se muestra en la consola del servidor) | el texto |
| `ATK` | — | Reservado, no se usa | — |

Órdenes `CMD`:

| Payload | Cuándo se manda | Qué hace el agente |
|---|---|---|
| `ACEPTADO` | Después de un `AUTH` válido, cuando el agente ya quedó registrado | Si estaba en cuarentena, sale de ella |
| `NIVELn` | Después del registro y cada vez que cambia el nivel del servidor (teclas `1`/`2`/`3`) | Guarda el nivel; en el 3 manda la telemetría por UDP |
| `ID_REPETIDO` | `AUTH` con un ID que ya está registrado; después se cierra la conexión | Deja de mandar tramas y no reintenta; hay que reiniciarlo con otro `--id` |
| `CUARENTENA` | Bloqueo manual (tecla `b`) o automático en nivel 3 (flood, fuerza bruta) | Deja de mandar telemetría; reintenta conectarse cada 5 s hasta que lo desbloqueen |

- **Registro:** el servidor no responde a un `AUTH` con clave incorrecta ni a una IP de la lista negra. A un ID repetido le responde `CMD ID_REPETIDO` y cierra la conexión. Solo confirma un registro exitoso, con `ACEPTADO`. Los `TEL` y `PONG` de un socket sin registrar se ignoran.
- **Latencia:** el servidor la calcula al recibir el `PONG` (`ahora - marca`). Como compara con su propio reloj, no hace falta que los relojes de las máquinas estén sincronizados.
- **Desconexión:** si un agente pasa más de 6 s sin responder al `HB`, el servidor cierra la conexión y lo saca de la lista. Un nodo en cuarentena se queda en la tabla como "Bloqueado" hasta que se desbloquea.
- **Fuerza bruta:** a partir de 3 `AUTH` fallidos desde la misma IP se levanta una alerta (nivel 2) y se aplica cuarentena (nivel 3).
- **`ATK`:** se pensó para que el agente anunciara sus ataques simulados. No se usa porque un IDS detecta los ataques por su comportamiento (flood, `AUTH` fallidos, latencia), no porque el atacante los anuncie.

## Checksum

Es el XOR de todos los bytes anteriores al último `|`, en decimal.

```
TEL|agente-01|45|62|12|-|58
└──── XOR de esto = 58 ───┘
```

Detecta mensajes mal armados, campos cortados o un descifrado incorrecto. No es seguridad: dos errores en el mismo bit se cancelan.

## Delimitador

El receptor acumula bytes en `MessageBuffer` y corta una línea en cada `\n`. Así resuelve los mensajes partidos y los mensajes pegados de TCP. Si el buffer pasa de 512 bytes sin un `\n`, se descarta para que un cliente malicioso no agote la memoria.

## Validación

`Message::parse()` se detiene en el primer error:

1. La línea no está vacía.
2. Tiene exactamente 7 campos.
3. `TIPO` es conocido.
4. `ID_NODO` es válido.
5. `CPU`, `RAM`, `LATENCIA` y `CHECKSUM` son números en rango.
6. El checksum coincide.

Un mensaje inválido se descarta y se registra en la bitácora, pero la conexión sigue abierta.

## Cifrado (todos los niveles)

```
enviar:  serializar → quitar \n → XOR con la clave → Base64 → agregar \n
recibir: cortar en \n → Base64 → XOR con la clave → parse()
```

El Base64 es necesario porque el XOR puede producir un `\n` o un `|`, y eso rompería el formato. La clave es `authKey` de `chive.conf` y tiene que ser la misma en el agente y en el servidor. Si es incorrecta, el texto descifrado es basura y `parse()` lo rechaza.

## UDP (nivel 3)

En nivel 3 el agente manda los `TEL` como datagramas UDP al puerto `udpPort` (por defecto 8081, o `--port` + 1). Cada datagrama es una trama completa, cifrada igual pero sin `\n`. El servidor solo acepta un `TEL` por UDP si el `ID_NODO` está registrado por TCP desde la misma IP. Todo lo demás (`AUTH`, `HB`/`PONG`, `CMD`) sigue por TCP, porque no se puede perder.

## Ejemplos

```
AUTH|agente-01|0|0|0|mac-lab3:chive2026|39
CMD|agente-01|0|0|0|ACEPTADO|63
CMD|agente-01|0|0|0|NIVEL3|93
TEL|agente-01|45|62|12|-|58
HB|agente-01|0|0|0|1732201000123|66
PONG|agente-01|0|0|0|1732201000123|94
CMD|agente-01|0|0|0|CUARENTENA|38
MSG|agente-01|0|0|0|hola servidor|13
```
