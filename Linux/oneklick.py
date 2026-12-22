#!/usr/bin/env python3
"""Oneklick • Stream Overlay Autostart for Linux."""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PySide6.QtCore import Qt, QLockFile, QTimer
from PySide6.QtWidgets import (QApplication, QFileDialog, QFrame, QHBoxLayout,
    QLabel, QLineEdit, QMessageBox, QPushButton, QScrollArea, QVBoxLayout, QWidget)

HOME = Path(os.environ.get("XDG_CONFIG_HOME") or Path.home()/".config")/"oneklick"
CONFIG = HOME/"profile.json"
LIMIT = 64
TITLE = "Stream Overlay Autostart"
FLAT = re.compile(r"[A-Za-z_][\w-]*(?:\.[\w-]+){2,}", re.ASCII)


def flatpaks(running=False):
    if not shutil.which("flatpak"):
        return set()
    try:
        args = ["ps"] if running else ["list", "--app"]
        data = subprocess.check_output(["flatpak", *args, "--columns=application"],
                                       stderr=subprocess.DEVNULL, text=True, timeout=4)
        return set(data.splitlines())
    except (OSError, subprocess.SubprocessError):
        return set()


def default_rows():
    obs = shutil.which("obs")
    if not obs and "com.obsproject.Studio" in flatpaks():
        obs = "com.obsproject.Studio"
    return [("OBS Studio", obs or "")]


def name_for(target):
    name = Path(target).name.removesuffix(".AppImage")
    if name in ("obs", "com.obsproject.Studio"):
        return "OBS Studio"
    return name.rsplit(".", 1)[-1] if FLAT.fullmatch(target) else name


def resolve(target, installed):
    path = Path(target).expanduser()
    if path.is_absolute():
        if path.is_file() and os.access(path, os.X_OK):
            return str(path)
        raise ValueError("Datei fehlt oder ist nicht ausführbar.")
    if FLAT.fullmatch(target):
        if target in installed:
            return target
        raise ValueError("Flatpak-ID nicht installiert oder Flatpak nicht verfügbar.")
    if "/" not in target and (found := shutil.which(target)) and Path(found).is_absolute():
        return found
    raise ValueError("Bitte einen ausführbaren Pfad, Programmnamen oder eine Flatpak-ID angeben.")


def profile(rows, twitch):
    if len(rows) > LIMIT:
        raise ValueError("Maximal 64 Einträge möglich.")
    if not re.fullmatch(r"[a-zA-Z0-9_]{0,25}", twitch):
        raise ValueError("Bitte nur den Twitch-Namen ohne Link oder @ eintragen.")
    installed = flatpaks() if any(FLAT.fullmatch(t.strip()) for _, t in rows) else set()
    apps = []
    for i, (name, target) in enumerate(rows, 1):
        target = target.strip()
        if not target and name.strip() in ("", "OBS Studio"):
            continue
        try:
            target = resolve(target, installed)
        except (ValueError, RuntimeError) as e:
            raise ValueError(f"Zeile {i} · {e}") from e
        if any(a["target"] == target for a in apps):
            raise ValueError(f"Zeile {i} · Dieses Programm steht bereits in der Liste.")
        apps.append(dict(name=name.strip() or name_for(target), target=target))
    return dict(apps=apps, twitch=twitch)


def save(path, data):
    path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    with tempfile.NamedTemporaryFile("w", dir=path.parent, encoding="utf-8", delete=False) as f:
        try:
            json.dump(data, f, ensure_ascii=False, indent=2)
            f.close()
            os.replace(f.name, path)
        finally:
            Path(f.name).unlink(missing_ok=True)


def read(path):
    data = json.loads(path.read_text(encoding="utf-8"))
    rows = [(a["name"], a["target"]) for a in data["apps"]]
    if len(rows)>LIMIT or not all(isinstance(s,str) and "\x00" not in s
             for s in [data["twitch"], *(v for row in rows for v in row)]):
        raise ValueError("Ungültiges Profil")
    return rows, data["twitch"]


def active(target):
    if FLAT.fullmatch(target):
        return target in flatpaks(True)
    target = os.path.realpath(target)
    for p in Path("/proc").glob("[0-9]*"):
        try:
            if p.stat().st_uid != os.getuid():
                continue
            if os.readlink(p/"exe") == target:
                return True
            if (p/"cmdline").read_bytes().split(b"\0", 1)[0] == os.fsencode(target):
                return True
            if target.lower().endswith(".appimage") and b"APPIMAGE="+os.fsencode(target) in (p/"environ").read_bytes().split(b"\0"):
                return True
        except OSError:
            continue
    return False


def launch(item):
    if "twitch" in item:
        args = ["xdg-open","https://dashboard.twitch.tv/u/"+item["twitch"]+"/stream-manager"]
        cwd = None
    else:
        target = item["target"]
        if active(target):
            return None
        flat = bool(FLAT.fullmatch(target))
        args = ["flatpak","run",target] if flat else [target]
        cwd = None if flat else str(Path(target).parent)
    return subprocess.Popen(args, cwd=cwd, start_new_session=True, stdin=subprocess.DEVNULL)


