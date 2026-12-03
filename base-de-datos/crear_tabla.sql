-- Base de datos y tabla donde Node-RED guarda las lecturas de los sensores
-- Ejecutar en SQL Server 2022 (contenedor mssql, puerto 1433)

CREATE DATABASE tc1004b;
GO

USE tc1004b;
GO

CREATE TABLE dbo.prj (
    id          INT IDENTITY(1,1) PRIMARY KEY,   -- consecutivo de cada registro
    [timestamp] DATETIME NOT NULL DEFAULT GETDATE(), -- fecha y hora (UTC en Docker)
    sensor      VARCHAR(50) NOT NULL,            -- ultrasonic, thermistor, touch o sound
    value       REAL NOT NULL                    -- cm, °C o estado 0/1
);
GO

-- Consulta que usa Node-RED (nodo MSSQL-PLUS) para guardar cada mensaje MQTT:
-- INSERT INTO prj (timestamp, sensor, value)
-- VALUES (GETDATE(), '{{{msg.topic}}}', {{{msg.payload}}});

-- Ver las 20 lecturas más recientes
SELECT TOP 20 * FROM dbo.prj ORDER BY id DESC;

-- Ver las últimas 5 lecturas de cada sensor
SELECT id, [timestamp], sensor, value
FROM (
    SELECT *, ROW_NUMBER() OVER (PARTITION BY sensor ORDER BY id DESC) AS n
    FROM dbo.prj
) t
WHERE n <= 5
ORDER BY sensor, id DESC;
