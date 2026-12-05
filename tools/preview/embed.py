"""Embed exact native source revision and WASM; no network or private photos."""
import base64, json, subprocess, sys
from pathlib import Path
p=Path(__file__).parent
try:
    sha=subprocess.check_output(["git","rev-parse","--short","HEAD"],text=True).strip()
except Exception:
    sha="local-source"
html=(p/"preview.html.in").read_text()
html=html.replace("__WASM__",base64.b64encode(Path(sys.argv[1]).read_bytes()).decode())
html=html.replace("__PHOTO_MAPS__",json.dumps(json.loads((p/"photo-lut.json").read_text()),separators=(",",":")))
html=html.replace("__REV__",sha)
Path(sys.argv[2]).write_text(html)
