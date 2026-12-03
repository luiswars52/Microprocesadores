import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import matplotlib.dates as mdates

from pathlib import Path

# ========================================
# CONFIGURACION
# ========================================

ARCHIVO = Path(__file__).parent / "datos_ambientales.csv"

INTERVALO = 1500
MAX_DATOS = 100

# ========================================
# CONFIGURACION DE VENTANA
# ========================================

fig, (ax1, ax2) = plt.subplots(
    2, 1,
    figsize=(12, 8)
)

fig.canvas.manager.set_window_title(
    "Actividad Final - Monitoreo Ambiental"
)

fig.suptitle(
    "Sistema de monitoreo ambiental STM32",
    fontsize=18
)

texto = fig.text(
    0.5,
    0.92,
    "Esperando mediciones...",
    ha="center",
    fontsize=12
)

# ========================================
# GRAFICA DE TEMPERATURA
# ========================================

linea1, = ax1.plot(
    [],
    [],
    color="red",
    marker="o",
    markersize=4,
    linewidth=1.5
)

ax1.set_title("Temperatura ambiental")
ax1.set_ylabel("Temperatura (°C)")
ax1.set_ylim(0, 50)
ax1.grid(True)

# ========================================
# GRAFICA DE HUMEDAD
# ========================================

linea2, = ax2.plot(
    [],
    [],
    color="blue",
    marker="o",
    markersize=4,
    linewidth=1.5
)

ax2.set_title("Humedad relativa")
ax2.set_ylabel("Humedad (%)")
ax2.set_xlabel("Hora")
ax2.set_ylim(0, 100)
ax2.grid(True)

# ========================================
# FORMATO DE TIEMPO
# ========================================

for ax in (ax1, ax2):

    ax.xaxis.set_major_formatter(
        mdates.DateFormatter("%H:%M:%S")
    )

    ax.tick_params(
        axis="x",
        labelrotation=20
    )

fig.tight_layout(
    rect=[0, 0, 1, 0.85]
)

# ========================================
# LECTURA Y ANALISIS DEL CSV
# ========================================

def actualizar(frame):

    if not ARCHIVO.exists():

        texto.set_text(
            "Esperando archivo CSV..."
        )

        return linea1, linea2

    try:

        # Leer CSV mediante Pandas

        datos = pd.read_csv(
            ARCHIVO,
            encoding="utf-8-sig"
        )

        if datos.empty:

            return linea1, linea2

        # Convertir valores numericos

        datos["Temperatura (C)"] = pd.to_numeric(
            datos["Temperatura (C)"],
            errors="coerce"
        )

        datos["Humedad (%)"] = pd.to_numeric(
            datos["Humedad (%)"],
            errors="coerce"
        )

        # Combinar fecha y hora

        datos["Tiempo"] = pd.to_datetime(
            datos["Fecha"].astype(str) + " " +
            datos["Hora"].astype(str),
            format="%d/%m/%Y %H:%M:%S",
            errors="coerce"
        )

        # Eliminar registros invalidos

        datos = datos.dropna(
            subset=[
                "Tiempo",
                "Temperatura (C)",
                "Humedad (%)"
            ]
        )

        if datos.empty:

            return linea1, linea2

        # Seleccionar ultimas 100 mediciones

        datos = datos.tail(MAX_DATOS)

        tiempos = datos["Tiempo"]

        temperaturas = datos["Temperatura (C)"]

        humedades = datos["Humedad (%)"]

        # Actualizar curvas

        linea1.set_data(
            tiempos,
            temperaturas
        )

        linea2.set_data(
            tiempos,
            humedades
        )

        # Actualizar escalas

        ax1.relim()
        ax1.autoscale_view(
            scalex=True,
            scaley=False
        )

        ax2.relim()
        ax2.autoscale_view(
            scalex=True,
            scaley=False
        )

        # Obtener ultima medicion

        ultima = datos.iloc[-1]

        temperatura = ultima["Temperatura (C)"]
        humedad = ultima["Humedad (%)"]

        # Mostrar valores actuales

        texto.set_text(
            f"Fecha: {ultima['Fecha']}    "
            f"Hora: {ultima['Hora']}\n"
            f"Temperatura: {temperatura:.1f} °C | "
            f"Humedad: {humedad:.1f} %"
        )

    except (
        OSError,
        ValueError,
        KeyError,
        pd.errors.EmptyDataError,
        pd.errors.ParserError
    ):

        pass

    return linea1, linea2

# ========================================
# EJECUTAR GRAFICAS
# ========================================

ani = animation.FuncAnimation(
    fig,
    actualizar,
    interval=INTERVALO,
    cache_frame_data=False
)

plt.show()