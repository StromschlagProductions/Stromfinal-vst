# Stromfinal v0.2 DEV · Testprotokoll

Die Ergebnisse belegen technische Funktion und quantitative Bearbeitungsstärke. Es wurden **keine subjektiven Hörtests erfunden**. Die musikalische Freigabe mit Studio One Pro 8 und den tatsächlichen STROMSCORE-Instrumenten bleibt beim Auftraggeber.

## Prüfumfang und Reproduzierbarkeit

`Tests/DSPTests.cpp`: Neutralität, Bypass, tatsächliche Transportlatenz, mehrere Sample Rates/Blockgrößen, Blockpartitionsinvarianz, Filterstabilität, Kompressorkennlinie, Attack/Auto Release, Stereo-Link, Sidechain, Lernfehler/-abbruch/-kalibrierung, Stresswerte und Echtzeit-Benchmark. Über zwei Millionen Einzelprüfungen.

`Tests/EffectTests.cpp`: eigenständige ENHANCE-/WARMTH-Raster 0/25/50/75/100 %, jedes mit identischem synthetischem dynamischem Musikmodell bei −35/−25/−18/−12 dBFS RMS und jeweils neuer Kalibrierung. Referenz- und Alternativ-Makros beim Lernen müssen dieselben Arbeitswerte liefern. Moderate und maximale tatsächliche GR sowie erhebliche **RMS-angepasste** Differenzsignalpegel werden numerisch gefordert. Zusätzlich werkseitige Wirkung ohne LEARN und gemessene positive/negative Shelf-/Bell-Frequenzgänge. Über fünf Millionen Einzelprüfungen. Das synthetische Signal ist ein reproduzierbares mehrstimmiges Diagnosemodell, kein als reale Orchesteraufnahme ausgegebener Synthesizer.

`Tests/ProcessorTests.cpp`: tatsächlicher JUCE-Prozessor mit allen vier unveränderten Parametern, Float/Double, Mono/Stereo, Zustandsabruf, ungültige Daten, gespeicherte Größe, Layout 75–200 %, Bildschirm-Fitting, Selawik-Einbettung, dunkle Instrumentenfarbe, definierte GR-Zeigergeometrie 0/4/8/12/16/20 nach rechts. Tatsächlich angewandte Targetrevision, Threshold und WorkGain werden nach dem Einschwingen aus Engine-Telemetrie gegen gespeicherte Kalibrierung geprüft. Ein **aus dem echten 0.1-VST3 exportiertes XML** testet Migration und RELEARN MIX. Über 13.000 Einzelprüfungen.

`tools/vst_host.cpp`: unabhängiger JUCE-VST3-Host, der nicht mit der Stromfinal-Engine oder dem Prozessor verlinkt ist. Er lädt das gebaute VST3-Bundle, erstellt dessen wirklichen Editor und klickt LEARN MIX/FINISH über XTest bzw. Windows SendInput. Er bestätigt Beginn und Abschluss über nur lesbare Statusdiagnosen im wirklichen Component-State, hält native Mausklicks 80 ms und wiederholt bei fehlender Betriebssystem-Zustellung höchstens einmal. Er liest den wirklichen Component-State, prüft Hostlatenz und Impulsbeginn, automatisiert sämtliche Makrostufen, rendert Audio über den **tatsächlichen VST3-Prozessor** und vergleicht RMS-angepasste Differenzen über die Pegelreihe. Separater Lauf mit realem Orchesterfixture. Die erhaltene 0.1-Windows-Binärdatei wird als eigene Instanz/Prozess erneut geprüft; keine gleichzeitige Ladung inkompatibler Versionsvarianten mit derselben Plugin-ID.

Native CTest-Läufe prüfen Windows x64 und Linux, einschließlich nativer GUI. ASan/UBSan prüfen portable DSP-/Wirksamkeitstests und unter Linux zusätzlich den Projekt-Prozessor/Editor gegen natives JUCE. pluginval 1.0.4 Strictness **8** wird nativ unter Windows und Linux ausgeführt. Vollständige Protokolle, actual-processor-state-XMLs und VST3-CSV unter `validation/`. CI läuft ausschließlich als DEV-Build, ohne Release-/Installationsschritt.

## Messverfahren