STYLE = """
QWidget { background: #101929; color: #e6effc; font: 14px "DejaVu Sans"; }
#brand {color: #54deed; font-size:12px; font-weight: bold; letter-spacing: 2px;}
#title {font-size:26px; font-weight:bold;}
#sub {color:#b4c5dc;}
#count {color:#ffa968; font-weight:bold;}
#num {color:#62deea; font-weight:bold;}
QLineEdit {border:1px solid #364966; background:#17263d; border-radius:6px; padding:8px; selection-background-color:#176d82;}
QLineEdit:focus {border:1px solid #53dfe9;}
QPushButton {background:#223652; border-radius:6px; padding:9px 12px; font-weight:bold;}
QPushButton:hover {background:#334e70;}
QPushButton:focus {border:1px solid #60d9ef;}
QPushButton:disabled {color:#63728b;}
#main {background:#5addec; color:#071827;}
#main:hover {background:#92f2fc;}
#remove {color:#ffb082;}
QScrollArea {border:0;}
QScrollBar:vertical {background:#17263d; width:10px;}
QScrollBar::handle:vertical {background:#54718d; border-radius:4px;}
#rule {background:#2b3c58;}
"""


def label(text, style="sub"):
    w = QLabel(text)
    w.setTextFormat(Qt.PlainText)
    w.setObjectName(style)
    return w


def button(text, cb, style=""):
    w = QPushButton(text)
    w.setObjectName(style)
    w.clicked.connect(lambda checked=False: cb())
    return w


