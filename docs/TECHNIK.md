# Stromfinal v0.2 DEV · Technik

## Signalweg und Latenz

Eingang → sechs breite Tonal-/Clarity-Filter → Harmonic Polish → WARMTH → British Glue → OUTPUT → kurz überblendeter vollständiger Bypass → Ausgang. Ein separater kausaler Analysepfad erhält den unbearbeiteten Eingang. Der stereo-gekoppelte Kompressordetektor erhält ebenfalls den Eingang, unabhängig von Makros, EQ und OUTPUT.

Alle Filter sind kausal und minimumphasig. Kein Lookahead, keine Audio-Delayline, kein Blockversatz, kein linearphasiger Filter, keine FFT-Resynthese und kein Oversampling. Das trockene Signal wird auch in den Nichtlinearitäten ohne Transportpuffer weitergegeben. ADAA verwendet den vorherigen **internen Bandwert** zur Berechnung der Residuale; es verzögert nicht den Dry-Pfad. Filterphase und frequenzabhängige Gruppenlaufzeit sind nicht als zusätzliche Transportlatenz zu verstehen. Hostmeldung `setLatencySamples(0)` und erste Impulsantwort bei Sample 0 werden sowohl in der Engine als auch im unabhängig geladenen VST3 geprüft.

## Tonal Balance

32 logarithmisch verteilte SVF-Analysebänder von 35 Hz bis 18 kHz, Q=3, Fensterstatistik alle 100 ms. Die feinere Filterbank bleibt ausschließlich im Analysepfad. Sechs breite musikalische Bereiche fassen diese Merkmale für die sechs steuerbaren Korrekturfilter zusammen. Das ist eine höhere spektrale Messauflösung, keine Behauptung von 32 unabhängigen EQ-Reglern.

Korrekturen: Low Shelf 110 Hz; Bells 330 / 1050 / 2900 / 6200 Hz; High Shelf 10 kHz. Breite TPT-Filter mit Q 0,6–0,75. Die Werkseinstellung besitzt bereits ein moderates Fundament, unteren Mittenabzug, Präsenz und Luft; positive Korrekturen werden anhand tatsächlich vorhandener Bandenergie und Dominanz langsam freigegeben. Eine bassdominante Passage erhält keine pauschale Bassanhebung. Fehlende Höhen werden nicht aus Stille hochgezogen.

LEARN berechnet relative Band-/Gruppenenergien je gültigem 100-ms-Fenster, ihre Mittel und Streuungen. Ausgangspunkt ist eine **heuristische**, nicht als universeller Orchesterstandard behauptete Hüllkurve. Pro Filter maximal ±3,5 dB. Zusätzlich wird die kombinierte Kurve über 129 Frequenzpunkte geprüft und erforderlichenfalls auf ungefähr ±4 dB skaliert: überlappende Anhebungen dürfen sich nicht unkontrolliert addieren. Die nominalen tatsächlichen Messprofile stehen in `messungen/tonal-response.csv`. Dynamische Freigaben können Anhebungen weiter reduzieren.

Natürliche Instrumentationswechsel reduzieren das Vertrauen lediglich auf mindestens 75 %. Sie schalten nicht mehr die gesamte Korrektur ab. Positive Bass-, Präsenz- und Luftkorrekturen werden mit geglätteten Energie-/Dominanzmaßen gesteuert, sodass leise dunkle Passagen keine aufgezwungene Helligkeit erhalten. Clarity ergänzt langsam geglättete breite Absenkungen bis 1,8 bzw. 1,6 dB bei relativen Überschreitungen in unteren Mitten und Präsenz. Das ist zusätzliche dynamische Kontrolle, getrennt von der nominalen statischen ±4-dB-Hüllkurve.

ENHANCE-Tonanteil: `e × (0,8 + 0,2e)`. e=0 ist neutral. Makros werden über 60 ms, Filtersteuerungen alle 32 Samples geglättet aktualisiert; Lernziele über 1 s überblendet. Keine Koeffizientensprünge bei Kalibrierungsübernahme.

## British Glue

**Ein und derselbe Detektor** speist Lernen und Kompressor: 80-Hz-Sidechain-Hochpass je Kanal, Maximum der beiden Kanalenergien für Stereo-Kopplung, 3-ms-RMS-Leistungsdetektor. LEARN erfasst dessen reale 100-ms-Mittelleistungsverteilung und speichert P10/P50/P70/P90. Keine separat angenäherte RMS-Kalibrierung.

Neuer fester Threshold:

`clamp(max(Detektor-P70 − 7 dB, Detektor-P90 − 9 dB), −95, 0 dBFS)`

Der P90-Schutz verhindert, dass eine lange leise Einleitung den Threshold für spätere dichte Passagen zu tief setzt. Die alte untere Grenze −30 dBFS entfällt. Nach LEARN bleibt der Threshold fest. Die Hauptsignalverstärkung wird nicht auf einen Eingangspegel normalisiert. Pegeländerungen von ±10 dB mit erneuter Kalibrierung verschieben Detektorstatistik und Threshold entsprechend, ohne die relativen musikalischen Dynamikunterschiede anzugleichen.

Grundkennlinie 2:1, weiches 6-dB-Knee. Die angewandte Reduktion wird mit `e × (1,1 + 0,4e)` dosiert: bei 50 % Faktor 0,65, bei 100 % Faktor 1,5, entsprechend maximal etwa 4:1 oberhalb des Knees. 25-ms-Attack bewahrt Transienten. Auto Release interpoliert aus kurzfristiger 100-ms- und längerer 850-ms-Erholung anhand des Reduktionsverlaufs. Ein gemeinsamer Gain für beide Kanäle verhindert wechselndes Stereobild. Die begrenzte feste Makeup-Komponente (Basis 0,8 dB, makrodosiert) ist musikalische Teilkompensation und keine erzwungene GR oder dauernde Ausgangs-Lautheitsregelung.

