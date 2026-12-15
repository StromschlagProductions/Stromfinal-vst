# Installation · Stromfinal v0.2 DEV

## Windows x64 VST3

1. `Stromfinal-0.2-DEV-Windows-x64-VST3.zip` und die zugehörige `SHA256SUMS-0.2.txt` herunterladen.
2. Optional die SHA256-Prüfsumme mit PowerShell anzeigen und mit der gleichnamigen Zeile der Prüfsummendatei vergleichen:

   ```powershell
   Get-FileHash .\Stromfinal-0.2-DEV-Windows-x64-VST3.zip -Algorithm SHA256
   ```

3. Studio One bzw. den verwendeten Host schließen. Das ZIP entpacken.
4. Den **vollständigen Ordner `Stromfinal.vst3`** nach `C:\Program Files\Common Files\VST3\` kopieren. Die darin enthaltenen Unterordner `Contents`, `x86_64-win` und `Resources` gehören zusammen. Nicht nur die innere Binärdatei kopieren.
5. Bei einer späteren Stromfinal-DEV-Aktualisierung ausschließlich den bisherigen Stromfinal-Ordner sichern und ersetzen. Andere LIVE-SERIES-Plugins und insbesondere Stromclip v1.0 bleiben unverändert.
6. Studio One starten, Plugins bei Bedarf neu einlesen und **Stromschlag Audio → Stromfinal** als Insert auf Musikbus oder Summe laden.

Dies ist ein manuelles DEV-Paket ohne Installer. Der Build verwendet eine statische MSVC-Laufzeit. Ein zusätzlicher eigenständiger VC++-Runtime-Installer gehört nicht zum Paket. Die numerische Host-/Dateiversion lautet `0.2.0`, die grafische DEV-Fußzeile **v0.2 DEV**.

Bei der ersten Prüfung einen moderaten Eingangspegel verwenden. Stromfinal enthält keine Spitzenbegrenzung. OUTPUT bleibt zunächst bei 0 dB. Bei gewünschter digitaler Sample-Peak-Begrenzung kann Stromclip separat hinter Stromfinal folgen; diese Installation verändert Stromclip nicht.

## Entfernen

Host schließen und ausschließlich `C:\Program Files\Common Files\VST3\Stromfinal.vst3` entfernen. Das Quellpaket und die Dokumentation benötigen keine Installation. Es werden keine persistenten Audioaufnahmen oder Cloudkonten angelegt.

## Quelle und Rebuild

Das separate `Stromfinal-0.2-DEV-Source.zip` enthält sämtliche Projektdateien und den vollständigen gepinnten JUCE-Quellbaum. Buildbefehle in `README.md`. Schriftdatei, Fontlizenz, Original-Logo, Lucide-Hinweise und JUCE-Lizenzen gehören bei Weitergabe zusammen mit der Software in die Distribution. Beide Downloadpakete tragen SHA256-Prüfsummen.

## Wechsel von 0.1 DEV

Vor dem Austausch den bisherigen Stromfinal-VST3-Ordner und das DAW-Projekt sichern. Plugin- und Parameter-IDs bleiben gleich. 0.1-Kalibrierungen sind nicht kompatibel mit der neuen Detektor-/EQ-Architektur: **RELEARN MIX** fordert ausdrücklich eine neue Analyse an. Reglerwerte und Fenstergröße werden übernommen. Alte Projekte für einen Vergleich mit der gesicherten 0.1-Version separat öffnen. Das veröffentlichte Stromclip v1.0 und dessen Binärdateien werden nicht geändert.
