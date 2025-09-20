# ESP32 + Encoder + MPU6050 — Lectura y Envío de Datos (CSV o Binario)

Este firmware permite leer **un encoder en cuadratura** y un **MPU6050** (acelerómetro/giroscopio con temperatura) en un **ESP32 (Arduino Core 2.x)**.  
Los datos se pueden enviar por el puerto serie en dos formatos:

- **CSV (texto legible)** → útil para pruebas rápidas en Serial Monitor.  
- **Binario** → optimizado para ser leído con el script Python incluido en el proyecto.  

El formato de salida se selecciona fácilmente con **una sola variable en el código**.

---

## ⚙️ Requisitos

### Hardware
- **ESP32 Devkit**
- **MPU6050** conectado por I²C:
  - SDA → GPIO21
  - SCL → GPIO22
  - VCC → 3V3
  - GND → GND
- **Encoder** en cuadratura:
  - Canal A → GPIO25
  - Canal B → GPIO33
  - GND común
  - Entradas configuradas con `INPUT_PULLUP` (o resistencias externas)

### Software
- **Arduino Core 2.x** para ESP32 (importante: la API de timers cambió en la 3.x).  
- **PlatformIO** en VSCode. Configuración mínima en `platformio.ini`:

  ```ini
  platform = espressif32 @ ^6.1.0   ; Core 2.x
  board = esp32dev
  framework = arduino
  ```

- Librerías:
  - `Adafruit_MPU6050`
  - `Adafruit Unified Sensor`

---

## 🔀 Selección de formato de salida

Al inicio de `src/main.cpp` se define:

```cpp
#define OUTPUT_MODE 0   // CSV (texto)
#define OUTPUT_MODE 1   // Binario
```

- `0` → salida en **CSV**.  
- `1` → salida en **Binario** (para usar con el script Python).  

📌 Velocidad serie fija: **230400 baudios**.

---

## 📡 Protocolo de salida en **modo binario**

Cada frame tiene un tamaño total de **42 bytes**, compuesto así:

1. **Cabecera (2 bytes):** `0x55 0xAA`  
2. **Payload (40 bytes, little-endian):**
   - `t_us`  → `uint32` (4 B): tiempo actual (`micros()`)
   - `ax, ay, az` → `float` (12 B): aceleraciones (m/s²)
   - `gx, gy, gz` → `float` (12 B): velocidades angulares del giroscopio (rad/s)
   - `tempC` → `float` (4 B): temperatura del MPU (°C)
   - `rad_s` → `float` (4 B): velocidad angular calculada con el encoder (rad/s)
   - `enc_d` → `int32` (4 B): delta de pulsos del encoder desde el último frame

**Total:** 2 (sync) + 40 (payload) = **42 bytes por frame**.

---

## 📑 Formato en **modo CSV**

En `OUTPUT_MODE 0` se imprime una línea por frame con el encabezado:

```
t_us,ax,ay,az,gx,gy,gz,tempC,rad_s,enc_d
```

Ejemplo:

```
123456,0.012,-0.034,9.812,0.001,0.002,0.003,26.54,12.345678,47
```

---

## 🧮 Cálculo de `rad_s` (encoder)

El firmware calcula la velocidad angular del motor a partir de los pulsos del encoder:

```
rad_s = (enc_d / PULSOS_POR_VUELTA) * 2π / dt
```

- `enc_d`: número de pulsos detectados desde el último frame.  
- `PULSOS_POR_VUELTA`: resolución efectiva del encoder (ej. 2352 en este proyecto).  
- `dt`: tiempo transcurrido entre frames, medido con `micros()`.  

> Si cambias de encoder, ajusta `PULSOS_POR_VUELTA` en `main.cpp`.

---

## 🛠️ Consejos y solución de problemas

- **Error de compilación `timerAlarm not declared`**: estás usando Arduino Core 3.x. Cambia a **Core 2.x** en `platformio.ini`.  
- **No llegan datos en Python**: revisa baudios (230400), puerto correcto y que `OUTPUT_MODE` esté en `1`.  
- **Caracteres raros en monitor serie**: es normal en modo binario. Usa CSV (`OUTPUT_MODE 0`) para lectura humana.  
- **Unidades del giroscopio**: la librería de Adafruit entrega datos en **rad/s**. Si necesitas °/s, convierte en firmware o en Python.  

---

## ➕ Extensiones posibles

- Añadir **RPM**:
  ```
  rpm = rad_s * 60 / (2π)
  ```
- Cambiar frecuencia de muestreo: ajusta `IMU_US` en microsegundos (ej. `5000` → 200 Hz).  
- Aplicar un filtro digital a `rad_s` para suavizar lecturas en bajas velocidades.  
- Agregar lectura ADC y expandir el payload (ajustando `FRAME_SIZE` y `UNPACK_FMT` en Python).  

---

## 📄 Créditos

- Basado en **ESP32 Arduino Core 2.x** y librerías de **Adafruit**.  
- Código abierto para fines educativos y de proyecto.  
