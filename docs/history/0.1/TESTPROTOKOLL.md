# Testprotokoll · Stromfinal 0.1 DEV

Stand: 13.12.2026. Nur tatsächlich ausgeführte automatisierte Prüfungen und synthetische Messungen. Keine subjektive Studio-/Hörabnahme.

Die DSP-Messdatensätze und Diagramme wurden auf dem lokalen Linux-System erzeugt. Die native Windows-Validierung und ihre tatsächlichen GUI-Screenshots stammen aus dem dokumentierten Windows-CI-Job.

## Prüfumfang

Die portable DSP-Suite umfasst 2.247.073 Einzelprüfungen: Float32/64, Mono/Stereo, 32/44,1/48/88,2/96/192 kHz, Blockgrößen 1/7/64/512/1024, exakter neutraler Durchgang, Bypass, erster Impulssample, Frequenzgänge, Filterstabilität, Kompressorkennlinie/Knee, Attack/Release, Gegenphasensymmetrie, Parametersmoothing, Stille und NaN/Inf-Erholung. Mit instrumentiertem `operator new` wurden während der DSP-Callbacks keine Allokationen beobachtet.

LEARN-Tests prüfen 30 Sekunden tatsächlich gerendertes synthetisches Material mit ruhigen, mittleren und lauten Abschnitten, außerdem kurze, stille, übersteuerte, abgebrochene und zurückgesetzte Durchläufe. Ein Sample-für-Sample-Render und ein 512er-Render liefern dasselbe Signal. Die Prozessor-Suite testet gemeldete Host-Latenz, VST-Parameter, Mono-/Stereo-Layouts, vollständigen Bypass, Projektzustand, kalibrierte Merkmale, Größen-Recall und die tatsächlichen GUI-Caption-Geometrien.

Für ASan/UBSan werden sowohl der vollständige portable DSP-Test als auch die eigenen Prozessor-/Editor-Quelldateien geprüft. Im separaten `ProcessorSanitizers`-Target ist der unveränderte JUCE-Framework-Code selbst nicht vollständig instrumentiert; die Grenze wird ausdrücklich festgehalten.

## Ergebnisse

