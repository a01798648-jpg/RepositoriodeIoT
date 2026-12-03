import paho.mqtt.client as mqtt
from arduino.app_utils import App, Bridge

BROKER_IP = "192.168.137.1"
BROKER_PORT = 1883

TOPIC_TOUCH = "touch"
TOPIC_SOUND = "sound"

mqtt_client = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2
)

last_touch = None
last_sound = None


def on_connect(client, userdata, flags, reason_code, properties):
    print(
        f"[MQTT] Conexion a {BROKER_IP}:{BROKER_PORT} "
        f"(rc={reason_code})",
        flush=True
    )


def on_sensors(touch: bool, sound: bool):
    global last_touch, last_sound

    # Sensor touch
    if touch != last_touch:

        if touch:
            print("[TOUCH] Contacto detectado", flush=True)
        else:
            print("[TOUCH] Sin contacto", flush=True)

        last_touch = touch

    # Sensor de sonido
    if sound != last_sound:

        if sound:
            print("[SOUND] Sonido fuerte detectado", flush=True)
        else:
            print("[SOUND] Sin sonido fuerte", flush=True)

        last_sound = sound

    # Convertir estados a valores numericos
    val_touch = 1.0 if touch else 0.0
    val_sound = 1.0 if sound else 0.0

    # Publicar datos por MQTT
    if mqtt_client.is_connected():

        mqtt_client.publish(TOPIC_TOUCH, val_touch)
        mqtt_client.publish(TOPIC_SOUND, val_sound)

        print(
            f"[MQTT] Touch={val_touch} | Sound={val_sound}",
            flush=True
        )


def main():

    mqtt_client.on_connect = on_connect

    mqtt_client.connect_async(BROKER_IP, BROKER_PORT, 60)
    mqtt_client.loop_start()

    Bridge.provide("on_sensors", on_sensors)

    print("Iniciando sensores...", flush=True)

    try:
        App.run()

    finally:
        mqtt_client.disconnect()
        mqtt_client.loop_stop()


if __name__ == "__main__":
    main()
