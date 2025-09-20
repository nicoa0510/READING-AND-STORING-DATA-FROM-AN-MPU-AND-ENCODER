[README.md](https://github.com/user-attachments/files/22441401/README.md)
# Proyecto ESP32 + MPU6050 + Encoder → Lectura y Análisis en Python

Este repositorio contiene dos partes principales:

1. **Firmware para ESP32** (`/2senales`):  
   Código en C++ que lee un **MPU6050** y un **encoder en cuadratura**, y envía los datos vía puerto serie en formato **CSV** o **binario**.  

2. **Procesamiento en Python** (`/Entrega_finapy`):  
   Script que se conecta al puerto serie, recibe los frames binarios del ESP32 y guarda los datos en un archivo CSV para análisis posterior.  
   Incluye también una carpeta `datos/` con muestras reales recolectadas.

---

## 🚀 Requisitos

### General
- [Visual Studio Code](https://code.visualstudio.com/)  
- [PlatformIO](https://platformio.org/install/ide?install=vscode) (extensión de VSCode).  
- **Python 3.8+** instalado en tu sistema.  

### Librerías Arduino (para ESP32)
Se instalan automáticamente al compilar con PlatformIO, pero se requieren:
- `Adafruit_MPU6050`
- `Adafruit Unified Sensor`

### Paquetes Python
Instalar dependencias necesarias con:
```bash
pip install pyserial
```

---

## 📂 Estructura del repositorio

```
.
├── 2senales/                # Código de firmware ESP32
│   ├── include/
│   │   └── README2.md       # Instrucciones específicas del firmware
│   ├── src/
│   │   └── main.cpp         # Código principal para el ESP32
│   └── platformio.ini       # Configuración de PlatformIO
│
├── Entrega_finapy/          # Scripts Python
│   ├── Leer_serial.py       # Script para capturar datos del ESP32
│   └── datos/               # Carpeta con datos recolectados
│       └── *.csv
│
└── README.md                # Este archivo (instrucciones generales)
```

---

## ⚙️ Cómo usar el firmware del ESP32

1. Abre la carpeta **`2senales`** en **VSCode** con la extensión **PlatformIO** instalada.  
2. Conecta tu **ESP32** al PC.  
3. Compila y sube el proyecto con el botón **PlatformIO: Upload**.  
4. Configura el firmware editando en `src/main.cpp`:
   ```cpp
   #define OUTPUT_MODE 0   // CSV humano (para Serial Monitor)
   #define OUTPUT_MODE 1   // Binario (para script Python)
   ```
   > Usa `OUTPUT_MODE 1` si vas a capturar con Python.  

5. Abre el **Serial Monitor** de PlatformIO si solo quieres ver datos en CSV.  

---

## 🐍 Cómo usar el script de Python

1. Abre una terminal en la carpeta `Entrega_finapy`.  
2. Ejecuta el script con la sintaxis:

   ```bash
   python Leer_serial.py archivo_salida.csv COM12 1000
   ```

   - `archivo_salida.csv` → nombre del archivo donde se guardarán los datos.  
   - `COM12` → puerto serie donde está conectado el ESP32 (ejemplo en Windows).  
     - En Linux/Mac puede ser `/dev/ttyUSB0` o `/dev/tty.SLAB_USBtoUART`.  
   - `1000` → número de muestras a capturar.  

3. Una vez finalizado, revisa el CSV generado en la carpeta indicada.  

---

## 📊 Datos recolectados

En `Entrega_finapy/datos/` encontrarás **ejemplos reales** de datos obtenidos con el sistema, listos para usar en análisis.  

El formato de salida es:

```
t_us, ax, ay, az, gx, gy, gz, tempC, rad_s, enc_d
```

---

## 🔧 Notas importantes

- **Baud rate fijo**: `230400` en firmware y en Python.  
- **Modo binario**: usa `OUTPUT_MODE 1` para capturar con Python.  
- **PlatformIO**: necesario en VSCode para compilar y subir el código al ESP32.  
- **Puerto ocupado**: cierra el Serial Monitor antes de ejecutar el script Python.  
- **Encoder**: asegúrate de definir correctamente `PULSOS_POR_VUELTA` en `main.cpp`.  

---

## 📌 Próximas mejoras (opcional)

- Incluir cálculo de **RPM** además de `rad_s`.  
- Agregar soporte para guardar también timestamp del PC en Python.  
- Añadir filtros digitales para suavizar lecturas del encoder.  

---

## 📄 Licencia

Uso libre para fines educativos y de proyecto.  
