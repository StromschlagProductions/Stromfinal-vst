# Stromfinal v0.4 DEV · Technik

## Zwei unabhängig dosierte Funktionen

Eingang → ENHANCE-EQ → DYNAMICS/British Glue → OUTPUT. Identische EQ-Filter links/rechts, identischer Kompressionsgain auf beiden Kanälen. Kein Stereo-Enhancer, kein Bass-Mono, keine absichtliche Nichtlinearität. 0 Samples Transportlatenz und Hostmeldung; kein Lookahead, Signal-Delay oder Linear-Phase-Filter. Die separate 100-ms-Analyse puffert keine Hauptsignalausgabe.

Der **pre-EQ-Detektor** greift denselben Roh-Eingang ab wie die Lernstatistik: 80-Hz-Sidechain-HP je Kanal, maximumgekoppelte Leistung, 3-ms-RMS-Glättung. Eine EQ-Änderung verändert damit nicht die Detektorverteilung oder die angezeigte GR. Das ist eine bewusste Feed-forward-Referenz: breitbandige Gain Reduction wird auf das nachfolgend EQ-bearbeitete Hauptsignal angewendet. Keine zweite abweichende Lern-Sidechain.

## Materialrelativer EQ statt fester Orchester-Zielverteilung

32 logarithmische konstante-Q-Analysefilter, 35–18.000 Hz, analysieren das unbearbeitete Material. Keine sechs absoluten Gruppen-Sollenergien aus 0.2. Für jede der sechs breiten Filtermitten wird pro Analysefenster die lokale logarithmische Spektralform betrachtet: Zentrum ±0,38 Oktaven; lokale Gerade aus Nachbarn in 0,75–1,8 Oktaven Abstand. Die Gerade erhält den örtlichen spektralen Grundabfall. Ein linearer Tilt in logarithmischer Frequenz hat daher Null-Korrektur; „dunkel“ wird nicht automatisch „zu dunkel“.

Die Abweichungen werden getrennt für untere/obere Hälfte der Eingangsenergieverteilung robust durch Mediane zusammengefasst. Nur gleiche Vorzeichen in beiden Populationen werden übernommen; die kleinere Abweichung bestimmt die Stärke. Mindestens 75 % der gültigen Fenster müssen dasselbe Vorzeichen unterstützen. Weniger als 18 innerhalb von 24 dB belegte Analysebänder oder ein einzelnes Band mit mehr als 28 % der summierten Filterbankenergie führen zur Zurückhaltung bei schmalbandigen/solistischen Quellen. Keine lautheitsgewichtete Dominanz des Tutti.

Toleranz: 2 dB bei Bells, bewusst weite 6 dB an den natürlichen spektralen Rändern. Danach 55 % des verbleibenden Kontrasts, maximal ±2,5 dB je Bell bzw. ±1,5 dB je Shelf. Anhebungen benötigen vorhandene Energie (mindestens −28 dB relativ zum Eingang im Zentrum in beiden Populationen). Die zusammengesetzte vorgeschlagene Kurve wird auf ungefähr ±3,5 dB begrenzt. Kein Mindestgain. Ziel ist eine vorsichtige Glättung beständiger breiter Kontraste; fehlende Instrumente werden nicht rekonstruiert.

Minimum-Phase-TPT-SVF: Low Shelf 110 Hz, Bells 330/1.050/2.900/6.200 Hz, High Shelf 10.000 Hz. ENHANCE multipliziert die Ziele mit `e*(0.8+0.2*e)`. Kalibrierungswechsel 500 ms geglättet, Makro 60 ms, Koeffizienten alle 32 Samples. Die GUI berechnet den Frequenzgang aus denselben tatsächlich angewandten Gainwerten, Formen und Q-Werten; kein dekorativer Vorschau-EQ.

