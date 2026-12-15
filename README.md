# Stromfinal v0.3 DEV

Zero Latency Mix Finalizer · Stromschlag Audio · LIVE SERIES

0.3 ist eine Überarbeitung nach nicht bestandener klanglicher Abnahme von 0.2. **Keine klangliche Verbesserung ist vor der praktischen Hörabnahme behauptet.** Die feste spektrale Zielkurve, dynamische Clarity und Harmonic Polish wurden aus dem Produktpfad entfernt. ENHANCE dosiert nun ausschließlich eine zurückhaltende, stereo-gekoppelte Buskompression. WARMTH ist eine separate optionale Färbung mit überprüfbarem Körperband-Arbeitspegel und überwiegend geraden Obertönen. OUTPUT bleibt manuell.

## DEV-Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.3/downloads/Stromfinal-0.3-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.3/downloads/Stromfinal-0.3-DEV-Source.zip)
- [Lautheitsangepasste Hörvergleiche 0.3](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.3/downloads/Stromfinal-0.3-DEV-Hoervergleiche-0.3.zip)
- [Getrennte Stufendiagnose 0.2](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.3/downloads/Stromfinal-0.3-DEV-Stufendiagnose-0.2.zip)
- [Prüfsummen](downloads/SHA256SUMS-0.3.txt), [Untersuchung](docs/UNTERSUCHUNG-0.3.md), [Technik](docs/TECHNIK.md), [Testprotokoll](docs/TESTPROTOKOLL.md)

## Bedienung

Drei Regler und unveränderte Parameter-IDs. **ENHANCE 0 %** ist neutral. Höhere Werte erlauben mehr Kompression, erzwingen aber keine Mindestwirkung; je nach Material kann wenig Aktivität sinnvoll sein. Die tatsächliche Gain Reduction ist auf höchstens 3 dB bei 100 % bzw. 1,5 dB bei 50 % begrenzt. Ruhige Stellen bleiben weitgehend unberührt. Keine automatische EQ-Korrektur oder Obertonanreicherung in ENHANCE.

**WARMTH 0 %** umgeht die Färbung exakt. Höhere Werte verändern Obertöne; Färbung ist kein Beweis einer Qualitätssteigerung. Bei bereits rauem oder räumlich empfindlichem Material kann 0 % die bessere Wahl bleiben. **OUTPUT**: −24…+24 dB, kein Limiter.

**LEARN MIX** kalibriert den festen Kompressorschwellwert und die feste interne Körperbandreferenz. Es beurteilt nicht die musikalische Qualität einer Instrumentierung. Repräsentative leise und dichte Stellen einbeziehen; automatisch 45 Sekunden gültiges Material, maximal 60 Sekunden, FINISH ab 10 Sekunden. Kein permanentes Nachregeln des Hauptsignalpegels. Ungültige/übersteuerte/zu kurze Analysen ersetzen keine gültige Kalibrierung.

0.1-/0.2-Kalibrierungen werden erkannt und mit **RELEARN MIX** verworfen. Reglerwerte und Fenstergröße bleiben erhalten. Architektur/State 3. **BYPASS** umgeht auch OUTPUT. Gleiche Lautheit für Hörvergleiche einstellen.

GUI 660×804, gespeicherte proportionale Skalierung, dunkles British-Glue-Instrument, Input-/Output-Sample-Peak dBFS. Der Graph heißt nun ehrlich INPUT SPECTRUM; die Referenzlinie EQ OFF zeigt keine aktive Tonkorrektur. Produktschrift, Herstellerlogo, Serienfarben und Null-Latenz-Feld bleiben erhalten. Fußzeile **v0.3 DEV**.

## Installation und Rebuild

DAW schließen, bisherigen Stromfinal-VST3-Ordner sichern und den vollständigen neuen Ordner `Stromfinal.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren. Gleiche Plugin-ID: alte/neue Version getrennt vergleichen, nicht gleichzeitig laden. Andere Plugins bleiben unverändert. Kein Installer und kein offizielles Release.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure -V
```

Windows: Visual Studio x64, CMake ≥3.22, C++17. Vollständiges JUCE 8.0.9 im Quellpaket. Linux-Abhängigkeiten und Xvfb/Openbox siehe Workflow. Portable Tests: `-DAUDIO_DSP_ONLY=ON`, ASan/UBSan zusätzlich `-DSTROMFINAL_SANITIZERS=ON`. Die isolierten 0.2-Stufen sind ausschließlich im Offline-Werkzeug StageAudit; der Integritätstest vergleicht dessen vollständigen Pfad samplegenau mit eingefrorenem Originalcode. Keine Diagnose-Regler im ausgelieferten Plugin.

## STROMSCORE-Abnahme

Es fehlt weiterhin die **konkret getestete unbearbeitete STROMSCORE-Stereodatei**, idealerweise 60–90 Sekunden mit denselben dichten und sparsamen Passagen, sowie die damalige 0.2-Kalibrierung / VST3-Preset und Reglerwerte. Generische Aufnahmen ersetzen diesen Vergleich nicht. Die lokalen Vergleichswerkzeuge und das Abnahmeprotokoll bereiten ihn reproduzierbar vor. Benutzermaterial wird durch die Werkzeuge nicht hochgeladen.

Nach DEV-Auslieferung Entwicklungsstopp bis zur praktischen Rückmeldung. 0.1 und 0.2 bleiben erhalten; keine Änderungen an Stromclip, anderen LIVE-SERIES-Plugins, Homepage oder Bundle.