`tools/measure.cpp` erzeugt kalibrierte Arbeitswerte, Makroraster, statische Kompressorkurve, 100-ms-/1,5-s-Bursts, Sidechain-Frequenzgewichtung, tatsächliche nominale EQ-Kurven, Sample-0-Impulse, angewandte EQ-/GR-Zeitverläufe und kohärente Nichtlinearitätsdaten. `tools/analyse_measurements.py` wertet sie aus und erzwingt quantitative Wirksamkeits- und Spektralgrenzen. Zusätzlich wurden die tatsächlich angewandten mittleren EQ-Koeffizienten aller 60 Makrovarianten sowie THD/IMD bei 0/25/50/75/100 % erfasst. CSV/JSON/SVG/PNG unter `messungen/`, große Rohdaten reproduzierbar aus Fixture und Werkzeug neu erzeugbar.

Lautheitsangepasster Differenzpegel im Makroraster: Ausgang wird mit **einem konstanten Faktor auf dieselbe Stereo-RMS-Energie wie der Eingang** skaliert, anschließend Fehlerenergie relativ zur Eingangsenergie gemessen. −20 dB entsprechen 10 % RMS-Differenz, −6 dB ungefähr 50 %. Das Maß enthält EQ-Phase, Frequenzgang, Dynamik und Nichtlinearität; es ist **keine** alleinige Kennzahl für musikalische Qualität. Ein bloßer konstanter Gain erzeugt hier keine starke Verbesserung.

Die Hördateien erhalten separat einen **festen integrierten LUFS-Abgleich** gemäß BS.1770 K-Gewichtung mit pyloudnorm. Die Engine enthält keine LUFS-Normalisierung. Je Variante sind Dateigain, vorherige und nachherige Lautheit, Sample Peak und SHA256 in `messungen/audio-comparison.json` sowie im Audioarchiv enthalten.

## Reales Orchester und Pegelreihe

Rechtmäßig weitergebbare Aufführung: Beethoven, Symphonie Nr. 5, Fulda Symphonic Orchestra, Simon Schindler, 10.03.2002. Originalautoren einschließlich der in den Original-Tags genannten Mitwirkenden, Quellen, unveränderte Original-Tags und vollständige **(O) EFF Open Audio License v1.0** in `Tests/fixtures/`. Aufnahme und abgeleitete Audiobeispiele bleiben OAL-lizenziert. Die Komposition ist gemeinfrei; die Aufnahme wird nicht fälschlich als gemeinfrei oder AGPL ausgegeben.

36-s-Testfixture aus drei 12-s-Passagen mit unterschiedlichen Intensitäten, 48 kHz/Stereo, ein einziger fester Eingangs-RMS-Abgleich auf −27 dBFS, Peak −3,708 dBFS. Volle 36 s werden gelernt; FINISH schließt die kürzere Referenz vor dem automatischen 45-s-Ende ab. Die 24-s-Hörbeispiele enthalten die mittleren acht Sekunden jeder Passage mit 10-ms-Schnittfades. Varianten: unbearbeitet, ENHANCE 50/100 %, WARMTH 50/100 %, ENHANCE+WARMTH je 50 %, jeweils Originalpegel und zusätzlich LUFS-angepasst.

Reales Material wird nach frischem LEARN bei −35 und −25 dBFS RMS untersucht. **−18 und −12 dBFS RMS werden dort ausdrücklich übersprungen**, weil der reale Crest-Faktor bereits vor dem Plugin Peaks +5,29 bzw. +11,29 dBFS erzeugen würde. Keine geclippten Referenzen werden als gültige Kalibrierung ausgegeben. Das synthetische Modell deckt alle vier geforderten Pegel ohne Clipping ab (−12 RMS: Peak −0,078 dBFS).

Threshold-/WorkGain-Werte bleiben nach Lernen innerhalb der musikalischen Intensitätswechsel fest. Die Zeitreihe prüft ausdrücklich geringe Aktivität in ruhigen und moderate Aktivität in dichten Stellen. Keine erzwungene dauerhafte GR.

## Nichtlinearitäten, Harmonik und Aliasing

Beide Nichtlinearitätsmodule werden getrennt bei 44,1 und 48 kHz geprüft: 65.536 kohärente Samples nach gleich langer Einschwingphase, ohne Fenster. Einzeltonraster einschließlich 100 Hz, 500-Hz-Schritten im relevanten Mittenbereich und hohen Frequenzen bis 19 kHz; Zweiton 900/1100 Hz und 7/9 kHz. Eingang −25 dBFS RMS, interne Referenz nominal +13 dB und zusätzlich **+6/+12 dB Überlast**. Volle Maximalstellung. THD, sämtliche Nichtgrundtonanteile bei Zweiton (IMD) und unerklärte/Foldover-Bins werden getrennt dokumentiert.