class Window(QWidget):
    def __init__(self):
        super().__init__()
        self.setWindowTitle(TITLE)
        self.outer = QVBoxLayout(self)
        self.outer.setContentsMargins(26,22,26,22)
        self.outer.setSpacing(12)
        self.outer.addWidget(label("ONEKLICK    /    LINUX", "brand"))
        self.outer.addWidget(label(TITLE,"title"))
        self.timer = QTimer(self)
        self.timer.setSingleShot(True)
        self.timer.timeout.connect(self.step)

    def workspace(self):
        if hasattr(self,"panel"):
            self.outer.removeWidget(self.panel)
            self.panel.hide()
            self.panel.deleteLater()
        self.panel = QWidget()
        self.outer.addWidget(self.panel,1)
        layout = QVBoxLayout(self.panel)
        layout.setContentsMargins(0,0,0,0)
        layout.setSpacing(14)
        return layout

    def editor(self,rows,twitch=""):
        self.timer.stop()
        self.setWindowFlag(Qt.WindowStaysOnTopHint,False)
        box = self.workspace()
        header = QHBoxLayout()
        header.addWidget(label("Startreihenfolge  ·  3 Sekunden Abstand"))
        header.addStretch()
        self.count = label("","count")
        header.addWidget(self.count)
        box.addLayout(header)
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        content = QWidget()
        self.listing = QVBoxLayout(content)
        self.listing.setAlignment(Qt.AlignTop)
        self.listing.setContentsMargins(0,4,12,4)
        self.listing.setSpacing(10)
        scroll.setWidget(content)
        box.addWidget(scroll,1)
        self.rows = []
        self.plus = button("+ Programm hinzufügen",lambda:self.add())
        box.addWidget(self.plus,0,Qt.AlignLeft)
        for name,path in rows:
            self.add(name,path,False)
        self.refresh()
        line = QFrame()
        line.setObjectName("rule")
        line.setFixedHeight(1)
        box.addWidget(line)
        twitchrow = QHBoxLayout()
        twitchrow.addWidget(label("Twitch-Kanal  ·  optional"))
        self.channel = QLineEdit(twitch)
        self.channel.setPlaceholderText("Kanalname ohne @")
        self.channel.setMaxLength(25)
        twitchrow.addWidget(self.channel,1)
        box.addLayout(twitchrow)
        foot = QHBoxLayout()
        foot.addWidget(label("Leere Zeilen werden übersprungen."))
        foot.addStretch()
        foot.addWidget(button("Nur speichern",lambda:self.commit(False)))
        foot.addWidget(button("Speichern und starten",lambda:self.commit(True),"main"))
        box.addLayout(foot)
        self.resize(990,540)
        self.show()

    def add(self,name="",path="",focus=True):
        if len(self.rows)>=LIMIT:
            return
        w = QWidget()
        line = QHBoxLayout(w)
        line.setContentsMargins(0,0,0,0)
        w.num = label("","num")
        w.name,w.path = QLineEdit(name),QLineEdit(path)
        w.name.setPlaceholderText("Anzeigename")
        w.name.setMaxLength(80)
        w.path.setPlaceholderText("Pfad, Befehl oder Flatpak-ID")
        w.name.setMinimumWidth(112)
        w.path.setMinimumWidth(175)
        line.addWidget(w.num)
        line.addWidget(w.name,2)
        line.addWidget(w.path,4)
        def choose():
            file,_ = QFileDialog.getOpenFileName(self,"Programm auswählen")
            if file:
                if not w.name.text() or w.name.text()==name_for(w.path.text()) or (not w.path.text() and w.name.text()=="OBS Studio"):
                    w.name.setText(name_for(file))
                w.path.setText(file)
        line.addWidget(button("Wählen",choose))
        w.up = button("↑",lambda:self.move_row(w,-1))
        w.down = button("↓",lambda:self.move_row(w,1))
        line.addWidget(w.up)
        line.addWidget(w.down)
        line.addWidget(button("Entfernen",lambda:self.remove(w),"remove"))
        self.listing.addWidget(w)
        self.rows.append(w)
        self.refresh()
        if focus:
            w.name.setFocus()

    def refresh(self):
        n = len(self.rows)
        self.count.setText(f"{n} / {LIMIT}")
        self.plus.setEnabled(n<LIMIT)
        for i,w in enumerate(self.rows):
            w.num.setText(f"{i+1:02}")
            w.up.setEnabled(i>0)
            w.down.setEnabled(i<n-1)

    def move_row(self,w,delta):
        at = self.rows.index(w)+delta
        if 0<=at<len(self.rows):
            self.rows.remove(w)
            self.rows.insert(at,w)
            self.listing.removeWidget(w)
            self.listing.insertWidget(at,w)
            self.refresh()

    def remove(self,w):
        self.rows.remove(w)
        self.listing.removeWidget(w)
        w.deleteLater()
        self.refresh()

    def commit(self,run):
        try:
            data = profile([(w.name.text(),w.path.text()) for w in self.rows],self.channel.text().strip())
            if run and not (data["apps"] or data["twitch"]):
                raise ValueError("Bitte ein Programm oder einen Twitch-Kanal eintragen.")
            save(CONFIG,data)
        except (ValueError,OSError) as exc:
            QMessageBox.warning(self,TITLE,str(exc))
            return
        if run:
            self.start(data)
        else:
            self.close()

    def start(self,data):
        self.queue = list(data["apps"])
        if data["twitch"]:
            self.queue.append(dict(name="Twitch Stream-Manager",twitch=data["twitch"]))
        self.failed = False
        self.setWindowFlag(Qt.WindowStaysOnTopHint,True)
        box = self.workspace()
        self.status = label("Bereit","num")
        box.addWidget(self.status)
        self.log = label("")
        self.log.setWordWrap(True)
        self.log.setAlignment(Qt.AlignTop)
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        scroll.setWidget(self.log)
        box.addWidget(scroll,1)
        box.addWidget(button("Schließen",self.close),0,Qt.AlignRight)
        self.resize(550,360)
        self.show()
        self.timer.start(250)

    def step(self):
        if not self.queue:
            self.status.setText("Startfehler · Einstellungen prüfen" if self.failed else "Fertig")
            if not self.failed:
                QTimer.singleShot(900,self.close)
            return
        item = self.queue.pop(0)
        self.status.setText(item["name"])
        delay = 3000
        try:
            proc = launch(item)
            msg = "Start angefordert" if proc else "Läuft bereits"
            if proc is None:
                delay = 150
        except OSError as exc:
            msg = str(exc)
            self.failed = True
        self.log.setText(f"{item['name']}  ·  {msg}\n"+self.log.text())
        self.timer.start(delay)


def main():
    parser = argparse.ArgumentParser(description=TITLE)
    parser.add_argument("--setup",action="store_true",help="Einstellungen öffnen")
    args = parser.parse_args()
    if os.geteuid()==0:
        parser.error("Bitte als normaler Benutzer starten.")
    app = QApplication([sys.argv[0]])
    app.setStyle("Fusion")
    app.setStyleSheet(STYLE)
    HOME.mkdir(mode=0o700,parents=True,exist_ok=True)
    lock = QLockFile(str(HOME/"launch.lock"))
    lock.setStaleLockTime(0)
    if not lock.tryLock(0):
        QMessageBox.information(None,TITLE,"Oneklick ist bereits geöffnet oder der Profilordner ist gesperrt.")
        return 1
    window = Window()
    rows,twitch = [],""
    try:
        if CONFIG.exists():
            rows,twitch = read(CONFIG)
        if not rows and not twitch:
            rows = default_rows()
            args.setup = True
        if args.setup:
            window.editor(rows,twitch)
        else:
            window.start(profile(rows,twitch))
    except (ValueError,TypeError,KeyError,OSError) as exc:
        window.editor(rows or default_rows(),twitch)
        QMessageBox.warning(window,TITLE,f"Profil prüfen. Erst beim Speichern wird es ersetzt.\n{exc}")
    return app.exec()


if __name__=="__main__":
    sys.exit(main())
