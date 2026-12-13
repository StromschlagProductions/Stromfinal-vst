# Technische Beschreibung · 0.1 DEV

## Signalweg und Latenz

Eingang → vier breite Minimum-Phase-Tonal-/Clarity-Bells → British Glue → bandbegrenzte Wärme-Residuale → OUTPUT → kurz überblendeter vollständiger Bypass → Ausgang.

Analysefilter erhalten ausschließlich den Eingang. Kausale Zustandsvariablenfilter benötigen vergangene Zustände, verzögern aber das Hauptsignal nicht als Transportpuffer. Es existiert keine zusätzliche Signal-Delayline, kein Lookahead, kein FFT-Resyntheseweg und kein Oversampling. Der Host meldet mit `setLatencySamples(0)` null Samples. Die Impulsmessung in `messungen/latency.csv` prüft zusätzlich den ersten ausgegebenen Sample; frequenzabhängige Phase der Filter ist hiervon zu unterscheiden.

Die Reihenfolge vermeidet zusätzliche Detektoranregung durch Sättigungsobertöne. Die Tonkorrektur kann problematische Energie vor dem Busdetektor reduzieren; die Wärme folgt der Dynamikbearbeitung. OUTPUT verändert keine internen Detektorschwellen. Die Untersuchung umfasst analytisch geprüfte Frequenzgänge, Impuls-, Kennlinien-, Sidechain- und Zeitbereichsmessungen. Ein belegter subjektiver Vorteil dieser Reihenfolge wird nicht behauptet.

## Tonal Balance

Vier TPT-State-Variable-Bells bei 110, 380, 3200 und 9500 Hz. Die äußeren Bänder verwenden Q=0,55, die mittleren Q=0,7. Festfrequente breite Filter; keine wandernden schmalen Resonanzfilter. Kalibrierte statische Korrekturen sind pro Band auf −1,5…0 dB begrenzt. Keine automatischen Anhebungen, insbesondere keine Anhebung leerer Bass-/Höhenbereiche. Die Werkseinstellung dieser vier statischen Korrekturen ist neutral.

Sechs Analysebänder bei 80, 250, 750, 2200, 6000 und 14000 Hz, Q=0,8, liefern alle 100 ms gemessene Bandenergien. Bei niedrigen Sampleraten werden Frequenzen auf 0,42×Samplerate begrenzt. Eine feiner aufgelöste FFT-Analyse wurde für diese erste Version zugunsten geringer Kosten und einfacher Echtzeitprüfung zurückgestellt. Die GUI bezeichnet das Ergebnis deshalb ausdrücklich als Bandenergie.

Die Kalibrierung berechnet logarithmische Bandanteile und deren zeitliche Standardabweichung. Eine heuristische obere Bandenergie-Hülle für Bass, untere Mitten, Präsenz und Höhen löst ausschließlich vorsichtige Absenkungen aus. Große natürliche Schwankungen reduzieren die Korrektur mittels `1/(1+σ/5)`. Es handelt sich nicht um eine empirisch optimierte Orchester-Zielkurve oder eine proprietäre Referenzkurve. Dunkles Material wird nicht aufgehellt. Die vier Bell-Ausläufer überlagern sich; die kombinierte Kurve steht in den Messdiagrammen.

## Clarity

Zwei breite zusätzliche Absenkungen werden in die Bells bei 380 und 3200 Hz integriert. Erst 5 bzw. 6 dB Überschreitung der gespeicherten relativen Bandenergie lösen sie aus. Maximale zusätzliche Absenkung 0,9 bzw. 0,8 dB bei ENHANCE=100 %. Glättungszeit 450 ms; kein spektrales Nivellieren, keine laufend neue Gesamtzielkurve. Es handelt sich um vorsichtige Überbetonungskontrolle, nicht um automatische Identifikation beliebiger schmaler Resonanzen.

Die relative Bandmessung läuft im normalen Betrieb weiter, aber die Referenzwerte bleiben fix. Filterverstärkungen werden geglättet; TPT-Koeffizienten werden alle 32 Samples aus den geglätteten Werten berechnet. Die Architektur bleibt für alle zulässigen Verstärkungen stabil.

## British Glue

Eigenständiger Feedforward-VCA-Stil ohne Bauteil-/Schaltungsemulation. Je Kanal liegt ein kausaler 80-Hz-Hochpass ausschließlich im Sidechain-Pfad. Der Maximalwert beider Kanalquadrate speist einen 3-ms-Leistungsdetektor. Gegenphasige Eingänge löschen die Steuerung nicht aus. Ein einziger Gain-Faktor wird auf beide Audiokanäle angewendet.

Die Kennlinie arbeitet im dB-Bereich mit 2:1 oberhalb des Knees und einem 6-dB-weichen quadratischen Übergang. Unterhalb des Knees keine Kompression. 25-ms-Gain-Attack erhält Transienten. Ein 850-ms-Programmzustand bestimmt das Gewicht zwischen 100- und 850-ms-Release-Koeffizienten. Lange dichte Passagen erholen sich langsamer als einzelne kurze Impulse. Diese Werte sind Koeffizientenzeitkonstanten; die gemessene Gesamtreaktion schließt Detektor und Knee ein.

