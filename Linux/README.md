# Oneklick für Linux

[← Zurück zur Übersicht](../README.md)

![Oneklick für Linux](../docs/header-linux.svg)

## Schnellstart

Entpacke das Archiv vollständig.

Du brauchst einen grafischen Linux-Desktop, Python 3.10 oder neuer mit `venv` und `pip` sowie Internet für die Ersteinrichtung. Für das Twitch-Dashboard wird `xdg-open` verwendet. Flatpak ist optional.

Öffne im entpackten Projektordner ein Terminal und führe Folgendes **ohne sudo** aus.

```sh
sh Linux/install.sh
```

Der Installer legt eine eigene Python-Umgebung mit PySide6 Essentials an. Danach findest du **Oneklick** und **Oneklick – Einstellungen** im Anwendungsmenü. Die Apps laufen unter deinem Benutzerkonto.

| Was möchtest du starten? | Beispiel für das Pfadfeld |
| --- | --- |
| Installiertes Programm | `obs` oder `/usr/bin/obs` |
| Ausführbares AppImage | `~/Apps/Player.AppImage` |
| Installiertes Flatpak | `com.obsproject.Studio` |

Verwende für Flatpaks nur die App-ID. Das Feld akzeptiert keine Shell-Befehle mit Argumenten. Die gewünschten Apps müssen für dein System verfügbar und bereits installiert sein.

<details>
<summary><strong>Direkt aus dem Quellcode starten</strong></summary>

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r Linux/requirements.txt
.venv/bin/python Linux/oneklick.py --setup
```

Für den normalen Start lässt du `--setup` weg. Dieser Weg erzeugt keine Menüeinträge.

</details>

## Programme einrichten

1. **Wählen** öffnet die Dateiauswahl. Übernimm den vorgeschlagenen Namen oder vergib einen eigenen. Die Datei selbst behält ihren Namen.
2. **+ Programm hinzufügen** ergänzt eine Zeile. Mit **↑** und **↓** änderst du die Reihenfolge. **Entfernen** löscht nur den Eintrag. Insgesamt sind 64 Apps möglich.
3. **Twitch** bleibt auf Wunsch leer. Trage andernfalls nur den Kanalnamen ohne @ ein. Linux verwendet den Standardbrowser.
4. **Speichern und starten** öffnet die Apps im Abstand von drei Sekunden. Das Fenster bleibt währenddessen möglichst im Vordergrund. Schließen stoppt weitere Startversuche. Bereits geöffnete Apps laufen weiter.

> [!NOTE]
> „Start angefordert“ bestätigt die Übergabe an das System. Eine App kann länger als drei Sekunden zum Laden brauchen. Oneklick startet weder die Übertragung noch eine automatische Anmeldung beim Systemstart.

## Fehlerhilfe

| Beobachtung | Was du prüfen kannst |
| --- | --- |
| Eine App fehlt nach einem Update | Wähle die neue Programmdatei aus. Besonders AppImages tragen oft die Version im Dateinamen. |
| Eine App öffnet sich doppelt oder wird übersprungen | Linux prüft Pfade und Flatpak-IDs. Bei Startprogrammen, die einen anderen Prozess öffnen, ist die Erkennung eingeschränkt. Das Dashboard kann einen neuen Tab öffnen. |
| Linux meldet eine fehlende Datei | Prüfe den Pfad und die Ausführungsberechtigung. Installierte Flatpak-IDs zeigt `flatpak list --app`. |
| Linux meldet fehlendes venv | Installiere das Python-venv-Paket deiner Distribution und wiederhole die Einrichtung. |
| Der Menüeintrag fehlt | Öffne das Menü erneut. Beim Standardpfad kannst du direkt `~/.local/share/oneklick/venv/bin/python ~/.local/share/oneklick/oneklick.py --setup` verwenden. |

## Speicherorte und Entfernen

| Bereich | Speicherort |
| --- | --- |
| Profil | `~/.config/oneklick/profile.json` |
| Programm | `~/.local/share/oneklick/` |
| Menüeinträge | `~/.local/share/applications/oneklick.desktop` und `oneklick-setup.desktop` |

Linux berücksichtigt abweichende Werte für `XDG_CONFIG_HOME` und `XDG_DATA_HOME`. Zum Entfernen schließt du Oneklick und löschst nur die genannten Programmdateien und Menüeinträge. Dein Profil kannst du für eine spätere Installation behalten.

## Entwicklung

**Linux** · Tests aus dem Projektordner mit installierten Python-Abhängigkeiten starten.

```sh
python3 -m unittest discover -s tests -v
```

**Teststand** · Die Oberfläche wurde im Qt-Offscreen-Modus geprüft. Flatpak und Browser wurden simuliert. Der Test auf einem vollständigen Linux-Desktop mit Livestream steht aus. Rückmeldungen sind als GitHub-Issue willkommen.