Werk-Threshold −24 dBFS. Keine manuellen Threshold-/Ratio-/Timing-Regler. Ein SSL-inspirierter VCA-Buscharakter ist die gestalterische und funktionale Richtung; keine exakte SSL-Schaltungs- oder Produktnachbildung wird behauptet.

## WARMTH und Harmonic Polish

Feste interne Lernreferenz:

`WorkGain dB = clamp(−12 − max(Input-P70, Input-P90 − 4), −24, +72)`

Diese Skalierung gilt **nur innerhalb der nichtlinearen Residualberechnung** und wird unmittelbar invers zurückskaliert. Kein Input-Gain-Regler und keine Normalisierung des Hauptsignals. Der P90-Schutz erhält Reserven bei hohem Crest-Faktor. Ohne LEARN verwendet die Engine +12 dB als Werkreferenz. Bei deutlich anderem Arbeitspegel empfiehlt sich erneutes Lernen. Stille erzeugt exakt keine zusätzliche Signalenergie.

WARMTH: Körperpfad mit 4. Ordnung Tiefpass 2,2 kHz, musikalisch symmetrische Soft-Sättigung `u/sqrt(1+k²u²)`, Drive `0,5 + 5,5w`. Erste antiderivative Antialiasing-Stufe (ADAA), analytisch rationalisiert ohne numerisch instabilen Differenzquotienten. Der lineare Mittelwert wird **innerhalb der Residuale** abgezogen. 4. Ordnung Residual-Tiefpass 6,5 kHz; Zumischung bis `0,72w`. Der direkte Hauptpfad bleibt ungebuffert. Moderate Stellungen bleiben zurückhaltender, die Maximalstellung darf klar färben. Überwiegend ungerade Obertöne; keine Behauptung einer exakten Röhren-/Bandmaschine.

Harmonic Polish ist in 0.2 wieder eine **tatsächliche nichtlineare Obertonanreicherung**: Hochpass 800 Hz, 4. Ordnung Tiefpass 2,8 kHz vor derselben ADAA-Sättigung, Drive 3, 4. Ordnung Residual-Tiefpass 7,2 kHz, geringe maximale Beimischung 0,10 mit ENHANCE. Die Beschränkung auf mittlere Präsenz statt aggressiver Höhenverzerrung schützt Streicher und Flöten. Unter 44,1 kHz bleibt dieser zusätzliche Pfad aus Qualitätsgründen deaktiviert; EQ/Clarity bleiben aktiv. WARMTH bleibt unabhängig. Keine zusätzliche Transportlatenz. Prüfungen bei 44,1/48 kHz umfassen THD, Zweiton-IMD und unerklärte/Foldover-Bins; Ergebnisse und begrenzte Aussagekraft stehen im Testprotokoll.

## LEARN, Datenübernahme und Echtzeit

Automatisch 45 s gültiges Material, maximal 60 s Audiozeit. FINISH ab 10 s Nutzsignal. Stille/DC, ungültige Samples, zu wenig spektrale Energie bzw. Übersteuerungen liefern keine neue erfolgreiche Kalibrierung. Bestehende gültige Daten bleiben bei Fehlern erhalten. Die statistischen Merkmale sind kein Lernmodell, das aus fremden Musikaufnahmen trainiert wurde.

Audio-Thread: feste Filterzustände und begrenzte SPSC-Queues, keine Heap-Allokationen, Locks oder Datei-/Netzwerkzugriffe. Merkmale werden alle 100 ms an den Analyse-Worker übergeben. Neue vollständige Targets besitzen eine Revision; die Engine bestätigt tatsächlich angewandte Revision und Arbeitswerte in der Telemetrie. Diagnose-CSV enthält Input- und Detektorquantile, Threshold, WorkGain, sechs EQ-Ziele, tatsächliche angewandte EQs und GR. Die gespeicherten Testzustände enthalten zusätzlich nur lesbare `diagnosticLearnStatus`-/`diagnosticLearnProgress`-Momentaufnahmen; diese werden beim Laden ignoriert. Keine zusätzlichen Expertenbedienelemente.

State-Schema und Kalibrierungsarchitektur sind **2**. Unveränderte Parameter: `sf_enhance`, `sf_warmth`, `sf_output`, `sf_bypass`, jeweils ID-Version 1. Hersteller `Strm`, Plugin `Stfn`, Bundle `audio.stromschlag.stromfinal`. Alte Schema-1-Daten behalten Parameter und Fenstergröße, verwerfen die inkompatible Kalibrierung und fordern **RELEARN MIX**. Export und Reload schreiben Architektur 2. Strenge endliche Werte-/Bereichsprüfung verhindert unbemerkte ungültige Kalibrierung.

## GUI

660×804 statt 660×860 Grundgröße, proportional skalierbar und gespeichert. Unveränderte gemeinsame LIVE-SERIES-Dateien und eingebettete originale Selawik Bold entsprechen dem offiziellen Stromclip-Tag v1.0. Dunkles blaues Instrument mit kühler Aufhellung, heller dünner Nadel, 0/4/8/12/16/20 dB nach rechts. Nadelposition wird ausschließlich aus gemessener GR mit Anzeige-Trägheit berechnet. Geometrie- und Layouttests prüfen die Richtung bei definierten Werten und Skalierung 75/100/125/150/200 %. Eingang und Ausgang zeigen Sample-Peak dBFS. Fußzeile immer **v0.2 DEV**.
