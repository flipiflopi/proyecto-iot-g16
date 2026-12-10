"""Genera la memoria en PDF a partir de los Markdown de esta carpeta.

Uso:   python generar_pdf.py            ->  Memoria_G16.pdf (en esta carpeta)
       python generar_pdf.py --html     ->  además deja el .html intermedio (para ver cómo queda en el navegador)

Junta MEMORIA.md + MANUAL-USUARIO.md (anexo) + FICHEROS.md (anexo) en un solo PDF.
Requiere:  pip install markdown   y Microsoft Edge (viene con Windows) o Chrome.
Los diagramas Mermaid se dibujan con mermaid.js (hace falta Internet al generar).
Cada vez que se rellenen datos en los .md, se vuelve a ejecutar.
"""
import html
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

import markdown

AQUI = os.path.dirname(os.path.abspath(__file__))
SALIDA = os.path.join(AQUI, "Memoria_G16.pdf")
PARTES = [("MEMORIA.md", None), ("MANUAL-USUARIO.md", "Anexo A. Manual de usuario"), ("FICHEROS.md", "Anexo B. Lista de ficheros")]
REPO = "https://github.com/flipiflopi/proyecto-iot-g16/blob/main/Plan/"

NAVEGADORES = [
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    r"C:\Program Files\Microsoft\Edge\Application\msedge.exe",
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
]

CSS = """
@page { size: A4; margin: 2cm 1.8cm; }
body { font-family: Arial, Helvetica, sans-serif; font-size: 10.5pt; line-height: 1.4; color: #111; }
h1 { font-size: 20pt; color: #1f4e79; margin: 0 0 4pt; }
h2 { font-size: 14pt; color: #1f4e79; border-bottom: 1.5px solid #1f4e79; padding-bottom: 2pt; margin-top: 18pt; }
h3 { font-size: 12pt; margin-top: 14pt; }
h4 { font-size: 11pt; margin-top: 10pt; }
h2, h3, h4 { page-break-after: avoid; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0; font-size: 9pt; page-break-inside: auto; }
tr { page-break-inside: avoid; }
th, td { border: 1px solid #b8c7d9; padding: 3pt 5pt; vertical-align: top; text-align: left; }
th { background: #eef3f8; }
code { font-family: Consolas, monospace; font-size: 9pt; background: #f3f3f3; padding: 0 2pt; }
pre { background: #f6f6f6; border: 1px solid #ddd; padding: 6pt; font-size: 8.5pt; white-space: pre-wrap; page-break-inside: avoid; }
pre code { background: none; padding: 0; }
pre.mermaid { background: none; border: none; text-align: center; }
blockquote { border-left: 3px solid #f0ad4e; background: #fff8ec; margin: 6pt 0; padding: 4pt 8pt; }
.anexo { page-break-before: always; }
.portada { text-align: center; padding-top: 6cm; page-break-after: always; }
.portada h1 { font-size: 30pt; }
.portada p { font-size: 13pt; color: #444; }
a { color: #1f4e79; text-decoration: none; }
.pend { background: #fde8c8; color: #8a4b00; border-radius: 3px; padding: 0 4pt; font-size: 8.5pt; font-weight: bold; font-style: normal; }
pre.mermaid svg { max-height: 15cm; }
li { margin: 1pt 0; }
"""


def preparar(texto):
    """Ajusta el Markdown de GitHub al de Python-Markdown: línea en blanco antes de cada lista
    y sangría de 4 espacios por nivel (GitHub acepta 2)."""
    salida, en_codigo, anterior = [], False, ""
    for linea in texto.split("\n"):
        if linea.lstrip().startswith("```"):
            en_codigo = not en_codigo
        if not en_codigo:
            sangria = len(linea) - len(linea.lstrip(" "))
            if sangria:
                linea = " " * (sangria * 2) + linea.lstrip(" ")
            es_lista = re.match(r"^\s*([-*]|\d+\.) ", linea)
            ant_lista = re.match(r"^\s*([-*]|\d+\.) ", anterior) or anterior.startswith(" ")
            if es_lista and not linea.startswith(" ") and anterior.strip() and not ant_lista:
                salida.append("")
        salida.append(linea)
        anterior = linea
    return "\n".join(salida)


