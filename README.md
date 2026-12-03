# Sistema IoT de Monitoreo y Seguridad para Laboratorio

Proyecto final de **Internet de las Cosas** · Equipo 5

Prototipo que vigila un laboratorio en tiempo real con 4 sensores: detecta **riesgo de incendio** junto a equipos que generan calor, **acceso** fuera del horario de prácticas, **manipulación** del gabinete de reactivos y **ruidos fuertes** (golpes o cristalería rota). Las lecturas viajan por Wi-Fi con **MQTT**, se guardan con fecha y hora en **SQL Server** y se muestran en un **tablero web** de Node-RED, con alerta de fuego a 50 °C.

## Arquitectura

```
Sensores ──► ESP32 / Arduino UNO Q ──► Wi-Fi ──► Mosquitto (MQTT) ──► Node-RED ──► SQL Server
                                                                         └──────► Dashboard (PC o celular)
```

| Nodo | Sensores | Pines | Tópicos MQTT |
|---|---|---|---|
| ESP32 | Ultrasónico HC-SR04 | TRIG GPIO 18 · ECHO GPIO 19 | `ultrasonic` (cm) |
| ESP32 | Termistor NTC 103 (10 kΩ) + resistencia de 10 kΩ | GPIO 34 (ADC1) | `thermistor` (°C), `fuego` (0/1) |
| Arduino UNO Q | Sensor touch | Pin digital 4 | `touch` (0/1) |
| Arduino UNO Q | Sensor de sonido (salida digital) | Pin digital 6 | `sound` (0/1) |

En el Arduino UNO Q, el microcontrolador (`proyecto.ino`) lee los sensores y se los pasa con **Bridge** al procesador Linux, donde `proyecto.py` los publica por MQTT.

## Estructura del repositorio

```
esp32/codigosp32/codigosp32.ino          Código de la ESP32 (Arduino IDE)
arduino-uno-q/proyecto/proyecto.ino      MCU del UNO Q: lee touch y sonido
arduino-uno-q/proyecto/proyecto.py       MPU del UNO Q: publica por MQTT (paho-mqtt)
node-red/dashboard-sensores-nodered.json Flujo del tablero (Node-RED Dashboard 2.0)
base-de-datos/crear_tabla.sql            Base tc1004b, tabla dbo.prj y consultas
```

## Cómo ejecutarlo

1. **Docker:** levantar los tres contenedores.
   ```bash
   docker run -d --name mosquitto -p 1883:1883 eclipse-mosquitto
   docker run -d --name nodered -p 1880:1880 nodered/node-red
   docker run -d --name mssql -e "ACCEPT_EULA=Y" -e "MSSQL_SA_PASSWORD=<tu_contraseña>" -p 1433:1433 mcr.microsoft.com/mssql/server:2022-latest
   ```
   Mosquitto 2.x necesita un `mosquitto.conf` con `listener 1883` y `allow_anonymous true` para aceptar conexiones de la red.
2. **Base de datos:** ejecutar `base-de-datos/crear_tabla.sql`.
3. **Node-RED** (`http://localhost:1880`): instalar `node-red-contrib-mssql-plus` y `@flowfuse/node-red-dashboard`, crear un nodo `mqtt in` por tópico, conectarlos al nodo MSSQL-PLUS e importar `node-red/dashboard-sensores-nodered.json`.
4. **ESP32:** en `codigosp32.ino` poner el nombre y la contraseña de la red Wi-Fi y la IP del broker (`mqtt_server`), y subirlo con la placa *DOIT ESP32 DEVKIT V1*.
5. **Arduino UNO Q:** cargar `proyecto.ino` y ejecutar `proyecto.py` (cambiar `BROKER_IP` si es necesario).
6. Abrir el tablero en `http://<IP-de-la-PC>:1880/dashboard`.

## Lógica de alertas

- **Fuego (AF):** temperatura ≥ 50 °C. *Implementada.*
- **Intrusión (AI):** al menos 2 de 3 señales (touch, sonido, presencia a ≤ 50 cm): `AI = T·D + T·S + S·D`. *Definida; su automatización es una mejora pendiente.*
- **General (AG):** `AG = AF + AI`.

## Tecnologías

ESP32 · Arduino UNO Q · MQTT (Eclipse Mosquitto) · Node-RED · Microsoft SQL Server 2022 · Docker · Python (paho-mqtt)
