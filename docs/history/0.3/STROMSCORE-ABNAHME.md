# STROMSCORE · offene praktische Abnahme

Die konkret beanstandete Musik liegt nicht vor. Die folgenden Dateien werden benötigt:

- Unbearbeitete Stereo-WAV/FLAC unmittelbar vor Stromfinal, gleiche tatsächliche Sample Rate und gleicher Eingangspegel wie beim Test, möglichst 60–90 Sekunden mit ruhigen und dichten Stellen, Streichern, Holzbläsern und tiefen Instrumenten.
- Die tatsächlich für LEARN MIX abgespielte Passage bzw. deren Zeitbereich.
- Das damalige 0.2-VST3-Preset oder exportierter Prozessorzustand sowie ENHANCE/WARMTH/OUTPUT/BYPASS-Werte. Versions-/Dateiprüfung hilft, doppelte Installationen und alte Host-Caches auszuschließen.

Generische Aufnahmen ersetzen diese Daten nicht. Bis dahin bleibt die Ursache der konkreten subjektiven Verschlechterung und der als unhörbar beschriebenen WARMTH offen.

## Lokale, reproduzierbare Vorbereitung

Vollständiges Quellpaket entpacken; CMake/C++17 und ffmpeg, Python NumPy/SciPy/SoundFile/pyloudnorm bereitstellen. StageAudit ist ein Offline-Werkzeug und gehört nicht zur Plugin-Oberfläche.

```sh
cmake -S . -B tools-build -DAUDIO_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build tools-build --config Release --parallel 2
python tools/stromscore_compare.py --input stromscore-dry.wav --learn stromscore-learn.wav --state02 Stromfinal-0.2.vstpreset --audit tools-build/StageAudit --out work/stromscore-vergleich
```

Windows: `tools-build/Release/StageAudit.exe` als `--audit` verwenden. `--learn` und `--state02` sind optional; ohne Zustand wird 0.2 neu gelernt, was eine andere damalige Kalibrierung **nicht** exakt reproduziert. Das Werkzeug erkennt XML bzw. VST3-Presets mit enthaltenem STROMFINAL_STATE; proprietäre DAW-Container zuerst als VST3-Preset exportieren. Gleiche native Sample Rate für Musik und Lernpassage, kein Resampling. Keine automatische Eingangsskalierung.

Ergebnis: komplette native-rate PCM24-WAVs mit jeweils einem dokumentierten konstanten LUFS-Abgleich, getrennte 0.2-Stufen und 0.3-Makros, zusätzliche exakte gespeicherte 0.2-Makro-/Output-/Bypass-Wiedergabe und Output-only-Kontrolle. SHA256, Dateigains und Messwerte im lokalen Manifest. Ein lokales `.gitignore` schützt das Ausgabeverzeichnis; die Werkzeuge laden nichts hoch.

## Hörprüfung

1. Gleiche Stelle und gleiche Lautheit vergleichen; zunächst WARMTH 0 %, ENHANCE 0/25/50/75/100 %.
2. Körper, Mitten, natürliche Präsenz, Tiefe, Transienten und musikalische Dynamik getrennt bewerten. „Unbearbeitet bevorzugt“ und „kein Unterschied / kein Nutzen“ sind gültige Ergebnisse.
3. WARMTH separat bei ENHANCE 0 % prüfen. Farbe nicht mit Qualität verwechseln; auf Rauigkeit, zusätzliche Schärfe und Mono-/Raumänderung achten.
4. 0.2-EQ, Clarity, Polish, Glue, WARMTH und vollständigen Pfad einzeln gegen dieselbe Referenz prüfen. Output-only darf nach festem Lautheitsabgleich keinen Klangvorteil vortäuschen.
5. Einmal komplette Musik, einmal die ursprüngliche dichte Passage lernen. Unterschiedliche Ergebnisse protokollieren; natürliche Instrumentierung nicht als Defekt bewerten.
6. Bei jeder Passage festhalten: bevorzugt unbearbeitet / 0.2-Stufe / 0.3 / keine Präferenz; konkrete unerwünschte Veränderung und Zeitposition. Keine automatische Abnahme aus technischen Messungen ableiten.

Nach dieser DEV-Auslieferung bleibt die Entwicklung bis zur tatsächlichen Rückmeldung gestoppt.
