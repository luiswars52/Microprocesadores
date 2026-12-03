import serial
import csv
import json
import time
import urllib.request
import urllib.parse
import paho.mqtt.client as mqtt

from datetime import datetime
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

# ========================================
# CONFIGURACION SERIAL
# ========================================

PUERTO = "COM9"
BAUDIOS = 9600

ARCHIVO = Path(__file__).parent / "datos_ambientales.csv"

# ========================================
# CONFIGURACION MQTT
# ========================================

BROKER = "localhost"
PUERTO_MQTT = 1883
TOPIC = "stm32/ambiente"

# ========================================
# CONFIGURACION THINGSPEAK
# ========================================

THINGSPEAK_KEY = "5JOPIPDJNL9YBYC3"
THINGSPEAK_URL = "https://api.thingspeak.com/update"

INTERVALO_NUBE = 15

ultimo_envio = float("-inf")
envio_pendiente = None

ejecutor = ThreadPoolExecutor(max_workers=1)

# ========================================
# CONEXION SERIAL
# ========================================

stm32 = serial.Serial(
    PUERTO,
    BAUDIOS,
    timeout=1
)

stm32.reset_input_buffer()

print("Conexion serial establecida")

# ========================================
# CONEXION MQTT
# ========================================

cliente = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2
)

cliente.connect(BROKER, PUERTO_MQTT, 60)
cliente.loop_start()

print("Conexion MQTT iniciada")

# ========================================
# CREAR ARCHIVO CSV
# ========================================

if not ARCHIVO.exists() or ARCHIVO.stat().st_size == 0:

    with open(
        ARCHIVO,
        "w",
        newline="",
        encoding="utf-8-sig"
    ) as archivo:

        escritor = csv.writer(archivo)

        escritor.writerow([
            "Fecha",
            "Hora",
            "Temperatura (C)",
            "Humedad (%)"
        ])

# ========================================
# ENVIAR DATOS A THINGSPEAK
# ========================================

def enviar_thingspeak(temperatura, humedad):

    parametros = {
        "api_key": THINGSPEAK_KEY,
        "field1": temperatura,
        "field2": humedad
    }

    datos = urllib.parse.urlencode(
        parametros
    ).encode("ascii")

    try:

        solicitud = urllib.request.Request(
            THINGSPEAK_URL,
            data=datos,
            method="POST"
        )

        with urllib.request.urlopen(
            solicitud,
            timeout=5
        ) as respuesta:

            resultado = respuesta.read().decode().strip()

            if resultado.isdigit() and int(resultado) > 0:

                print(
                    "ThingSpeak: envio correcto | "
                    f"Registro: {resultado}"
                )

            else:

                print("ThingSpeak: envio rechazado")

    except Exception as error:

        print("Error ThingSpeak:", error)

# ========================================
# RECEPCION CONTINUA
# ========================================

print("\nSistema de monitoreo ambiental")
print("Sensor DHT11 - STM32 - DMA")
print("Presiona Ctrl+C para finalizar\n")

buffer = bytearray()

# ========================================
# BUCLE PRINCIPAL
# ========================================

try:

    while True:

        datos = stm32.read(
            stm32.in_waiting or 1
        )

        buffer.extend(datos)

        while b"\n" in buffer:

            posicion = buffer.index(b"\n")

            trama = bytes(buffer[:posicion])

            del buffer[:posicion + 1]

            try:

                cadena = trama.decode("ascii").strip()

                # Detectar errores del sensor

                if cadena.startswith("ERROR"):

                    print("Error del sensor:", cadena)

                    continue

                # Separar mediciones

                humedad_raw, temperatura_raw = map(
                    int,
                    cadena.split(",")
                )

                humedad = humedad_raw / 10.0
                temperatura = temperatura_raw / 10.0

                # Validar mediciones

                if not 0 <= humedad <= 100:
                    continue

                if not 0 <= temperatura <= 50:
                    continue

                # Obtener fecha y hora

                ahora = datetime.now()

                fecha = ahora.strftime("%d/%m/%Y")
                hora = ahora.strftime("%H:%M:%S")

                # ================================
                # ALMACENAMIENTO CSV
                # ================================

                with open(
                    ARCHIVO,
                    "a",
                    newline="",
                    encoding="utf-8"
                ) as archivo:

                    escritor = csv.writer(archivo)

                    escritor.writerow([
                        fecha,
                        hora,
                        temperatura,
                        humedad
                    ])

                # Mostrar mediciones en CMD

                print(
                    f"[{fecha} {hora}] "
                    f"Temperatura: {temperatura:.1f} C | "
                    f"Humedad: {humedad:.1f} %"
                )

                # ================================
                # PUBLICACION MQTT
                # ================================

                mensaje = {
                    "fecha": fecha,
                    "hora": hora,
                    "temperatura": temperatura,
                    "humedad": humedad,
                    "sensor": "DHT11",
                    "simulado": False
                }

                resultado = cliente.publish(
                    TOPIC,
                    json.dumps(mensaje),
                    qos=1
                )

                if resultado.rc == mqtt.MQTT_ERR_SUCCESS:

                    print("MQTT: mensaje en cola")

                else:

                    print("MQTT: error de publicacion")

                # ================================
                # ENVIO A THINGSPEAK
                # ================================

                tiempo_actual = time.monotonic()

                if (
                    tiempo_actual - ultimo_envio >= INTERVALO_NUBE
                    and (
                        envio_pendiente is None
                        or envio_pendiente.done()
                    )
                ):

                    ultimo_envio = tiempo_actual

                    envio_pendiente = ejecutor.submit(
                        enviar_thingspeak,
                        temperatura,
                        humedad
                    )

            except (ValueError, UnicodeDecodeError):

                continue

except KeyboardInterrupt:

    print("\nFinalizando sistema...")

finally:

    stm32.close()

    cliente.disconnect()
    cliente.loop_stop()

    ejecutor.shutdown(wait=True)

    print("Conexiones cerradas correctamente")