Lokaler nativer Linux-Release-Build und DSP-/Prozessor-/GUI-Tests bestanden. Der zusätzliche native Prozessor-/Editor-ASan/UBSan-Test bestand ohne gemeldeten Fehler. pluginval 1.0.4 Strictness 8 unter Linux wurde mit Exitcode 0 und `SUCCESS` abgeschlossen. Der abschließende native CI-Durchlauf [49156562084](https://github.com/StromschlagProductions/Stromfinal-vst/actions/runs/49156562084) ist für **Windows, Linux und Sanitizer vollständig erfolgreich**. Auslieferungs-Codecommit: `40e84128d05969d021064bd9a86d4d4da755ca2f`. Beide Plattformen bestehen pluginval Strictness 8 mit `SUCCESS`; unter Linux bestehen zusätzlich die eigenen Prozessor-/Editor-ASan/UBSan-Prüfungen. Rohprotokolle unter `validation/`, Buildherkunft unter `BUILDINFO.json`.

Ein früher Linux-CI-Durchlauf deckte eine Rundungsabweichung beim JUCE-Parameter-Normalisieren mit FMA auf. Entsprechend Stromclip v1.0 verhindert `-ffp-contract=off` beziehungsweise `/fp:precise` eine Veränderung der exakt neutralen Reglerstellung. Ein früher Paketlauf deckte die von JUCE ausgegebenen nachgestellten JSON-Kommas in `moduleinfo.json` auf; der Paketparser unterstützt diese dokumentierte Ausgabe. Frühere Fehlversuche werden nicht als erfolgreiche finale Prüfungen gewertet.

## Latenznachweis

- `getLatencySamples()` liefert in den Prozessorprüfungen bei allen geprüften Raten/Blockgrößen **0**.
- Impulsantwort neutral: erster Ausgang bei Index **0**, maximaler Neutralfehler **0**.
- Impulsantwort aktiv: erster Ausgang ebenfalls bei Index **0**.
- Kein zusätzlicher Transportpuffer, kein Lookahead, kein FFT-Resyntheseweg. Kausale EQ-Phase bleibt frequenzabhängig.

Rohdaten: `messungen/latency.csv`; Diagramm: `messungen/latency.png`/`.svg`.

## Quantitative DSP-Eigenschaften

Die eigenen `tools/measure.cpp` und `tools/analyse_measurements.py` erzeugen Rohdaten, Auswertung und Diagramme reproduzierbar. Messungen sind keine musikalische Qualitätsbewertung.

| Prüfung | Beobachtung |
|---|---|
| Statische Glue-Kennlinie | Unter −21 dBFS keine GR, Knee von −21 bis −15 dBFS bei Threshold −18; darüber Ratio 2:1. Gemessene 1-kHz-Kennlinie ist als separate Kurve enthalten. |
| Zeitverhalten, 1-kHz-Burst Peak 0,65 | Nach 100-ms-Burst: ca. 5,51 dB GR; Halbierung nach ca. 90 ms, 10 % Rest nach ca. 280 ms. Nach 1,5-s-Burst: ca. 5,67 dB; Halbierung nach ca. 520 ms, 10 % Rest nach ca. 920 ms. Zeiten sind aus 5-ms-Messpunkten abgelesen. |
| Sidechain bei gleichem Peak 0,65 | 20 Hz: 0 dB GR; 40 Hz: ca. 0,40 dB; 80 Hz: ca. 4,60 dB; 1 kHz: ca. 5,67 dB. Bassempfindlichkeit wird konservativ reduziert. |
| Stereo-Link | Identische gemeinsame Gain-Steuerung; gegenphasige Testkanäle behalten die Symmetrie bis 1e−12. Keine Seitenerweiterung. |
| Tonal-Grenzen | Jede statische Bell maximal −1,5 dB. Die kombinierte Kurve inklusive überlappender Filterflanken ist vollständig dokumentiert; keine automatischen Anhebungen. |
| Frequenzgang | Gemessener SVF-Sinus-Frequenzgang stimmt innerhalb 0,035 dB mit dem analytischen bilinearen Filtermodell überein. |
| Wärme, 100 %; 100-Hz-Sinus Peak 0,9 | THD ca. −48,31 dB, also ca. 0,38 %; bewusst zurückhaltende harmonische Körperfärbung. |
| Wärme, 100 %; 1-kHz-Sinus Peak 0,9 | THD ca. −106,3 dB; der stark bandbegrenzte Charakter ist messbar. |
| Zweiton ca. 900/1100 Hz, Peak gesamt 0,9 | Intermodulations-/Restanteile ca. −97,3 dB relativ zu den beiden Grundtönen. |
| Aliasing-Indikator bei 44,1/48 kHz | In den kohärenten Tests mit ca. 100/1000/5000/10000/15000/19000 Hz liegen nicht durch Grundton und legale Harmonische erklärte Bins unter der konservativen Auswertungsgrenze −140 dBFS. Keine allgemeine Garantie für beliebige Pegel/Signale; kein freigegebener Höhen-Exciter. |
| CPU-Kurzbenchmark | Lokaler Linux-48-kHz-Stereo-Render mit 512 Samples: ungefähr 0,9 % eines Kerns einschließlich Testsignalerzeugung. Maschinen-/Build-abhängige Einzelmessung, keine Studio-One-CPU-Garantie. |

`messungen/summary.json` enthält die numerischen Ergebnisse. Werte weit unter −140 dBFS werden als numerischer Messboden behandelt und nicht als reale 200-dB-Unterdrückung ausgegeben. Alle Sinusmessungen verwenden 65.536 kohärente Samples nach gleich langem Einschwingen, ohne Fensterung. Die `.f64`-Dateien enthalten ausschließlich synthetische Messsignale.

## GUI-Nachweise

Echte JUCE-Editorbilder bei 495×645, 660×860, 825×1075, 990×1290 und 1320×1720 sowie ein 2×-HiDPI-Render. Kein Web-Mockup. Das sichtbare Spektrum und die GR stammen aus einem dokumentierten synthetischen Eingang mit 110/331/1900 Hz. Bildquelle steht in `screenshots.json`. Layoutprüfungen verwenden dieselben Caption-Rechtecke und tatsächlichen Fontmaße wie das Rendering. Produkttitel verwendet die unveränderte eingebettete Selawik Bold aus Stromclip v1.0.

## Grenzen und praktische Abnahme

- Keine Sitzung in Studio One Pro 8 durchgeführt. Die abschließende musikalische Abnahme mit den tatsächlichen STROMSCORE-/Spitfire-Instrumenten bleibt beim Auftraggeber.
- Kein rechtmäßig bereitgestelltes reales Musikmaterial und keine kommerziellen Referenzplugins verfügbar; keine erfundenen Hörvergleiche.
- Tonale Zielhülle heuristisch, sechs breite Analysebänder; keine statistisch belegte universelle Orchesterreferenz und keine beliebige schmale Resonanzentfernung.
- Höhen-Exciter deaktiviert, keine automatische Stereokorrektur und keine behauptete Direktschall-/Raumtrennung.
- Vollständiger neutraler Bypass statt automatischer Lautheitsnachführung. Für subjektive Vergleiche manuell pegelgleichen.
- Kein Clipper, Limiter oder garantierter Ausgangs-Ceiling. Keine True-Peak-Garantie. Separate Spitzenbegrenzung bei Bedarf durch Stromclip.
- Kein offizieller Release, keine Homepage-/Bundle-/Bestandsprojektänderung, keine Plugin-Installation. Nach DEV-Auslieferung Entwicklungsstopp bis zur praktischen Abnahme.
