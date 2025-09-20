import serial
import csv
import sys
import struct
from typing import List, Optional

SYNC = b'\x55\xaa'      # cabecera
FRAME_SIZE = 42         # 2(sync) + 4(u32) + 8*4 (floats) + 4(i32)
PAYLOAD_SIZE = FRAME_SIZE - 2
UNPACK_FMT = '<I8fi'    # t_us (u32), 8 floats (ax..gz, tempC, rad_s), enc_d (i32)

# Campos a guardar en CSV
FIELDS = ['t_us', 'ax', 'ay', 'az', 'gx', 'gy', 'gz', 'tempC', 'rad_s', 'enc_d']


class MPU6050_2_csv:
    def __init__(self, ser_port: str):
        self.ser_port = ser_port
        self.file_name: Optional[str] = None
        self.n_samples: int = 0
        self.port_open: bool = False
        self.values_list: List[List[float]] = []
        self.s_comm: Optional[serial.Serial] = None

    def connect(self):
        try:
            self.s_comm = serial.Serial(self.ser_port, baudrate=230400, timeout=1)
            self.s_comm.reset_input_buffer()
            self.port_open = True
            print(f"Puerto serial abierto en {self.ser_port} @ 230400")
        except Exception as e:
            print(f"Falló abrir el puerto serial {self.ser_port}: {e}")

    def disconnect(self):
        if self.port_open and self.s_comm:
            try:
                self.s_comm.close()
            except Exception:
                pass
            print("Puerto serial cerrado")
        self.port_open = False
        self.s_comm = None

    def _find_sync(self) -> bool:
        """Bloqueante: consume bytes hasta encontrar SYNC."""
        assert self.s_comm is not None
        buf = bytearray()
        while True:
            b = self.s_comm.read(1)
            if not b:
                return False  # timeout
            buf += b
            if len(buf) > 2:
                buf = buf[-2:]
            if buf == SYNC:
                return True

    def _read_frame(self) -> Optional[List[float]]:
        """Lee 1 frame completo; devuelve lista con 10 valores o None si falla."""
        assert self.s_comm is not None

        if not self._find_sync():
            return None

        payload = self.s_comm.read(PAYLOAD_SIZE)
        if len(payload) != PAYLOAD_SIZE:
            return None

        try:
            # t_us, ax, ay, az, gx, gy, gz, tempC, rad_s, enc_d
            data = struct.unpack(UNPACK_FMT, payload)
            t_us = data[0]
            ax, ay, az, gx, gy, gz, tempC, rad_s = data[1:9]
            enc_d = data[9]
            return [t_us, ax, ay, az, gx, gy, gz, tempC, rad_s, enc_d]
        except struct.error:
            return None

    def VOL_capture(self, n_samples: int):
        """Captura n_samples frames binarios y los deja en self.values_list."""
        if not self.port_open or self.s_comm is None:
            print("Puerto serial no abierto")
            return

        self.n_samples = int(n_samples)
        print(f"Inicia captura de {self.n_samples} muestras (binario)")

        self.values_list = [None] * self.n_samples
        captured = 0
        consecutive_failures = 0

        while captured < self.n_samples:
            frame = self._read_frame()
            if frame is None:
                consecutive_failures += 1
                if consecutive_failures % 50 == 0:
                    print("Reintentando sync/lectura...")
                if consecutive_failures > 1000:
                    print("Demasiados fallos de lectura. Abortando.")
                    break
                continue

            consecutive_failures = 0
            self.values_list[captured] = frame
            captured += 1

            if captured % max(1, self.n_samples // 10) == 0:
                print(f"Capturadas {captured}/{self.n_samples}")

        self.values_list = [row for row in self.values_list if row is not None]
        print(f"Captura terminada: {len(self.values_list)} muestras válidas")

    def VOL_save(self, file_name: str):
        """Guarda el CSV con encabezado FIELDS."""
        self.file_name = file_name
        print(f"Guardando archivo CSV en {self.file_name} ...")
        with open(self.file_name, 'w', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(FIELDS)
            writer.writerows(self.values_list)
        print(f"Archivo: {self.file_name} guardado")


if __name__ == "__main__":
    print("Inicio...")

    if len(sys.argv) > 3:
        print("Tomando argumentos")
        file_name = sys.argv[1]
        port = sys.argv[2]
        n_samples = int(sys.argv[3])

        my_MPU = MPU6050_2_csv(port)
        my_MPU.connect()
        if my_MPU.port_open:
            my_MPU.VOL_capture(n_samples)
            my_MPU.VOL_save(file_name)
            my_MPU.disconnect()
    else:
        print("Faltan argumentos...")
        print("Uso:")
        print("python3 MPU6050.py archivo_csv puerto_serial numero_muestras")
