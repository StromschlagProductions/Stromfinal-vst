# Messdateien v0.2 DEV

- `calibrations.csv`: tatsächliche Eingangs-/Detektorverteilungen P10/P50/P70/P90, Peak, Threshold, Sättigungsreferenz, sechs EQ-Ziele und Nutzdauer je Pegel/Material.
- `macro-matrix.csv`: 60 unabhängige Makro-/Material-/Pegelvarianten mit realer mittlerer/maximaler GR, RMS-angepasster Differenz, Ausgangs-RMS und Peak.
- `real-trace.csv`: realer Orchesterverlauf alle 100 ms mit angewandtem Threshold, WorkGain, EQ, tatsächlicher GR und bestätigter Targetrevision.
- `applied-eq-matrix.csv`: kombinierte Kurven aus den tatsächlich angewandten, zeitlich gemittelten Filterkoeffizienten aller 60 Makrovarianten. Keine lineare Übertragungsfunktion des gesamten dynamischen/nichtlinearen Plugins.
- `tonal-response.csv`: nominale kombinierte breite EQ-Kurven. Die tatsächlich gegateten Filter können geringere Boosts besitzen; siehe Zeitreihe.
- `compressor-curve.csv`, `attack-release.csv`, `sidechain.csv`: gemessene Kompressoreigenschaften und analytische Grundkurve.
- `latency.csv`: neutraler und aktiver Impuls, erste Antwort Sample 0.
- `renders.csv` und `summary.json`: kohärente Nichtlinearitätsmessung, THD/IMD/unerklärte Bins, einschließlich Überlast. Große `.f64`- und `.f32`-Messdateien werden durch `Measurements` neu erzeugt und nicht nochmals im Downloadpaket dupliziert.
- `audio-comparison.json`: alle festen Dateigains, LUFS-/Peak-Werte und Prüfsummen der separat angebotenen FLAC-Vergleiche.
- `validation/*/vst3-*`: unabhängiger Test des tatsächlich geladenen VST3, echte gespeicherte Prozessorzustände und Makrodifferenzen. Die portable Engine-Messung und die wirkliche VST3-Integration sind getrennt nachvollziehbar.

RMS-Differenz ist ein technisches Änderungsmaß einschließlich Phase und kein subjektives Klangurteil. Integrierter LUFS-Abgleich wird nur offline für die entsprechend gekennzeichneten Hördateien angewendet. Vollständige Methode und Grenzen: `TESTPROTOKOLL.md`.
