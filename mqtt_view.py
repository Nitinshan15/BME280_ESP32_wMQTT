import json
import random
import tkinter as tk
from tkinter import ttk

import paho.mqtt.client as mqtt

BROKER_HOST = "10.28.153.211"
BROKER_PORT = 1883
TOPIC = "sensor/bme280"

root = tk.Tk()
root.title("MQTT Sensor Viewer")
root.geometry("320x220")
root.resizable(False, False)

labels = {
    "temperature": ttk.Label(root, text="Temperature:\n-- °C", font=(None, 16), anchor="center"),
    "pressure": ttk.Label(root, text="Pressure:\n-- hPa", font=(None, 16), anchor="center"),
    "humidity": ttk.Label(root, text="Humidity:\n-- %", font=(None, 16), anchor="center"),
    "status": ttk.Label(root, text="Connecting...", font=(None, 10), foreground="gray")
}

labels["temperature"].pack(fill="x", pady=(16, 4))
labels["pressure"].pack(fill="x", pady=4)
labels["humidity"].pack(fill="x", pady=4)
labels["status"].pack(fill="x", pady=(12, 0))


def update_display(temperature=None, pressure=None, humidity=None, status=None):
    if temperature is not None:
        labels["temperature"].config(text=f"Temperature:\n{temperature:.2f} °C")
    if pressure is not None:
        labels["pressure"].config(text=f"Pressure:\n{pressure:.2f} hPa")
    if humidity is not None:
        labels["humidity"].config(text=f"Humidity:\n{humidity:.2f} %")
    if status is not None:
        labels["status"].config(text=status)


def on_connect(client, userdata, flags, rc):
    status = "Connected" if rc == 0 else f"Connect failed ({rc})"
    root.after(0, update_display, None, None, None, status)
    if rc == 0:
        client.subscribe(TOPIC)


def on_message(client, userdata, msg):
    try:
        payload = msg.payload.decode("utf-8")
        data = json.loads(payload)
        root.after(
            0,
            update_display,
            data.get("temperature"),
            data.get("pressure"),
            data.get("humidity"),
            f"Topic: {msg.topic}"
        )
    except Exception as exc:
        root.after(0, update_display, None, None, None, f"Bad payload: {exc}")


client = mqtt.Client(client_id=f"viewer-{random.randint(0, 99999)}")
client.on_connect = on_connect
client.on_message = on_message
client.connect(BROKER_HOST, BROKER_PORT, keepalive=60)
client.loop_start()

root.mainloop()

client.loop_stop()
client.disconnect()