def a_html(texto):
    texto = preparar(texto)
    # Bloques Mermaid -> <pre class="mermaid"> (los dibuja mermaid.js)
    mermaids = []

    def guardar(m):
        mermaids.append(m.group(1))
        return f"\n\nMERMAID{len(mermaids) - 1}\n\n"

    texto = re.sub(r"```mermaid\n(.*?)```", guardar, texto, flags=re.S)
    # Enlaces entre los .md: dentro del PDF no sirven -> enlace a GitHub
    texto = re.sub(r"\]\(\.\./([^)#]+\.md)(#[^)]*)?\)", lambda m: f"]({REPO}{m.group(1)})", texto)
    texto = re.sub(r"\]\((MEMORIA|MANUAL-USUARIO|FICHEROS)\.md\)", "](#)", texto)
    cuerpo = markdown.markdown(texto, extensions=["tables", "fenced_code", "sane_lists"])
    cuerpo = cuerpo.replace("⬜", '<span class="pend">pendiente</span>')
    for i, m in enumerate(mermaids):
        cuerpo = cuerpo.replace(f"<p>MERMAID{i}</p>", f'<pre class="mermaid">{html.escape(m.replace("flowchart LR", "flowchart TB"))}</pre>')
    return cuerpo


def leer(nombre):
    with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
        return f.read()


def construir():
    memoria = leer("MEMORIA.md")
    # Título y subtítulo de la memoria -> portada
    lineas = memoria.splitlines()
    titulo = lineas[0].lstrip("# ").strip()
    resto = "\n".join(lineas[1:])
    sub = re.search(r"^\*\*(.+?)\*\*\s*$", resto, flags=re.M)
    autores = re.search(r"^\*Integrantes:(.+)$", resto, flags=re.M)
    resto = resto.replace(sub.group(0), "", 1) if sub else resto
    resto = resto.replace(autores.group(0), "", 1) if autores else resto
    # Los anexos se incluyen en el propio PDF
    resto = re.sub(r"## Anexo A\..*", "", resto, flags=re.S)

    partes = ['<div class="portada">', f"<h1>{html.escape(titulo)}</h1>"]
    if sub:
        partes.append(f"<p>{html.escape(sub.group(1))}</p>")
    if autores:
        partes.append(f"<p>{a_html('*Integrantes:' + autores.group(1))}</p>")
    partes.append("</div>")
    partes.append(a_html(resto))
    for nombre, titulo_anexo in PARTES[1:]:
        texto = leer(nombre)
        texto = re.sub(r"^# .*\n", "", texto, count=1)
        partes.append(f'<div class="anexo"><h2>{titulo_anexo}</h2>{a_html(texto)}</div>')

    return f"""<!DOCTYPE html><html lang="es"><head><meta charset="utf-8">
<title>{html.escape(titulo)}</title><style>{CSS}</style>
<script src="https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.min.js"></script>
<script>
  window.addEventListener('load', async () => {{
    if (window.mermaid) {{
      mermaid.initialize({{ startOnLoad: false, theme: 'neutral', flowchart: {{ htmlLabels: true }} }});
      try {{ await mermaid.run(); }} catch (e) {{ console.error(e); }}
    }}
  }});
</script></head><body>{''.join(partes)}</body></html>"""


def main():
    navegador = next((n for n in NAVEGADORES if os.path.exists(n)), None) or shutil.which("msedge") or shutil.which("chrome")
    if not navegador:
        sys.exit("No encuentro Edge ni Chrome para imprimir el PDF.")
    pagina = construir()
    carpeta = tempfile.mkdtemp()
    ruta_html = os.path.join(carpeta, "memoria.html")
    with open(ruta_html, "w", encoding="utf-8") as f:
        f.write(pagina)
    if "--html" in sys.argv:
        shutil.copy(ruta_html, os.path.join(AQUI, "Memoria_G16.html"))
    # Se imprime en la carpeta temporal (ruta corta: Edge no escribe rutas de más de 260 caracteres) y luego se mueve
    pdf_temporal = os.path.join(carpeta, "memoria.pdf")
    subprocess.run([navegador, "--headless=new", "--disable-gpu", "--no-pdf-header-footer",
                    "--virtual-time-budget=15000", f"--user-data-dir={os.path.join(carpeta, 'perfil')}",
                    f"--print-to-pdf={pdf_temporal}", "file:///" + ruta_html.replace("\\", "/")],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=120)
    # Edge escribe el PDF unos segundos después de terminar el comando: esperar a que aparezca y deje de crecer
    tamano = -1
    for _ in range(120):
        time.sleep(0.5)
        if os.path.exists(pdf_temporal) and os.path.getsize(pdf_temporal) == tamano and tamano > 0:
            break
        tamano = os.path.getsize(pdf_temporal) if os.path.exists(pdf_temporal) else -1
    if not os.path.exists(pdf_temporal):
        shutil.rmtree(carpeta, ignore_errors=True)
        sys.exit("Edge no ha generado el PDF.")
    shutil.move(pdf_temporal, SALIDA)
    shutil.rmtree(carpeta, ignore_errors=True)
    print("PDF generado:", SALIDA)


if __name__ == "__main__":
    main()
