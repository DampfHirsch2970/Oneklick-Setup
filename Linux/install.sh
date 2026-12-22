#!/bin/sh
set -eu
if [ "$(id -u)" -eq 0 ]; then echo "Bitte ohne sudo starten." >&2; exit 1; fi
cd "$(dirname "$0")"
base=${XDG_DATA_HOME:-"$HOME/.local/share"}
dest="$base/oneklick"
mkdir -p "$dest" "$base/applications"
python3 -m venv "$dest/venv" || { echo "Python 3 mit venv benötigt." >&2; exit 1; }
"$dest/venv/bin/python" -m pip install -r requirements.txt
install -m 755 oneklick.py "$dest/oneklick.py"
"$dest/venv/bin/python" - "$dest" "$base/applications" <<'PY'
from pathlib import Path
import sys
from PySide6.QtWidgets import QApplication
folder,menu=map(Path,sys.argv[1:])
def quote(p):
    arg=str(p.resolve() if p.name=='oneklick.py' else p.absolute())
    return '"'+''.join('\\\\'+c if c in '\\"$' + chr(96) else '%%' if c=='%' else c for c in arg).replace('\\\\\\','\\\\\\\\')+'"'
for suffix,name,arg in [('', 'Oneklick', ''),('-setup','Oneklick – Einstellungen',' --setup')]:
    cmd=quote(folder/'venv/bin/python')+' '+quote(folder/'oneklick.py')+arg
    (menu/f'oneklick{suffix}.desktop').write_text(f"""[Desktop Entry]
Type=Application
Name={name}
Comment=Stream Overlay Autostart
Exec={cmd}
Icon=applications-multimedia
Terminal=false
Categories=Utility;
""",encoding="utf-8")
PY
echo "Fertig. Öffne Oneklick über das Anwendungsmenü."
