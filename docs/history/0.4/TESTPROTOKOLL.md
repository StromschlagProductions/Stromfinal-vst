# v0.4 DEV · Prüfbericht

Die technische Prüfung und der Nachweis einer Signalveränderung belegen keine musikalische Verbesserung. Direkter Abhörweg ist hier nicht verfügbar. Die konkrete STROMSCORE-Abnahme bleibt offen.

Das Prüfprogramm umfasst:

- Exakte neutrale Module und globalen Bypass, Float/Double, Mono/Stereo, sechs Sample Rates und mehrere Blockgrößen, Sample-0-Impuls, keine Audio-Callback-Allokationen, Blockpartitionen, Stille und ungültige Samples.
- Echte gemessene IIR-Frequenzgänge gegen Anzeigeformeln; Spektral-Tilt ohne Korrektur, positive/negative künstlich bekannte Kontraste, widersprüchliche Instrumentierung und schmalbandige Quellen.
- Unabhängigkeit von EQ und GR: ENHANCE allein erzeugt keine Kompression; DYNAMICS allein keine EQ-Kurve; gleiche GR mit und ohne EQ; beide Nullstellungen auch nach aktivem Filterzustand exakt neutral.
- Kompressorkennlinie, Attack/Auto Release, Lernpegel −35/−25/−18/−12 dBFS RMS, mehrere Makrostellungen, getrennte Lautheit und Ausgangsspitzen.
- Tatsächliche alte 0.1/0.2/0.3-Zustände, Schema 4, eigene DYNAMICS-ID, wirkungslose alte WARMTH-Ereignisse, Startprofil ohne LEARN-Bedienung.
- Native VST3-Verarbeitung und reale Editor-Eingaben im unabhängigen Host, GUI-Skalierung und Recall, ASan/UBSan, pluginval Strictness 8 unter Windows und Linux.
- Öffentliche lizenzierte Orchesteraufnahmen, tatsächliche EQ-Kurven und Kompressor-Zeitverläufe, feste Offline-LUFS-Angleichung mit erneuter PCM24-Leseprüfung.

Die abschließenden Buildprotokolle, Messergebnisse und Archivprüfungen werden mit der DEV-Auslieferung ergänzt. Historische Berichte liegen unter history/; deren Ergebnisse gehören ausdrücklich zu früheren Versionen.

## Lokaler Endlauf

Alle 7/7 nativen Tests erfolgreich: DSP, Effects, LegacyIntegrity, Processor, VST3Native, VST3Orchestra, ProcessorSanitizers. Tatsächlicher VST3-Host mit realen OS-LEARN-Eingaben, allen Makrostellungen, vier kontrollierten Eingangspegeln und den nicht übersteuernden realen Musikpegeln. Die neutralen EQ-Ergebnisse des schmalbandigen synthetischen Signals werden korrekt unterhalb des Float-Rundungsbodens verglichen; daraus wird kein Mindest-Effekt abgeleitet.

Das lokale Vergleichswerkzeug wurde mit der rechtmäßig lizenzierten Beethoven-Fixture und einer separaten dichten Lernpassage durchlaufen: 13 vollständige native-rate PCM24-WAVs, feste LUFS-Dateigains, SHA256 und erneute Leseprüfung. Dies war kein Test mit konkreter STROMSCORE-Musik. Die persönlichen Ausgabewege bleiben außerhalb des Repositories.

Die öffentlichen Vergleichspakete enthalten 67 PCM24-FLACs: 39 Hauptvergleiche und 28 Kontrollvarianten einschließlich jeweiliger Originalaufnahme vor der bekannten EQ-Veränderung. Jede FLAC-Prüfsumme und beide ZIP-CRCs sind geprüft. Drei echte Aufnahmegruppen; keine erfundene subjektive Hörprüfung.

## Abschließende CI- und Paketprüfung

[Workflow 50591144928](https://github.com/StromschlagProductions/Stromfinal-vst/actions/runs/50591144928), Build-Commit **93b4f2f61bb4a3870c1efd09f7281a629dd76d78**: alle Jobs erfolgreich.

| Prüfung | Ergebnis |
|---|---|
| Windows x64 native CTest | 6/6 erfolgreich |
| Linux native CTest | 7/7, inklusive ProcessorSanitizers |
| ASan/UBSan | 3/3 portable Tests erfolgreich |
| pluginval 1.0.4, Strictness 8 | Windows und Linux SUCCESS |
| Vorversion | erhaltener Windows-VST3 0.2 im unabhängigen Host erneut erfolgreich geprüft |
| DSP | 2.247.080 Einzelprüfungen |
| Effektfunktion / Unabhängigkeit | 51.133 Einzelprüfungen, einschließlich bekannter breiter EQ-Veränderung echten Orchestermaterials |
| Historische Stufentrennung | 1.383.424 Einzelprüfungen |
| Prozessor / GUI / Migration | 13.040 Einzelprüfungen je nativem Lauf |
| Aktuelle echte Zustände | je 6 Windows-/Linux-Zustände: Schema/Architektur 4, alle fünf IDs und gültiges Lernen |
| Transportlatenz | 0 Samples Hostmeldung; Impulsantwort beginnt bei Sample 0, auch mit aktivem EQ und DYNAMICS |
| Vollständiges Quellarchiv | separat entpackt, unabhängig konfiguriert und gebaut, 3/3 portable Tests erfolgreich |
| Windows-Paket | AMD64-PE; keine zusätzliche externe MSVC-Laufzeit-DLL erforderlich |
| Quellen und Ressourcen | zum nativen Build passende C++-/CMake-/VERSION-Dateien; komplette 4.258 gepinnte JUCE-Dateien; eingebettete Originalschrift und Logo |
| Identität und Bestand | stabile VST3-Klassen-IDs; alle früheren DEV-Archive unverändert |
| Persönliche Abnahme | STROMSCORE-Material fehlt; kein subjektives Qualitätsurteil |

Die Screenshots stammen aus dem echten nativen Windows-Editor. Konstante Dateigains und SHA256 in den Audioarchiven; Laufzeit- und Rohmessdaten zusätzlich in messungen/. Vollständige Joblogs und native Einzelprotokolle unter validation/.

Diagnose-/Exportskripte und Berichte werden nach dem nativen Build konsolidiert. Das native VST3-Bundle wird dabei bytegenau erhalten; aktuelle Quell-/Skriptzuordnung in BUILDINFO.json. Die äußeren ZIP-Prüfsummen stehen separat in downloads/SHA256SUMS-0.4.txt, damit kein selbstreferenzieller Archivhash entsteht. Danach Entwicklungsstopp bis zur praktischen Rückmeldung; kein offizielles Release.