**Begründung und Grenze:** Eine universelle Spektralverteilung für natürliche Orchestrierung ist nicht begründbar. Der neue Ansatz erhält den lokalen Grundtrend, benötigt zeitliche und pegelbezogene Übereinstimmung und toleriert natürliche Randabfälle. Dennoch ist ein beständiger Kontrast allein kein Beweis eines musikalischen Fehlers. Der Algorithmus ist eine offen dokumentierte Bearbeitungshypothese. Er wird mit drei realen Aufnahmen und bekannten kontrollierten EQ-Veränderungen geprüft; erst die Anwenderpräferenz entscheidet über den Nutzen. Nicht alle Instrumentationswechsel werden automatisch als solche erkannt. ENHANCE 0 % bleibt ein gültiger Kandidat.

## British Glue

2:1, weiches 3-dB-Knee, 30-ms-GR-Attack, programmabhängiges Release zwischen 100 und 600 ms. P90 der tatsächlich gemessenen Detektorfenster minus 5 dB bestimmt den festen Arbeitspunkt, begrenzt auf −95…0 dBFS. Bei typischen dichten P90-Stellen ergeben sich damit ungefähr 2,5 dB statische Voll-Kompression; höhere Transienten ermöglichen mehrere dB darüber. Kein pauschales 3-dB-Limit, keine Mindest-GR, kein Threshold-Nachführen im Betrieb. Eine rein technische 36-dB-Sicherheitsgrenze liegt weit außerhalb des musikalischen Regelbereichs.

DYNAMICS dosiert den dB-Kompressionsanteil mit `d*(0.8+0.2*d)` (0/21,25/45/71,25/100 %). Der Threshold bleibt beim Drehen fest. Werk-Threshold −26 dBFS; einmaliges Startlernen passt ihn ohne Bedienpflicht an reale Pegel an. Kompression bei unrepräsentativem Lernen kann unpassend sein; eine neue repräsentative Lernpassage ist dafür vorgesehen.

Eine fünfpunktige feste Makeup-Kurve (D0/25/50/75/100) wird aus den aufgezeichneten 100-ms-Detektorenergien und der Attack-/Release-Hüllkurve als Schätzung des Leistungsverlusts berechnet. 85 % der geschätzten Kompensation, maximal 8 dB, da Zwischenpeaks und musikalische Hüllkurve nicht exakt aus 100-ms-Werten rekonstruierbar sind. Interpolation folgt DYNAMICS; Profilwechsel 1 s geglättet. Kein laufendes Angleichen musikalischer Phrasen, keine automatische Eingangsverstärkung. Lautheit und Ausgangsspitzen werden separat gemessen. Hördateien erhalten einen zusätzlichen dokumentierten konstanten Offline-LUFS-Abgleich; dieses Verfahren ist kein Teil des Plugins.

## Lernen und Echtzeit

Nur die Eingangsfilterbank, der gemeinsame Detektor und feste SPSC-Queues laufen im Audio-Callback. Statistik, Mediane und Zielberechnung erfolgen im Worker. Keine Audio-Callback-Allokation oder Worker-Sperre im Hauptsignal. Vorberechnete Ziele werden blockweise übernommen und sampleweise geglättet. Repräsentative frühe Daten können ab 8 s automatisch fertig werden, wenn beide Zeithälften im Median-Detektorpegel weniger als 2 dB und mittleren Spektralmerkmal weniger als 3 dB auseinanderliegen. Sonst 30 s gültige Daten, maximal 60 s inkl. Stille. FINISH ab 3 s. Clipping/ungültige Werte/zu kurze oder stille Analyse ersetzt kein gültiges Profil.

Neues Gerät ohne Profil: einmaliges AUTO ANALYSING (wartet bei Stille auch länger als 60 s auf Nutzsignal), anschließend eingefrorenes AUTO CALIBRATED. Kein permanentes Neu-Lernen. Alte Architektur: RELEARN MIX und kein automatisches Umdeuten des Profils. Zustände: Schema und Architektur 4. Details in MIGRATION.md.
