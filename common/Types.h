//
// Created by Marcelo Garcia on 12/7/26.
//

#ifndef CHIVE_TYPES_H
#define CHIVE_TYPES_H

// Enums que comparten las estructuras, el servidor y las vistas

enum class NodeStatus {
    ACTIVE, WARNING, BLOCKED, DISCONNECTED, UNDER_ATTACK
};

enum class AlertType {
    LATENCY, FLOOD, BRUTE, ATTACK
};

enum class SeverityType {
    LOW, MID, HIGH
};

// Nivel 1: TCP, telemetria y heartbeat
// Nivel 2: + motor de reglas y alertas
// Nivel 3: + telemetria por UDP y bloqueo automatico
// El cifrado (#15) esta activo en todos los niveles
enum class SecurityLevel {
    LEVEL1 = 1, LEVEL2 = 2, LEVEL3 = 3
};

#endif //CHIVE_TYPES_H
