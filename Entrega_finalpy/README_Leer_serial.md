# ESP32 + MPU6050 + Encoder → Lectura en Python y guardado en CSV

Este proyecto permite que un **ESP32** envíe datos de un **MPU6050** (acelerómetro/giroscopio con temperatura) y un **encoder en cuadratura** por puerto serie, y que un script en **Python** (`Leer_serial.py`) los reciba en formato **binario** y los guarde en un archivo **CSV**.

> Asegúrate de que en tu firmware del ESP32 esté definido `#define OUTPUT_MODE 1` (modo **binario**) y de que el baud rate sea **230400**.

---

## Ejecución

Ejemplo en **Windows** (puerto `COM12`, 1000 muestras):

```bash
python Leer_serial.py datos.csv COM12 1000
```

- `datos.csv` → nombre del archivo de salida.  
- `COM12` → puerto serie (en Linux/Mac puede ser `/dev/ttyUSB0` o `/dev/tty.SLAB_USBtoUART`).  
- `1000` → número de frames a capturar.  

---

## Requisitos

- **Python 3.8+**
- Paquete necesario:
  ```bash
  pip install pyserial
  ```
- Firmware ESP32 (Core 2.x) configurado en **modo binario**:
  - **Baudios**: 230400  
  - **Cabecera**: `0x55 0xAA`  
  - **Frame total**: 42 bytes  
  - **Orden (little-endian)**:
    ```
    0..1   : SYNC = 0x55 0xAA
    2..5   : t_us   (uint32)   tiempo micros()
    6..9   : ax     (float)
    10..13 : ay     (float)
    14..17 : az     (float)
    18..21 : gx     (float)
    22..25 : gy     (float)
    26..29 : gz     (float)
    30..33 : tempC  (float)
    34..37 : rad_s  (float)    velocidad angular por encoder
    38..41 : enc_d  (int32)    delta de pulsos desde el frame anterior
    ```

---

## Formato de salida (CSV)

El archivo tendrá como encabezado:

```
t_us, ax, ay, az, gx, gy, gz, tempC, rad_s, enc_d
```

- `t_us`   → tiempo en microsegundos (`micros()` en ESP32).  
- `ax..az` → aceleraciones (m/s²).  
- `gx..gz` → giroscopio del MPU (rad/s, según la librería de Adafruit).  
- `tempC`  → temperatura del MPU (°C).  
- `rad_s`  → velocidad angular calculada desde el **encoder** (rad/s).  
- `enc_d`  → delta de pulsos del encoder entre frames.  

---

## Constantes importantes en `Leer_serial.py`

```python
SYNC = b'\x55\xaa'
FRAME_SIZE   = 42
PAYLOAD_SIZE = FRAME_SIZE - 2
UNPACK_FMT   = '<I8fi'   # t_us, 8 floats (ax..gz, tempC, rad_s), enc_d
FIELDS = ['t_us','ax','ay','az','gx','gy','gz','tempC','rad_s','enc_d']
baudrate = 230400
```

Si en el **firmware** cambias el orden o agregas/quitas campos, deberás modificar estas constantes para que coincidan.

---

## Flujo de trabajo

1. El script abre el puerto serie (`230400` baud).  
2. Busca la cabecera `0x55 0xAA`.  
3. Lee el payload de **40 bytes** y lo desempaqueta con `struct.unpack`.  
4. Repite hasta alcanzar el número de muestras indicado.  
5. Guarda todos los datos en un archivo CSV con encabezados definidos en `FIELDS`.  

---

## Solución de problemas

- **No captura nada / timeout**  
  - Verifica que el **ESP32 esté enviando en binario** (`OUTPUT_MODE 1`).  
  - Confirma el puerto (Windows: Administrador de dispositivos; Linux: `ls /dev/ttyUSB*`).  
  - Verifica que el baud rate sea el mismo en ESP32 y Python (**230400**).  

- **Datos corruptos o absurdos**  
  - Asegúrate de que el formato (`UNPACK_FMT`) coincida exactamente con el firmware.  
  - Endianness correcto: `little-endian` (`'<'`).  

- **Puerto ocupado**  
  - Cierra el Serial Monitor de Arduino/VSCode antes de ejecutar el script.  

- **Puerto distinto**  
  - Cambia `COM12` por el puerto correcto. En Linux, por ejemplo:  
    ```bash
    python Leer_serial.py datos.csv /dev/ttyUSB0 1000
    ```

---

## Extensiones sugeridas

- Guardar también el **timestamp de PC** (`time.time_ns()`) para comparar con `t_us`.  
- Calcular la **frecuencia real de llegada** (frames por segundo).  
- Añadir un modo de **stream infinito** (sin límite de muestras, detener con `Ctrl+C`).  

---

## Licencia

Uso libre para fines educativos y de proyecto.  
