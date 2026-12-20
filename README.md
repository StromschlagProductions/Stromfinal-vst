# Stromfinal 1.0

**Zero Latency Mix Finalizer · Stromschlag Audio · LIVE SERIES**

Automatischer Live-Finalizer mit materialabhängiger EQ-Anpassung und unabhängig dosierbarer Buskompression. **0 Samples tatsächliche und gemeldete zusätzliche Transportlatenz.** Die abgenommene Audioverarbeitung aus `dev/0.4` / `444a5be02bd1daa2bd1d7309e4a6ed44791323c0` wird für dieses offizielle Release unverändert übernommen.

![Stromfinal v1.0 – tatsächlicher nativer Windows-Editor](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-100.png)

## Offizielle Downloads

- [Stromfinal 1.0 Release](https://github.com/StromschlagProductions/Stromfinal-vst/releases/tag/v1.0)
- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-Windows-x64-VST3.zip)
- [Vollständiger Quellcode einschließlich JUCE und Lizenzen](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-Source.zip)
- [SHA256-Prüfsummen](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/SHA256SUMS.txt)
- [Tatsächliches Release-Testprotokoll](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-Testprotokoll.md) · [Build-/Kompatibilitätsnachweis](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-BUILDINFO.json)

Maßgeblich ist der unveränderliche Tag **v1.0** am geprüften Produkt-Commit. Öffentliche Version **1.0**, technische Version **1.0.0**, GUI-Fußzeile **LIVE SERIES · v1.0 · VST3**. Produkt-/Bundle-Name **Stromfinal / Stromfinal.vst3**. Frühere DEV-Branches, Downloads und Nachweise bleiben erhalten; sie werden nicht überschrieben.

## Bedienung

**ENHANCE** dosiert den materialabhängigen EQ, **DYNAMICS** den unabhängigen British-Glue-Buskompressor und **OUTPUT** die manuelle Ausgangsverstärkung. Signalweg: Eingang → EQ → Buskompression → OUTPUT. Jeweils 0 % umgeht das betreffende Modul exakt; OUTPUT 0 dB ist neutral. Der deutlich sichtbare BYPASS umgeht auch OUTPUT. Gleiche Lautheit für Vergleiche einstellen. Kein Limiter und keine absichtliche Sättigung.

Ohne gespeichertes Profil arbeitet zunächst der Werkkompressor, während einmalig AUTO ANALYSING beginnt. Bei ausreichenden stabilen Daten wird ab acht Sekunden ein festes Startprofil übernommen. **LEARN MIX** beginnt eine neue Analyse; **FINISH** ist ab drei Sekunden Nutzsignal möglich. Abschluss automatisch bei stabilen Daten ab acht Sekunden, sonst spätestens nach 30 Sekunden gültigem Material oder 60 Sekunden Gesamtzeit. Eine repräsentative Lernpassage verbessert die Anpassung; spätere unbekannte Instrumentierung lässt sich nicht vorhersagen.

Die goldene Kurve zeigt den tatsächlich dosierten EQ. DYNAMICS steuert ausschließlich Kompression und die feste kalibrierte Makeup-Kurve; keine AGC oder dauerhaft nachgeführte Schwelle. Headroom und Ausgangsspitzen beachten.

Originales Herstellerlogo, eingebettetes **Selawik Bold**, bestehende LIVE-SERIES-Palette und sichtbarer Bypass-Zustand bleiben erhalten. Rechts unten proportional von **75–200 %** skalieren. Fenstergröße wird im Hostprojekt gespeichert und beim Öffnen an die verfügbare Arbeitsfläche angepasst.

## Installation und Upgrade

1. DAW schließen, Projektkopie und bisherigen vollständigen **Stromfinal.vst3**-Ordner sichern.
2. Windows-ZIP entpacken und den gesamten neuen **Stromfinal.vst3**-Ordner nach `C:\Program Files\Common Files\VST3\` kopieren. Keine interne DLL einzeln kopieren und keine umbenannte Zweitkopie mit derselben Plugin-ID parallel installieren.
3. Host neu starten beziehungsweise Plugins neu einlesen. Hersteller: **Stromschlag Audio**, Produkt: **Stromfinal**. Fußzeile **v1.0** prüfen.
4. [Upgrade-Hinweise und bestehende Migrationen](docs/UPGRADE.md) beachten.

[Installation](docs/INSTALLATION.md) · [Technik](docs/TECHNIK.md) · [Testprotokoll](docs/TESTPROTOKOLL.md).

## Native Editor-Aufnahmen

[75 %](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-75.png) · [100 %](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-100.png) · [125 %](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-125.png) · [150 %](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-150.png) · [200 %](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-200.png) · [100 % bei 2× Pixeldichte](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-100-HiDPI.png).

Die Bilder werden aus dem tatsächlichen Release-Editor mit den vorhandenen dokumentierten Testsignalen erzeugt, ohne Bildretusche. Keine zusätzliche Studio-One-Sitzung wird behauptet. Die praktische Hörabnahme des Entwicklungsstands hat der Auftraggeber bestätigt.

## Bauen und prüfen

CMake ≥3.22, C++17; Windows: Visual Studio x64 mit C++ Desktop-Workload.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure -V
```

Das vollständige Source-ZIP enthält das passende JUCE 8.0.9 unter `third_party/JUCE` einschließlich erforderlicher Lizenztexte. Im Git-Checkout lädt CMake den festen SHA256-geprüften JUCE-Commit. Portable Tests: `-DAUDIO_DSP_ONLY=ON`. Linux-Abhängigkeiten und vorhandene Sanitizer-/GUI-/VST3-Prüfungen stehen im Workflow. Windows und Linux müssen pluginval **Strictness 8** vollständig bestehen. Vorhandene fachliche Prüfungen bleiben aktiv; neue Paket-Gates prüfen den unveränderten Audiostand, die alten IDs/CIDs und die Übereinstimmung von Source und Windows-Modul.

Keine Homepage-Bundle-Mitgliedschaft: LIVE SERIES bleibt von den acht Hörspiel-Plugins getrennt. AGPL-3.0; [Lizenz- und Herkunftshinweise](THIRD_PARTY.md).
