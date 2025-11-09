import serial
import time
import pandas as pd
import matplotlib.pyplot as plt
from collections import deque

# --- CONFIGURACIÓN ---
PORT = "COM3"        # <-- Cambia al puerto de tu Arduino
BAUDRATE = 115200
TIMEOUT = 1
SAVE_CSV = True       # Cambia a False si no quieres guardar archivo
CSV_FILE = "poligrafo_datos.csv"
WINDOW_SIZE = 50      # número de muestras para graficar

# --- INICIO SERIAL ---
try:
    ser = serial.Serial(PORT, BAUDRATE, timeout=TIMEOUT)
    time.sleep(2)  # espera a que el Arduino reinicie
    print(f"Conectado a {PORT}")
except Exception as e:
    print("Error al conectar:", e)
    exit()

# --- ESTRUCTURAS ---
data = {
    "ms": [],
    "IR": [],
    "Red": [],
    "BPM": [],
    "TempC": []
}

# --- GRAFICACIÓN EN TIEMPO REAL ---
plt.ion()
fig, ax1 = plt.subplots()
ax2 = ax1.twinx()
ir_data = deque(maxlen=WINDOW_SIZE)
temp_data = deque(maxlen=WINDOW_SIZE)
bpm_data = deque(maxlen=WINDOW_SIZE)
time_data = deque(maxlen=WINDOW_SIZE)

# --- LOOP DE LECTURA ---
try:
    print("Leyendo datos... Presiona Ctrl+C para detener.\n")

    while True:
        line = ser.readline().decode(errors="ignore").strip()
        if not line or line.startswith("ms,"):
            continue  # salta encabezado o línea vacía

        parts = line.split(",")
        if len(parts) != 5:
            continue

        try:
            ms, ir, red, bpm, temp = parts
            ms, ir, red, bpm, temp = int(ms), int(ir), int(red), int(bpm), float(temp)
        except ValueError:
            continue

        data["ms"].append(ms)
        data["IR"].append(ir)
        data["Red"].append(red)
        data["BPM"].append(bpm)
        data["TempC"].append(temp)

        # Agregar a ventana
        time_data.append(ms / 1000)
        ir_data.append(ir)
        temp_data.append(temp)
        bpm_data.append(bpm)

        # Actualizar gráfico
        ax1.clear()
        ax2.clear()

        ax1.plot(time_data, ir_data, 'r-', label="IR")
        ax1.set_xlabel("Tiempo (s)")
        ax1.set_ylabel("IR", color='r')

        ax2.plot(time_data, temp_data, 'b-', label="Temp (°C)")
        ax2.set_ylabel("Temp (°C)", color='b')

        ax1.set_title(f"Pulso / Temp | Último BPM: {bpm}")
        plt.pause(0.01)

except KeyboardInterrupt:
    print("\nDetenido por el usuario.")

finally:
    ser.close()
    plt.ioff()
    plt.show()

    if SAVE_CSV and len(data["ms"]) > 0:
        df = pd.DataFrame(data)
        df.to_csv(CSV_FILE, index=False)
        print(f"Datos guardados en '{CSV_FILE}' con {len(df)} muestras.")
