# Stromfinal v0.2 DEV

**Zero Latency Mix Finalizer · Stromschlag Audio · LIVE SERIES**

Grundlegend überarbeitete Klangbearbeitung für Mono- und Stereo-Musikbusse: adaptive Tonkorrektur mit Anhebungen und Absenkungen, pegelkalibrierter British Glue, bandbegrenzte Obertonanreicherung und eigenständige WARMTH. Drei große Regler, 0 Samples Transportlatenz. Die musikalische Abnahme erfolgt durch den Auftraggeber in Studio One Pro 8 mit STROMSCORE. **Keine offizielle Veröffentlichung; Entwicklungsstopp nach dieser DEV-Auslieferung bis zur praktischen Rückmeldung.**

## DEV-Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.2/downloads/Stromfinal-0.2-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode einschließlich JUCE](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.2/downloads/Stromfinal-0.2-DEV-Source.zip)
- [Orchester-Audiovergleiche, Originalpegel und lautheitsangepasst](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.2/downloads/Stromfinal-0.2-DEV-Audio-Vergleiche.zip)
- [SHA256](downloads/SHA256SUMS-0.2.txt) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Änderungsbericht](docs/AENDERUNGEN-0.2.md) · [Installation](docs/INSTALLATION.md)

[0.1 DEV bleibt unverändert verfügbar](https://github.com/StromschlagProductions/Stromfinal-vst/tree/dev/0.1). 0.2 verwendet dieselben Plugin- und Parameter-IDs. Bei Installation daher ausschließlich Stromfinal sichern und austauschen; beide Versionen lassen sich mit diesen IDs nicht verlässlich gleichzeitig im selben Host laden. Stromclip und alle anderen LIVE-SERIES-Produkte bleiben unverändert.

![Stromfinal v0.2 DEV, tatsächlicher Editor](docs/Stromfinal-0.2-DEV-100.png)

## Bedienung

- **ENHANCE 0–100 %**, Standard 50 %: sechs breite Minimum-Phase-Filter einschließlich Low-/High-Shelf, langsame Clarity-Kontrolle, dezentes Harmonic Polish und stereo-gekoppelter VCA-Buskompressor. 0 % deaktiviert diese Bearbeitung vollständig. 100 % erlaubt eine ausgeprägte Klangänderung und stärkere Kompression.
- **WARMTH 0–100 %**, Standard 20 %: unabhängig dosierbare, pegelkalibrierte Sättigung für Körper und Wärme. 0 % ist neutral. Kein künstliches Rauschen, Brummen oder Übersprechen.
- **OUTPUT −24…+24 dB**, Standard 0 dB: manuelle Ausgangsverstärkung. Kein Limiter. Die Sample-Peak-Warnung hält drei Sekunden.
- **LEARN MIX**: repräsentative ruhige, mittlere und dichte Passagen abspielen. Automatischer Abschluss nach 45 Sekunden gültigem Signal, maximal 60 Sekunden Analysezeit. **FINISH** erlaubt einen früheren Abschluss ab 10 Sekunden Nutzsignal. Nicht nur eine kurze ruhige Einleitung lernen lassen.
- **CANCEL** bricht ab; **RESET** setzt nur die Kalibrierung zurück. Misslungene, übersteuerte oder zu kurze Analysen ersetzen keine gültige Kalibrierung. Nach erfolgreicher Kalibrierung bleiben Threshold und Sättigungsreferenz fest: keine dauernde Lautheitsnormalisierung innerhalb der Musik.
- **RELEARN MIX** erscheint nach Laden alter 0.1-Kalibrierungen. Regler und Fenstergröße bleiben erhalten; die neue Engine verwendet bis zum erneuten Lernen ihre Werkseinstellung.
- **BYPASS** umgeht einschließlich OUTPUT die gesamte Bearbeitung. Für eigene Hörvergleiche Lautheit abgleichen. Die beigefügten Vergleichsdateien enthalten bereits separat gekennzeichnete feste LUFS-Anpassungen.

Auch ohne LEARN MIX ist eine Grundcharakteristik vorhanden. Bei großen Unterschieden im Eingangspegel erneut lernen; das Plugin enthält keinen Input-Gain-Regler. Fenstergröße und Kalibrierung werden im DAW-Projekt gespeichert. Resize regulär 75–200 %, auf kleineren Bildschirmen zusätzlich eingepasst. Produktschrift Selawik Bold und LIVE-SERIES-Referenz entsprechen unverändert Stromclip v1.0; die Fußzeile zeigt **v0.2 DEV**.

## Anzeigen

Das Diagramm zeigt 32 kausale Analysebänder und die tatsächlich angewandte kombinierte EQ-Kurve. Es ist kein linearphasiges FFT-Resynthesesystem. Die kompakte dunkelblaue British-Glue-Anzeige zeigt tatsächliche Kompressoraktivität: 0 dB links, 20 dB rechts, exakter Zahlenwert daneben. Eingang und Ausgang zeigen **digitale Sample Peaks in dBFS**, keine True Peaks.

## Rebuild und Prüfungen

CMake ≥3.22, C++17, unter Windows Visual Studio 2022 x64. JUCE 8.0.9 wird per geprüftem Archiv geladen; das vollständige Quellpaket enthält diesen Stand unter `third_party/JUCE`.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure -V
```

Linux: `-A x64` weglassen, `-DCMAKE_BUILD_TYPE=Release` ergänzen, Abhängigkeiten siehe `.github/workflows/dev.yml`. Die VST3-Integrationstests benötigen einen sichtbaren oder virtuellen Desktop mit XTest und Fenstermanager; CI verwendet Xvfb/Openbox. Ausgabe: `build/Stromfinal_artefacts/Release/VST3/Stromfinal.vst3`. Keine automatische Plugin-Installation.

Portable DSP- und Wirksamkeitstests: `-DAUDIO_DSP_ONLY=ON`; ASan/UBSan zusätzlich `-DSTROMFINAL_SANITIZERS=ON`. Vollständige Prozessor-/GUI-Sanitizer unter Linux: `-DSTROMFINAL_PROCESSOR_SANITIZERS=ON`.

```sh
build/Measurements docs/messungen Tests/fixtures/orchestra-reference.f32
python tools/analyse_measurements.py docs/messungen
python tools/audio_examples.py docs/messungen work/audio
```

Die Offline-Auswertung benötigt NumPy/Matplotlib; Audioexport zusätzlich SoundFile, pyloudnorm und ffmpeg. Das Plugin benötigt diese Werkzeuge nicht. Unter Windows liegt das Offline-Messprogramm bei diesem Generator unter `build/Release/Measurements.exe`. Große Rohmessdateien werden reproduzierbar neu erzeugt; CSV, JSON, Abbildungen und das rechtmäßig weitergebbare Audiofixture sind im Quellpaket enthalten. Lizenztrennung: Software AGPL-3.0, Orchesteraufnahme und abgeleitete Audiobeispiele **(O) EFF Open Audio License v1.0** mit vollständiger Attribution, siehe `Tests/fixtures/AUDIO-LICENSE.md`.

Messwerte belegen technische Wirksamkeit, keine subjektive Qualitätsabnahme. Keine exakte SSL-Emulation oder universelle Orchester-Zielkurve behauptet. Details und Grenzen in [TECHNIK](docs/TECHNIK.md) und [STUDIO-ONE-ABNAHME](docs/STUDIO-ONE-ABNAHME.md).
