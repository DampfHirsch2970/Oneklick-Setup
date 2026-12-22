# Oneklick für Windows

[← Zurück zur Übersicht](../README.md)

![Oneklick für Windows](main/docs/header-windows.svg)

## Schnellstart

Lade `Oneklick-Windows.zip` aus dem [neuesten Release](https://github.com/DampfHirsch2970/Oneklick-Setup/releases/latest) herunter und entpacke das Archiv vollständig.

1. Öffne den Ordner **Windows** und starte **Oneklick setup.exe** per Doppelklick mit normalen Benutzerrechten. Die EXE läuft ohne Installation.
2. Prüfe den vorgeschlagenen OBS-Pfad. Gespeicherte Einträge aus der vorherigen Version erscheinen beim Umstieg zur Kontrolle.
3. Richte deine [Programmliste](#programme-einrichten) ein. Für Änderungen öffne `Windows/Einstellungen.bat` oder halte beim Öffnen der EXE die Umschalttaste gedrückt.

Für die Grundfunktionen reicht die EXE. Sie ist nicht digital signiert. Der zugehörige C-Quellcode liegt in `Windows/Quelle`.

<details>
<summary><strong>Optionale Administratorrechte für OBS und Songify</strong></summary>

Das Häkchen **Admin** fordert pro Eintrag erhöhte Rechte an. Windows kann eine Bestätigung verlangen. Beim Ändern eines Pfads wird das Häkchen zurückgesetzt. Eine bereits laufende Anwendung behält ihre Rechte.

Für OBS und Songify gibt es zusätzlich zwei optionale Aufgaben für den Start mit erhöhten Rechten auf Abruf. Sie sind an diese Installationsorte gebunden.

| Anwendung | Erwarteter Pfad |
| --- | --- |
| OBS Studio | `%ProgramFiles%\obs-studio\bin\64bit\obs64.exe` |
| Songify | `%ProgramFiles%\Songify\Songify.exe` |

**Vor der Freigabe prüfen:** Auch andere Prozesse mit passenden Kontorechten können die registrierten Aufgaben auslösen. Verwende nur vertrauenswürdige Programme und Plugins in geschützten Ordnern. Die Einrichtung setzt beide Anwendungen und ein eigenes Administratorkonto voraus.

1. Prüfe `Admin_optional.bat` und `Admin.ps1`. Schließe OBS und Songify.
2. Starte die BAT-Datei als Administrator. Kontrolliere das Konto und wähle **E**.
3. Fehlt der Songify-Ordner, kannst du den vollständigen Programmordner kopieren lassen. Gib nur den einzelnen Songify-Ordner an. Die alte Kopie bleibt getrennt und wird nicht synchronisiert.
4. Prüfe die Zielpfade vor der Bestätigung. Wähle im Launcher die beiden angegebenen EXE-Dateien und aktiviere deren Admin-Häkchen.

**Rückgängig machen** · Öffne die BAT-Datei erneut als Administrator und wähle **R**. Das entfernt die Aufgaben `Oneklick_OBS` und `Oneklick_Songify`. Die Programme bleiben installiert. Die Benutzerkontensteuerung bleibt unverändert.

</details>

## Programme einrichten

1. **Wählen** öffnet die Dateiauswahl. Übernimm den vorgeschlagenen Namen oder vergib einen eigenen. Die Datei selbst behält ihren Namen.
2. **+ Programm hinzufügen** ergänzt eine Zeile. Mit **↑** und **↓** änderst du die Reihenfolge. **Entfernen** löscht nur den Eintrag. Insgesamt sind 64 Apps möglich.
3. **Twitch** bleibt auf Wunsch leer. Trage andernfalls nur den Kanalnamen ohne @ ein. Windows bevorzugt Chrome und verwendet ersatzweise den Standardbrowser.
4. **Speichern und starten** öffnet die Apps im Abstand von drei Sekunden. Das Fenster bleibt währenddessen möglichst im Vordergrund. Schließen stoppt weitere Startversuche. Bereits geöffnete Apps laufen weiter.

> [!NOTE]
> „Start angefordert“ bestätigt die Übergabe an das System. Eine App kann länger als drei Sekunden zum Laden brauchen. Oneklick startet weder die Übertragung noch eine automatische Anmeldung beim Systemstart.

## Fehlerhilfe

| Beobachtung | Was du prüfen kannst |
| --- | --- |
| Eine App fehlt nach einem Update | Wähle die neue Programmdatei aus. Besonders portable EXEs tragen oft die Version im Dateinamen. |
| Eine App öffnet sich doppelt oder wird übersprungen | Windows vergleicht Prozessnamen. Bei Startprogrammen, die einen anderen Prozess öffnen, ist die Erkennung eingeschränkt. Das Dashboard kann einen neuen Tab öffnen. |

## Speicherorte und Entfernen

| Bereich | Speicherort |
| --- | --- |
| Profil | `HKEY_CURRENT_USER\Software\Oneklick\StreamOverlay` |
| Programm | Entpackter Windows-Ordner |
| Menüeinträge | Keine |

Entferne zuerst die optionalen Aufgaben, falls eingerichtet. Schließe Oneklick und lösche den entpackten Programmordner. Dein Profil kannst du für eine spätere Installation behalten.

## Entwicklung

**Windows** · Build aus dem Projektordner mit Zig 0.13.0.

```sh
cd Windows/Quelle
zig cc -target x86_64-windows-gnu -Os -s -Wl,--subsystem,windows Oneklick.c Oneklick.rc -luser32 -lshell32 -lgdi32 -lshlwapi -lcomdlg32 -ladvapi32 -o "../Oneklick setup.exe"
```

**Teststand** · Die EXE wurde unter Windows getestet und funktioniert.
