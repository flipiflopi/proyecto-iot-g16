"""Compila una versión nueva y la deja lista en el servidor FOTA (etapa 9).

Para cada equipo pedido compila el firmware con su número de versión y deja en
servidor/II16/:  <equipo>.bin  (el firmware)  y  <equipo>.txt  (la versión).
No hace falta tocar FW_CONSOLA / FW_MANDO / ID_MANDO en el código: se pasan al compilar.

    python preparar_version.py 2                      # consola, cazador y pájaro -> v2
    python preparar_version.py 3 --equipos consola    # solo la consola -> v3
    python -m http.server 8000                        # servir la carpeta (en servidor/)

En secrets.h (consola y mandos):  #define FOTA_URL "http://IP_DEL_PC:8000/II16"
Necesita arduino-cli (viene con el Arduino IDE 2) y el core esp32 instalado.
Consola/secrets.h tiene que existir (la consola no compila sin él).
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

AQUI = os.path.dirname(os.path.abspath(__file__))
JUEGO = os.path.normpath(os.path.join(AQUI, '..', '..', 'etapa06-juego-web'))
SALIDA = os.path.join(AQUI, 'II16')
FQBN = 'esp32:esp32:esp32c3'

# equipo -> (carpeta del sketch, defines)
EQUIPOS = {
    'consola': ('Consola', lambda v: [f'-DFW_CONSOLA={v}']),
    'cazador': ('MandoConsola', lambda v: ['-DID_MANDO=1', f'-DFW_MANDO={v}']),
    'pajaro':  ('MandoConsola', lambda v: ['-DID_MANDO=2', f'-DFW_MANDO={v}']),
}


def buscar_cli():
    if os.environ.get('ARDUINO_CLI'):
        return os.environ['ARDUINO_CLI']
    if shutil.which('arduino-cli'):
        return 'arduino-cli'
    ide = os.path.join(os.environ.get('LOCALAPPDATA', ''), 'Programs', 'Arduino IDE', 'resources', 'app', 'lib',
                       'backend', 'resources', 'arduino-cli.exe')
    if os.path.exists(ide):
        return ide
    sys.exit('No encuentro arduino-cli. Instaladlo o poned su ruta en la variable ARDUINO_CLI.')


def compilar(cli, equipo, version):
    carpeta, defines = EQUIPOS[equipo]
    sketch = os.path.join(JUEGO, carpeta)
    build = os.path.join(tempfile.gettempdir(), f'fota_{equipo}')
    print(f'\n=== {equipo} v{version} ({carpeta}) ===', flush=True)
    r = subprocess.run([cli, 'compile', '--fqbn', FQBN, '--build-path', build,
                        '--build-property', 'compiler.cpp.extra_flags=' + ' '.join(defines(version)), sketch])
    if r.returncode != 0:
        sys.exit(f'Error compilando {equipo}')
    os.makedirs(SALIDA, exist_ok=True)
    shutil.copy(os.path.join(build, carpeta + '.ino.bin'), os.path.join(SALIDA, equipo + '.bin'))
    # la versión se escribe al final: así nadie ve una versión nueva sin su .bin
    with open(os.path.join(SALIDA, equipo + '.txt'), 'w') as f:
        f.write(f'{version}\n')
    print(f'-> II16/{equipo}.bin ({os.path.getsize(os.path.join(SALIDA, equipo + ".bin"))} bytes) y II16/{equipo}.txt = {version}')


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description='Compila y publica una versión en el servidor FOTA local')
    ap.add_argument('version', type=int, help='número de versión (mayor que la que tienen las placas)')
    ap.add_argument('--equipos', nargs='+', choices=list(EQUIPOS), default=list(EQUIPOS))
    a = ap.parse_args()
    cli = buscar_cli()
    for e in a.equipos:
        compilar(cli, e, a.version)
    print('\nListo. Servid la carpeta con:  python -m http.server 8000   (dentro de servidor/)')
