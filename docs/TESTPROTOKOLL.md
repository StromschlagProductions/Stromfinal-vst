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
