# Stromfinal 0.3 DEV · Untersuchung des Klangkonzepts

Die praktische Rückmeldung zu 0.2 ist **nicht bestanden**. Die folgenden Analysen ersetzen keine Hörabnahme mit den konkreten STROMSCORE-Instrumenten. Es wurden keine subjektiven Hörtests erfunden.

## Getrennte Ursachen

Das Offline-Werkzeug StageAudit enthält eine eingefrorene Kopie von 0.2. Ein Integritätstest vergleicht den vollständig eingeschalteten Diagnosepfad samplegenau mit unverändertem Originalcode; bei ausgeschalteten Stufen muss der Ausgang exakt dem Eingang entsprechen. Getrennt gerendert werden gelernter statischer EQ ohne laufende Boostfreigaben, der tatsächliche 0.2-EQ mit Freigaben, dynamische Clarity, Harmonic Polish, British Glue inklusive ursprünglichem Makeup, WARMTH und vollständige Verarbeitung. Der ausgelieferte VST3-Prozessor enthält diese Schalter nicht.

Beim bisherigen Beethoven-Orchesterbeispiel erzeugt 0.2 bei ENHANCE 50 % allein durch Glue rund 2,59 dB RMS-Pegelverlust, trotz 0,8-dB-Makeupbasis. Durchschnittliche zeitliche GR und energiegewichteter Gesamtverlust sind verschiedene Größen: die dichten Stellen tragen den größten Teil der Energie. Vollständige Verarbeitung E50/W20 verliert rund 3,30 dB RMS; E100/W100 rund 7,43 dB. Ein schlechterer Höreindruck darf daher nicht ohne festen Lautheitsabgleich automatisch der Klangfarbe zugeschrieben werden.

Der gelernte EQ dieses Materials enthält unter anderem −2,51 dB bei 330 Hz und +2,66 dB bei 2,9/6,2 kHz (Ziele bei voller Intensität). Das kann Körper reduzieren und Präsenz betonen. Die Daten beweisen aber **keinen Fehler** der ursprünglichen Aufnahme. Die feste Sollverteilung und Charakteroffsets in Learn.h besaßen keine materialbezogene Begründung; die mindestens 75 % wirksame Konfidenz reduzierte Eingriffe auch bei wechselnder natürlicher Instrumentierung nicht auf null. Die 32 Messbänder wurden für Entscheidungen wieder auf sechs Gruppen reduziert. Mehr Messauflösung allein machte diese Entscheidung nicht musikalisch valide.

Clarity reagierte ebenfalls auf relative Gruppenüberschreitungen; ein Instrumentationswechsel ist jedoch nicht gleichbedeutend mit einer störenden Resonanz. Harmonic Polish erzeugte im bisherigen Beispiel einen wesentlich kleineren Unterschied als EQ/Glue. Ohne STROMSCORE-Stufentest kann ihm die gemeldete Verschlechterung nicht sicher zugeordnet werden. Da ein Nutzen nicht belegt ist, werden alle drei Stufen aus dem Produktpfad entfernt, statt sie lediglich schwächer oder stärker einzustellen.

## Neue Hypothese und Grenzen

0.3 lässt spektrale Balance und natürliche Besetzung unangetastet. ENHANCE kontrolliert ausschließlich eine begrenzte Buskompression. Ein gleichmäßiges oder bereits verdichtetes Signal darf nach konstantem Pegelabgleich nahezu unverändert bleiben. Es gibt keinen Mindestunterschied und keine erzwungene Gain Reduction als vermeintliches Qualitätskriterium.

WARMTH wird separat untersucht. 0.2 bezog seine Arbeitspegelanpassung auf das Gesamtsignal, während seine Nichtlinearität einen tiefpassgefilterten Körperanteil verarbeitete. Je nach Instrumentierung war die tatsächliche Aussteuerung dieses Anteils damit unterschiedlich. 0.3 misst dieselbe Körperfilterinstanz während LEARN und arbeitet mit einer festen robusten Referenz. Die Färbung verwendet weniger ungeraden Anteil und einen begrenzten geraden Anteil, mit DC-Sperre und Bandbegrenzung. Die Begründung ist Referenzkonsistenz und weniger Grundton-/Dynamikverlust, **nicht mehr Verzerrung als Erfolgskriterium**. Ob diese Farbe musikalisch nützt, entscheidet der Hörvergleich.

## Gegenbeispiele und keine automatische Empfehlung

- Solistische oder sparsame Streicher sind nicht wegen fehlender Bass-/Höhenanteile fehlerhaft; 0.3 setzt ihre EQ-Ziele auf null.
- Ein stabiler schmalbandiger Testton erhält ebenfalls keine EQ-Korrektur. Das ist ein technischer Gegenbeweis gegen die frühere Sollkurvenlogik, kein als Musik ausgegebener Hörtest.
- Bereits raues Material, empfindliche Gegenphase oder sehr breite Räume können durch zusätzliche Obertöne schlechter werden. WARMTH 0 % und gegebenenfalls ENHANCE 0 % bleiben ausdrücklich gültige Ergebnisse.
- Ein weitgehend gleichmäßiger Pegel benötigt möglicherweise keinen Glue; ein kleiner oder fehlender Unterschied ist dann kein Fehler.
- Die untersuchten historischen/generischen Aufnahmen sind keine Bestätigung der STROMSCORE-Abnahme. Anhand von Messwerten wird keine Datei als subjektiv „besser“ bezeichnet.

## Aussagekräftiger Vergleich

Drei getrennt lizenzierte Materialgruppen: Fuldaer Sinfonieorchester / Beethoven, Wichita State University Chamber Players mit John Harrison / Vivaldi, Skidmore College Orchestra / Tschaikowski. Sie decken Sinfonie- und Streicherkammerorchester sowie leise, solistische und dichte Ausschnitte ab. Quellen-/Besetzungsangaben stammen aus den Aufnahmemetadaten; dies ist keine erfundene Instrumentenerkennung durch Hören.

Jede Stufe verwendet denselben Ausschnitt und genau einen dokumentierten konstanten Dateigain zum gemeinsamen integrierten LUFS-Ziel. Keine abschnittsweise Normalisierung. Raw-RMS/LUFS-Verlust, Peak-/Crest-/100-ms-Dynamikänderung, relative Bandenergien und Stereo-Energieverteilung werden getrennt protokolliert. Zusätzlich werden Makrostufen 0/25/50/75/100 %, mehrere Eingangspegel und technische harmonische/IMD-/Aliasprüfungen untersucht.

## Noch benötigte STROMSCORE-Grundlage

Erforderlich ist die **unbearbeitete konkret beanstandete Stereo-WAV/FLAC-Datei**, möglichst 60–90 Sekunden inklusive dichter und sparsamer Stellen, bei der tatsächlichen Sample Rate. Dazu die damalige LEARN-Passage, 0.2-VST3-Preset bzw. exportierter Prozessorzustand und Regler-/OUTPUT-/BYPASS-Werte. Ohne diese Daten ist die konkrete Ursache des bevorzugten unbearbeiteten Signals und der als unhörbar beschriebenen WARMTH offen.

`tools/stromscore_compare.py` verarbeitet solche Daten ausschließlich lokal, übernimmt bei vorhandenem 0.2-Zustand dessen Kalibrierung und kann die gespeicherten Makro-, Output- und Bypasswerte gesondert reproduzieren. 0.3 lernt aus derselben bereitgestellten Passage neu. Generische Aufnahmen ersetzen diesen Schritt nicht.
