# Praktische Abnahme · privat vorbereiten

Die konkret beanstandete STROMSCORE-Musik fehlt weiterhin. Benötigt: unbearbeitete Stereo-WAV/FLAC am tatsächlichen Stromfinal-Eingang, unveränderte native Sample Rate und Eingangspegel, möglichst 60–90 s mit dichten/sparsamen/leisen/dynamischen Stellen, dazu die tatsächlich gewählte LEARN-Passage. Generische Aufnahmen ersetzen diese praktische Abnahme nicht. Hier steht kein direkter Abhörweg zur Verfügung; es werden keine eigenen musikalischen Hörurteile erfunden.

Das mitgelieferte Vergleichswerkzeug arbeitet ausschließlich mit lokalen Dateien und lädt nichts hoch. Ein separates privates Verzeichnis verwenden. FFmpeg, Python NumPy/SciPy/SoundFile/pyloudnorm und das gebaute StageAudit-Werkzeug bereitstellen:

```sh
cmake -S . -B tools-build -DAUDIO_DSP_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build tools-build --config Release --parallel 2
python tools/compare_finalizer.py --input stromscore-dry.wav --learn stromscore-learn.wav --audit tools-build/StageAudit --out ../private-stromscore-04
```

Windows: tools-build/Release/StageAudit.exe verwenden. `--learn` ist optional; ohne Angabe wird die ganze Datei bis zur maximalen Analysedauer gelernt. Das lokale Werkzeug verwendet bewusst die komplette ausgewählte Lernpassage, während das Plugin bei stabilen Daten früher fertig werden kann. Beide verwenden dieselbe Merkmals-/Zielberechnung. Keine Eingangsskalierung und kein Resampling. Eingang und Lernpassage müssen dieselbe Sample Rate besitzen.

Erzeugt werden Original, nur ENHANCE, nur DYNAMICS und beide gemeinsam bei 0/25/50/75/100 %, mit kompletter nativer Dauer als PCM24-WAV, einem konstanten Dateigain pro Variante, gemeinsamem LUFS-Ziel und Offline-4x-Spitzenreserve. Zeitliche GR, tatsächliche EQ-Frequenzgänge, Rohpegel, Dateigains und SHA256 bleiben nachvollziehbar. Kein abschnittsweises Normalisieren. `.gitignore` im Ausgabeordner verhindert versehentliches Einchecken der Daten.

Für die Hörabnahme dieselben Stellen bei gleicher Lautheit vergleichen: Körper/Bass, Verdeckung, natürliche Präsenz, Schärfe, Tiefe, Transienten und Phrasendynamik. ENHANCE zunächst mit DYNAMICS 0, anschließend DYNAMICS mit ENHANCE 0 prüfen. Unbearbeitet bevorzugt, keine Präferenz und kein Nutzen sind ausdrücklich gültige Ergebnisse. Hohe Kompression ist kein Qualitätsbeweis. Ausgangsspitzen separat kontrollieren; das Plugin hat keinen Limiter.

Nach DEV-Auslieferung weitere Entwicklung erst nach praktischer Rückmeldung.
