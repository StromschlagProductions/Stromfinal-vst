# Stromfinal v0.3 DEV · Technisches Klangkonzept

## Konsequenz der Untersuchung

Eine absolute Verteilung von sechs breiten Frequenzgruppen kann Instrumentierung, Mikrofonierung, musikalische Absicht und echte Mängel nicht zuverlässig unterscheiden. 0.2 verwendete dennoch feste Zielanteile, zusätzliche Charakteroffsets und eine Mindestkonfidenz von 75 %. Keine Referenzaufnahme oder belastbare Fehlerklassifikation rechtfertigte diese Korrekturen. 0.3 erzeugt deshalb **keine statischen oder dynamischen EQ-Korrekturen**. Die 32 Analysebänder dienen weiterhin der Beobachtung und Diagnose, nicht einer ästhetischen Sollkurve. Harmonic Polish und Clarity sind im Produktpfad entfernt. Historischer Code bleibt ausschließlich im Offline-Diagnosewerkzeug für getrennte Vorher/Nachher-Vergleiche.

## Signalweg

Unverzögerter Eingang → optionale WARMTH-Residuale → begrenzter stereo-gekoppelter British Glue → OUTPUT → geglätteter vollständiger Bypass. Kein Lookahead, kein Oversampling, kein Audio-Transportpuffer, keine FFT-Resynthese, kein linearphasiger Filter. Hostmeldung 0 Samples. Kausale Filterphase und gespeicherte Nichtlinearitätszustände sind keine zusätzliche Transportverzögerung; die erste Impulsantwort beginnt bei Sample 0.

## ENHANCE / British Glue

Identischer physischer Eingangssidechain-Detektor für Lernen und Kompression: 80-Hz-Hochpass je Kanal, Maximum der Kanalenergien, 3-ms-RMS-Leistungsdetektor. LEARN speichert Pegelverteilungen und setzt den festen Threshold auf `clamp(Detektor-P90 − 1 dB, −95, 0 dBFS)`. Keine dauerhafte Threshold-Nachführung innerhalb der Musik.

2:1-Grundkennlinie, 3-dB-Knee, 35-ms-Attack, programmabhängige 140–700-ms-Erholung. Makrodosis `0,65 × ENHANCE`. Unbegrenzte Basiskurve zusätzlich gedeckelt: höchstens 3 dB tatsächlich angewandte Reduktion bei 100 %, höchstens 1,5 dB bei 50 %. Es wird keine minimale Reduktion erzwungen. Oberhalb des Budgets wird kein weiterer Dynamikkontrast entfernt. Stereo erhält einen gemeinsamen Gain.

Makeup wird aus den gemessenen Fensterenergien und der begrenzten Kennlinie geschätzt, auf 75 % des vorhergesagten Verlustes und maximal 0,8 dB begrenzt und anschließend statisch makrodosiert. Dies ist ein kleiner fester Arbeitspegelabgleich, keine Ausgangsnormalisierung. Tatsächlicher Restverlust und Dynamikänderung werden getrennt von konstantem Dateigain in den Messungen ausgewiesen.

## WARMTH

Der Körperpfad besitzt einen kausalen 4.-Ordnung-Tiefpass bei 2,2 kHz. **Dieselbe Filterinstanz** liefert sowohl Lernenergie als auch das Eingangssignal der Färbung. 0.2 kalibrierte dagegen am Gesamtsignal; eine dichte höhenreiche Instrumentierung konnte damit die Körper-Nichtlinearität sehr unterschiedlich aussteuern. Ob dies die konkret berichtete Unhörbarkeit verursacht hat, lässt sich erst mit STROMSCORE-Material und damaliger Kalibrierung belegen.

Feste Referenz nach LEARN: `WorkGain dB = clamp(−16 − max(Körper-P90, Input-P90 − 18), −24, +72)`. Die −18-dB-Untergrenze relativ zur Gesamtenergie verhindert übertriebene Referenzverstärkung bei nahezu fehlendem Körperband. Interne Skalierung wird in der Residuale invers zurückgerechnet; der Hauptpfad wird nicht normalisiert.

Die optionale Färbung kombiniert eine kleine ungerade Soft-Sättigungsresiduale mit einem stärkeren, begrenzten geraden Anteil. Für die ungerade Funktion `u/sqrt(1+k²u²)` wird ADAA analytisch rationalisiert. Für den geraden Anteil `z²/(1+z²)` gilt die Stammfunktion `z−atan(z)`; eine lokale Entwicklung vermeidet numerische Auslöschung. Drive 1,5…3, Zumischgewichte 0,16 ungerade / 0,18 gerade, unabhängig von OUTPUT. Residuale: 4.-Ordnung-Tiefpass 4,5 kHz und 12-Hz-DC-Sperre. WARMTH dosiert erst die gefilterte Residuale, sodass 0 % auch bei vorhandener Filterhistorie exakt neutral bleibt. Kein zusätzliches Rauschen oder Brummen.

Dies ist eine Klangfarbe und keine behauptete exakte Röhren-/Bandemulation. Gerade Obertöne können auch räumliche Beziehungen verändern: Kanaltausch bleibt symmetrisch, reine Gegenphase wird bei aktiver asymmetrischer Färbung nicht als exakt erhalten behauptet. Mono-/Side-Energie und Korrelation werden dokumentiert; empfindliches oder bereits raues Material gehört zu den ausdrücklich zu prüfenden Gegenbeispielen. Mehr THD ist kein Gütesiegel.

## Speicherung und Diagnose

Unveränderte Hersteller-/Plugin-/Parameter-IDs: Strm, Stfn, audio.stromschlag.stromfinal; sf_enhance, sf_warmth, sf_output, sf_bypass, ID-Version 1. Drei große Regler, bestehende Gestaltung; nur die ausgeschaltete EQ-Funktion wird ehrlich beschriftet. Fußzeile v0.3 DEV.

State-Schema und Kalibrierungsarchitektur 3. Schema 1/2 übernimmt Regler und Fenstergröße, verwirft alte Kalibrierung und fordert RELEARN MIX. Endliche Werte, gültige Bereiche und ausschließlich Null-EQ werden geprüft. Thread-/Queue-Architektur bleibt unverändert: keine Locks, Allokationen oder Dateioperationen im Audio-Callback. Diagnosewerte und historische Stufenschalter sind ausschließlich Testwerkzeuge, keine Expertenbedienung im Produkt.
