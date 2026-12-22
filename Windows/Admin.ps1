$ErrorActionPreference = 'Stop'
try {
  $id = [Security.Principal.WindowsIdentity]::GetCurrent()
  $admin = [Security.Principal.WindowsPrincipal]::new($id)
  if (!$admin.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Bitte Setup per Rechtsklick als Administrator starten.' }
  $names = @('Oneklick_OBS','Oneklick_Songify')
  Write-Host "Konto $($id.Name) - nur mit dem eigenen Administratorkonto fortfahren."
  $mode = Read-Host 'E = Einrichten, R = beide Aufgaben entfernen, Enter = Abbruch'
  if ($mode -eq 'R') {
    foreach ($n in $names) {
      if (Get-ScheduledTask -TaskPath '\' -TaskName $n -ErrorAction SilentlyContinue) {
        Unregister-ScheduledTask -TaskPath '\' -TaskName $n -Confirm:$false
      }
    }
    Write-Host 'Aufgaben entfernt. Anwendungsdateien bleiben erhalten.'
    exit 0
  }
  if ($mode -ne 'E') {exit 0}
  $pf = [Environment]::GetFolderPath('ProgramFiles')
  $obs = Join-Path $pf 'obs-studio\bin\64bit\obs64.exe'
  $dest = Join-Path $pf 'Songify'
  $song = Join-Path $dest 'Songify.exe'
  if (!(Test-Path -LiteralPath $obs -PathType Leaf)) {throw "Fehlt: $obs"}
  foreach ($n in $names) {
    if (Get-ScheduledTask -TaskPath '\' -TaskName $n -ErrorAction SilentlyContinue) {throw "Aufgabe existiert: $n. Erst pruefen, bei Bedarf mit R entfernen."}
  }
  if (!(Test-Path -LiteralPath $dest)) {
    $source = (Read-Host 'Vollstaendiger Pfad zum vertrauenswuerdigen Songify-Ordner').Trim('"')
    if (!$source -or !(Test-Path -LiteralPath $source -PathType Container)) {throw 'Ordner fehlt.'}
    if (!(Test-Path -LiteralPath (Join-Path $source 'Songify.exe') -PathType Leaf)) {throw "Songify fehlt in $source"}
    if (Get-ChildItem -LiteralPath $source -Force -Recurse -Attributes ReparsePoint) {throw 'Links im Quellordner. Bitte Songify separat installieren.'}
    Write-Host "Kopiere den gesamten Ordner $source nach $dest. Bitte Songify vorher schliessen."
    if ((Read-Host 'Nur bei vertrauenswuerdiger Kopie mit JA bestaetigen') -ne 'JA') {exit 0}
    New-Item -ItemType Directory -Path $dest | Out-Null
    & "$env:SystemRoot\System32\robocopy.exe" $source $dest /E /XJ /COPY:DAT /DCOPY:DAT /R:1 /W:1
    if ($LASTEXITCODE -ge 8) {throw 'Kopie fehlgeschlagen. Zielordner vor neuem Versuch pruefen.'}
  }
  foreach ($file in @($obs,$song)) {
    $item = Get-Item -LiteralPath $file
    if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {throw 'Unerwarteter Dateityp'}
    $folder = $item.Directory
    while ($folder) {
      if ($folder.Attributes -band [IO.FileAttributes]::ReparsePoint) {throw 'Verknuepfter Installationsordner'}
      $folder = $folder.Parent
    }
  }
  Write-Host "Dauerhafte Freigabe mit hoechsten Rechten auf Abruf: $obs und $song"
  if ((Read-Host 'Diese beiden Programme kuenftig ohne UAC starten? JA zum Einrichten') -ne 'JA') {exit 0}
  $principal = New-ScheduledTaskPrincipal -UserId $id.Name -LogonType Interactive -RunLevel Highest
  $settings = New-ScheduledTaskSettingsSet -ExecutionTimeLimit ([TimeSpan]::Zero) -MultipleInstances IgnoreNew -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries
  $created = @()
  try {
    $apps = @($obs,$song)
    for ($i=0; $i -lt 2; $i++) {
      $action = New-ScheduledTaskAction -Execute $apps[$i] -WorkingDirectory (Split-Path $apps[$i])
      Register-ScheduledTask -TaskName $names[$i] -TaskPath '\' -Action $action -Principal $principal -Settings $settings -Description 'Oneklick, nur auf Abruf' | Out-Null
      $created += $names[$i]
    }
  } catch {
    foreach ($n in $created) {Unregister-ScheduledTask -TaskName $n -TaskPath '\' -Confirm:$false}
    throw
  }
  Write-Host 'Fertig. Oneklick setup.exe normal starten.'
} catch {Write-Host $_.Exception.Message -ForegroundColor Red; exit 1}