Die Freigabegrenze für unerklärte Bins im definierten Einzeltonraster beträgt −80 dBc relativ zum jeweiligen Ausgangsgrundton. Diese Grenze ist keine pauschale Behauptung absoluter Aliasfreiheit bei beliebigem Signal. Werte unter −140 dBc werden als numerischer Boden behandelt. Beabsichtigte THD und musikalische IMD dürfen bei WARMTH 100 % deutlich sein; IMD wird nicht mit Aliasing verwechselt. Die begrenzte Bandbreite und ADAA wurden bewusst einer aggressiven breitbandigen Höhenverzerrung vorgezogen.

## Grenzen und praktische Freigabe

Keine Messung beweist universelle klangliche Überlegenheit. Die heuristische EQ-Hüllkurve und feste Kalibrierung können für einzelne Besetzungen unpassend sein; repräsentatives Lernen und Makrodosierung bleiben notwendig. Maximalstellungen sind absichtlich deutlich und können stärkere Kompression bzw. Farbe erzeugen. Das Plugin ist kein Limiter; Ausgangsübersteuerung bleibt zu beachten. Technische Diagnosen sind in Protokollen, nicht als zusätzliche Bedienelemente in der GUI.

0.1-Archive, bestehende Plugin-/Parameter-IDs und die unveränderten gemeinsamen LIVE-SERIES-Referenzdateien werden vor Auslieferung erneut verglichen. Stromclip, andere Plugins, Homepage und Bundle werden nicht geändert. **Keine offizielle Veröffentlichung. Entwicklungsstopp nach Auslieferung bis zur praktischen Abnahme.**

Die vollständigen quantitativen Tabellen stehen in [ERGEBNISSE-0.2.md](ERGEBNISSE-0.2.md), Buildzuordnung in `BUILDINFO.json` und `validation/DELIVERY-CHECKS.json`.

## Abschließende native Freigabe zur DEV-Auslieferung

[Workflow 49365362187](https://github.com/StromschlagProductions/Stromfinal-vst/actions/runs/49365362187), Build-Quellstand **16122915ec5dac506fb14f99545803257b07e620**, 14.12.2026 UTC: sämtliche Jobs erfolgreich.

| Prüfung | Ergebnis |
|---|---|
| Windows x64, native CTest | 5/5 bestanden: DSP, Effects, Processor, VST3Native, VST3Orchestra |
| Linux, native CTest | 6/6 bestanden, zusätzlich ProcessorSanitizers |
| Portable ASan/UBSan | 2/2 bestanden: DSP und Effects |
| pluginval 1.0.4 Strictness 8, Windows | SUCCESS |
| pluginval 1.0.4 Strictness 8, Linux | SUCCESS |
| Unverändertes 0.1-Windows-VST3 im unabhängigen Host | bestanden |
| Native 0.2-Lernzustände | jeweils vollständig 32 s synthetisch / 36 s Orchester, Architektur 2, CALIBRATED |
| Makro-/Pegelmatrix | 60 quantitative Varianten; 0/25/50/75/100 %, vier synthetische und zwei nicht übersteuernde reale Pegel |
| Nichtlinearitätsraster | 224 Fälle einschließlich aller Makrostufen und +6/+12 dB Überlast bei 44,1/48 kHz |
| Entpacktes Quellarchiv, sauberer portabler Neuaufbau | 2/2 DSP-/Wirksamkeitstests bestanden; keine vorhandenen Buildobjekte verwendet |
| Latenz | 0 Samples Hostmeldung; Impulsantwort beginnt bei Sample 0, neutral exakt |

DSP: **2.247.078** Einzelprüfungen, Wirksamkeit: **5.232.213**, Prozessor/GUI: **13.022** je nativem Lauf. Die Anzahl ist ergänzende Transparenz; entscheidend sind die dokumentierten messbaren Bearbeitungsstärken und anschließend die praktische musikalische Abnahme.

Die abschließend beigelegten Screenshots stammen aus dem nativen Windows-Editor bei 75/100/125/150/200 % plus HiDPI. Die Downloadkonsolidierung ergänzt nur Dokumentation und Prüfprotokolle; sämtliche Bytes des nativen VST3-Bundles bleiben unverändert. Das Quellpaket enthält den vollständigen gepinnten JUCE-Baum und genau die zu diesem Binärstand gehörenden Produktionsquellen. Verpackungs- und Ressourcenprüfung in `validation/DELIVERY-CHECKS.json`; SHA256 der Archive separat in `downloads/SHA256SUMS-0.2.txt`.
