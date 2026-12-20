# Stromfinal v0.4 DEV

Latenzfreier Live-Finalizer · Stromschlag Audio · LIVE SERIES

**ENHANCE = materialabhängiger EQ. DYNAMICS = unabhängiger British-Glue-Kompressor. OUTPUT = manuelle Verstärkung.** Eingang → EQ → Buskompression → OUTPUT. Keine absichtliche Sättigung oder Obertonerzeugung. Klangliche Verbesserung bleibt bis zur konkreten STROMSCORE-Hörabnahme offen; hier ist kein direkter Abhörweg verfügbar.

## DEV-Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.4/downloads/Stromfinal-0.4-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode mit JUCE und Lizenzen](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.4/downloads/Stromfinal-0.4-DEV-Source.zip)
- [Lautheitsangepasste Hörvergleiche](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.4/downloads/Stromfinal-0.4-DEV-Hoervergleiche.zip)
- [Kontrollvergleiche mit bekannten EQ-Veränderungen](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.4/downloads/Stromfinal-0.4-DEV-Kontrollvergleich.zip)
- [SHA256-Prüfsummen](downloads/SHA256SUMS-0.4.txt), [quantitativer Messbericht](docs/ERGEBNISSE-0.4.md)
- [Technik](docs/TECHNIK.md), [Migration](docs/MIGRATION.md), [Messungen und Tests](docs/TESTPROTOKOLL.md)

## Bedienung

Drei große Regler: ENHANCE, DYNAMICS und OUTPUT. Jeweils 0 % umgeht das betreffende Modul exakt; OUTPUT 0 dB ist neutral. BYPASS umgeht auch OUTPUT. Gleiche Lautheit für Vergleiche einstellen. Kein Limiter: Ausgangsspitzen und Headroom beachten.

ENHANCE dosiert ausschließlich sechs breite Minimum-Phase-Filter. Keine pauschale Bass-/Höhenanhebung. Die goldene Kurve zeigt den tatsächlich dosierten EQ. DYNAMICS steuert ausschließlich Kompression und eine feste, kalibrierte Makeup-Kurve; keine AGC oder dauerhaft nachgeführte Schwelle. Anzeige: tatsächliche GR, Input-/Output-Peak dBFS.

Ohne gespeichertes Profil arbeitet zunächst der Werkkompressor; parallel beginnt einmalig AUTO ANALYSING. Mit ausreichenden stabilen Daten wird ab 8 Sekunden ein festes Startprofil übernommen. Der Anfang sollte repräsentativ sein. LEARN MIX startet gezielt eine neue Analyse; FINISH ist ab 3 Sekunden Nutzsignal möglich. Automatisch bei stabilen Daten ab 8 Sekunden, ansonsten spätestens nach 30 Sekunden gültigem Material oder 60 Sekunden Gesamtzeit. Eine einzelne Passage kann unbekannte spätere Instrumentierung nicht vorhersagen. Die gezielt gewählte LEARN-Passage verbessert die Anpassung; keine Profilwahl nötig.

Beim Öffnen alter Zustände: **RELEARN MIX**. DYNAMICS beginnt dabei bei 0 %. Alte WARMTH-Automation bleibt auf einer stillgelegten, wirkungslosen ID und steuert niemals DYNAMICS. Alte ENHANCE-Automation steuert nun den neuen EQ; das verändert die Bedeutung insbesondere gegenüber 0.3. [Details](docs/MIGRATION.md).

## Installation / Rebuild

DAW schließen, bisherigen Stromfinal-VST3-Ordner sichern. Den vollständigen neuen Ordner Stromfinal.vst3 nach `C:\Program Files\Common Files\VST3\` kopieren. Gleiche Plugin-ID: alte/neue Versionen getrennt vergleichen. Erneut lernen. Kein Installer und kein offizielles Release.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure -V
```

Windows: Visual Studio x64/C++17, CMake ≥3.22. Vollständiges JUCE 8.0.9 im Quellpaket. Portable Tests mit `-DAUDIO_DSP_ONLY=ON`; ASan/UBSan mit `-DSTROMFINAL_SANITIZERS=ON`. Linux-Abhängigkeiten und native GUI-Prüfung siehe Workflow. StageAudit ist ein Offline-Prüfwerkzeug und kein zusätzliches Bedienmenü.

## Konkrete STROMSCORE-Abnahme

Die beanstandete STROMSCORE-Aufnahme wurde weiterhin nicht bereitgestellt. Benötigt: unbearbeitete Stereo-WAV/FLAC am tatsächlichen Plugin-Eingang, native Sample Rate und Eingangspegel, möglichst 60–90 Sekunden mit dichten/sparsamen/dynamischen Stellen, dazu die gewählte LEARN-Passage. Öffentliche Aufnahmen ersetzen die konkrete Abnahme nicht. [Privater Vergleich](docs/STROMSCORE-ABNAHME.md).

Keine Homepage-/Bundle-/Stromclip-Änderung. Vorversionen bleiben erhalten. Nach dieser DEV-Auslieferung praktische Rückmeldung abwarten.