Werksschwelle −18 dBFS im Leistungsdetektor. LEARN MIX setzt einmalig `max(Median-RMS+3 dB, 80%-RMS−2 dB)`, begrenzt auf −30…−10 dBFS. Keine permanente Nachführung. ENHANCE skaliert die tatsächliche Gain Reduction mit `e×(0,6+0,4e)`. Der interne Detektor läuft auch bei ENHANCE=0 weiter, damit ein Aktivieren geglättet erfolgen kann. Die wirkende GR ist bei 0 % exakt null. Festes Makeup 0,45 dB bei voller Intensität, keine lautheitsabhängige Normalisierung; Datenvalidierung begrenzt gespeicherte Werte zusätzlich auf 1,2 dB.

Die GUI erhält die wirklich angewendete GR aus der Engine. Sie zeigt den 100-ms-Telemetriewert numerisch und glättet den Zeiger mit einem Faktor 0,18 bei 30 Hz. Bei gestopptem Audio fallen Anzeigen zurück; das verändert keine Audiosteuerung.

## Wärme und Höhen-Enhancement

Zwei kaskadierte 650-Hz-Tiefpässe extrahieren den Körperbereich. Die Residuale `tanh(0,6x)/0,6 − x` durchläuft zwei 2500-Hz-Tiefpässe und wird mit maximal 0,18×WARMTH dem unverzögerten Signal zugemischt. Kein Rauschen, DC-Bias, Übersprechen oder Hard Clipping. Die Verzerrung konzentriert sich bewusst auf tiefe vorhandene Energie; hohe Orchesterlagen bleiben weitgehend unberührt. Pegel oberhalb 0 dBFS werden nicht absolut begrenzt.

Ein eigenständiger Höhen-Exciter ist **deaktiviert**. Aus den Messungen dieser eingeschränkten Wärme-Stufe folgt keine Freigabe beliebiger breitbandiger Nichtlinearitäten ohne Oversampling. Die Priorität tatsächlicher Latenzfreiheit führt hier zu einer bewusst dokumentierten Funktionsreduktion. FFT-Messungen bei 44,1 und 48 kHz erfassen Harmonische und andere Anteile für kohärente Sinus- und Zweitonsignale; das ist keine globale Aliasing-Garantie für beliebiges Audiomaterial.

## Stereo, OUTPUT und Bypass

Keine Stereoverbreiterung oder automatische Seitenbearbeitung. Korrelation und Seitenenergie werden nur als Analysemerkmale gespeichert; sie rechtfertigen allein keine Korrektur. Das Verhältnis von Direktschall und Raum kann aus diesen Merkmalen nicht zuverlässig getrennt werden und wird nicht vorgetäuscht. Identische Filter und gemeinsame Kompression erhalten das Stereobild; die schwache kanalweise Wärme kann das Verhältnis bei verschiedenen Kanalpegeln geringfügig verändern. Symmetrische Mono-/Gegenphasensignale bleiben symmetrisch.

OUTPUT −24…+24 dB, kein Limiter/Clipper. Die Peak-Anzeige und Warnung enthalten OUTPUT und Bypass. Bei ENHANCE=0, WARMTH=0, OUTPUT=0 wird nach dem Auslaufen der Automation der Eingang exakt ausgegeben. Vollständiger Bypass bleibt neutral, einschließlich OUTPUT. Parameter-Rampen 40 ms, Bypass 10 ms, Kalibrierungswechsel 800 ms. Keine permanente automatische Lautheitsanpassung. Die gespeicherte Schema-Reserve `match=0` ist ohne Audiowirkung.

## LEARN MIX und Threading

Der Audio-Thread berechnet nur begrenzte feste Filter, Summen, Peaks und Steuergrößen. Alle 100 ms gelangen reine Merkmale in eine vorallokierte SPSC-Queue mit 1023 nutzbaren Einträgen. Der Hintergrundthread liest sie alle 20 ms, sammelt höchstens 610 Fenster und berechnet die Statistik. Er allein publiziert neue Ziele in eine zweite SPSC-Queue. Keine Locks, Heap-Allokationen, Dateizugriffe, Netzwerkaufrufe oder blockierenden Benachrichtigungen im Audiopfad. Die GUI zeichnet ausschließlich außerhalb des Audiothreads.

Nutzsignal-Gate: RMS über −90 dBFS und hinreichende Bandenergie gegenüber DC/Subsonik. Automatischer Abschluss nach 300 gültigen Fenstern, maximal 60 Sekunden Audiozeit; manuell mindestens 100 gültige Fenster. Der Lauf kann bei fehlendem Audio-Callback bis CANCEL warten. Jede beobachtete Eingangsübersteuerung oder ungültiger Sample verwirft den Lauf. Ergebnisse früherer gültiger Kalibrierungen bleiben erhalten. Session-IDs verhindern, dass alte Queue-Fenster nach Abbruch einem neuen Lauf zugerechnet werden.

Alle gültigen 100-ms-Fenster erhalten gleiches Gewicht im logarithmischen Spektralraum; die lautesten Abschnitte können nicht allein wegen ihrer Energie dominieren. Pegelquantile, Crest Factor, dynamische Pegelspanne, Bandstreuung, Korrelation und Seitenanteil werden erfasst. Diese DEV-Statistik kann Repräsentativität der vom Anwender gewählten Musik nicht garantieren und besitzt keinen separaten Instrumenten- oder Transientenklassifikator.

Projektzustand: drei Makroparameter, Bypass, Schema, begrenzte Kalibrierungswerte und Fensterbreite. Keine Audiodaten. Unvollständige, nichtendliche oder unzulässige Zustände werden verworfen. GUI-Skalierung und Analyse laufen unabhängig vom Audiotransport.
