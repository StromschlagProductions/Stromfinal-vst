# Stromfinal v0.4 DEV · Messbericht

Fünf Prüfbedingungen: drei unterschiedliche reale Aufnahmegruppen (Beethoven, Vivaldi, Tschaikowski), zusätzlich zwei ausdrücklich künstliche lineare EQ-Veränderungen desselben Beethoven-Materials. Kein direktes Abhören hier möglich, keine subjektive Verbesserung behauptet. Die konkrete STROMSCORE-Abnahme steht aus.

## Regelwege und Korrekturen

| Bedingung | EQ-Ziele 110 / 330 / 1050 / 2900 / 6200 / 10000 Hz, dB bei E100 | D50 mittlere / maximale GR | D100 mittlere / maximale GR | D100 Roh-RMS Δ / Ausgangs-Peak dBFS |
|---|---|---|---|---|
| beethoven | +0.00 / -1.13 / +0.00 / -0.00 / -0.00 / -0.00 | 0.265 / 2.530 dB | 0.588 / 5.623 dB | -0.422 / -6.547 |
| vivaldi | +0.00 / +0.00 / +0.00 / -1.04 / -0.00 / -0.00 | 0.455 / 3.200 dB | 1.012 / 7.110 dB | -0.256 / -5.891 |
| romeo | +0.00 / -0.71 / +0.00 / +0.00 / -0.00 / -0.00 | 0.345 / 2.634 dB | 0.767 / 5.854 dB | -0.395 / -5.533 |
| beethoven-perturbed | +0.00 / -2.16 / +0.00 / +0.00 / -0.00 / -0.00 | 0.270 / 2.535 dB | 0.601 / 5.634 dB | -0.479 / -8.263 |
| beethoven-deficit | +0.00 / +0.00 / +0.00 / -1.36 / +0.00 / -0.00 | 0.249 / 2.393 dB | 0.554 / 5.318 dB | -0.379 / -6.825 |

Die GR-Mittelwerte stammen aus sampleweiser Summierung; Maxima aus den tatsächlichen 100-ms-GR-Spitzen. Roh-RMS und Peak beziehen sich auf die vollständigen 36-s-Renders, keine Lautheitsanpassung. ENHANCE verändert bei gleichem DYNAMICS die GR nicht. Das Makeup ist eine feste profilspezifische Kurve, kein exakter LUFS-Normalisierer.

## Lautheit und Dynamik separat

Die Hördateien enthalten identisch die mittleren vier Sekunden der drei 12-s-Teilpassagen (4–8, 16–20, 28–32 s), jeweils identische 10-ms-Randblenden. Pro Bedingung ein gemeinsames Ziel, pro vollständiger 12-s-Datei genau ein konstanter Gain. Kein inneres oder abschnittsweises Lautheitsregeln. PCM24-FLACs nach dem Schreiben erneut gemessen; Abweichung vom Ziel <0,005 LU. Ursprünge, Rechte, Dateigains, Peak-Schätzungen und SHA256 in den Audioarchiven.

| Bedingung | Ziel-LUFS | D50 Roh-LUFS Δ | D100 Roh-LUFS Δ | D100 100-ms-Dynamik Δ |
|---|---:|---:|---:|---:|
| beethoven | -26.270 | +0.440 | +0.932 | -0.799 dB |
| vivaldi | -21.045 | -0.331 | -0.891 | -3.403 dB |
| romeo | -23.600 | +0.092 | +0.195 | -3.012 dB |
| beethoven-perturbed | -27.519 | +0.683 | +1.310 | -0.501 dB |
| beethoven-deficit | -22.908 | -0.019 | -0.005 | -2.110 dB |

4x-Peak ist eine Offline-Schätzung, kein zertifizierter True-Peak-Meter. Sample-Peak und 4x-Schätzung werden getrennt gespeichert. Das Plugin besitzt keinen Ausgangslimiter.

## Pegelprüfung

Jede nicht übersteuernde Eingangspegelvariante wird erneut gelernt. −18/−12 dBFS RMS würden bei diesen hochdynamischen Originalen die Eingangspeaks über 0 dBFS heben und sind deshalb in stages.csv als SKIP begründet. Das kontrollierte synthetische Signal deckt alle vier Pegel −35/−25/−18/−12 ab. EQ, relative Schwelle und GR sind in den geprüften Musikpegeln innerhalb 0,02 dB konsistent. Roh-/Ausgangspegel und Lautheit sind eigenständige Größen.

## Kontrollfälle und Grenzen

Die künstlichen Änderungen sind keine tatsächlichen Fehler der Originalaufnahmen. Bekanntes lineares EQ: einmal 330 Hz +8 dB / 2,9 kHz −8 dB, einmal 330 Hz −12 dB / 2,9 kHz +6 dB, jeweils dokumentierte breite RBJ-Bells und genau eine Rückskalierung auf den ursprünglichen RMS. Die Orchestrierung bleibt gleich. Der EQ korrigiert nur die vom neuen Modell unterstützten Kontraste; fehlende Energie wird nicht zwangsläufig aufgefüllt. Unkorrigierte Bereiche bleiben als Gegenbeispiel enthalten. Das beweist die Grenzen der materialrelativen Hypothese und wird nicht als vollständige Wiederherstellung bezeichnet.

Die goldene EQ-Kurve kann klein oder neutral bleiben. Eine affine Spektralneigung und einzelne schmalbandige Quellen werden nicht zwangskorrigiert. Eine Pegeländerung ohne Form-/Dynamiknutzen ist kein Qualitätsgewinn. Auch bei einer rechnerischen Verringerung einer bekannten EQ-Störung ist kein musikalischer Präferenzgewinn bewiesen. Körperverlust oder ungewollte Präsenzänderung sind in der praktischen Abnahme ausdrücklich zu prüfen.

## Reproduzierbarkeit und tatsächliches Plugin

Die Offline-Vergleiche lernen bewusst die komplette ausgewählte 36-s-Montage mit derselben Kernanalyse und rendern danach mit denselben Engine-Zielen. Der Plugin-Worker kann LEARN bei stabilen Daten früher beenden (die native Prüfung protokolliert die tatsächlich verwendete Dauer). Für bitnahe Vergleiche deshalb exakt dieselbe tatsächlich analysierte LEARN-Passage verwenden, nicht nur dieselbe Audiodatei. Ein viersekündiger gemeinsamer Vorlauf desselben Anfangs stabilisiert die Filter/Kompression der Exporte; die kurzen Hördateien vermeiden dessen Anfang. Die Trace-Zeitachse ist ein 100-ms-Raster, mit durch den Block-Vorlauf bis zu einem Raster-Schritt verschoben; separate Sample-0-Impulsmessungen prüfen die Transportlatenz.

Zum Wiederholen: prepare_corpus.py, perturb_reference.py, StageAudit, export_comparisons.py, report_finalizer.py; Quelldateihashes und Regionen in Tests/fixtures/corpus03. Für persönliches STROMSCORE nur das lokale compare_finalizer.py verwenden und den Ausgabeordner privat halten. Kein persönliches Audio wurde hochgeladen.

## Bekannte EQ-Veränderungen: objektiver Restfehler

Vergleich zur ursprünglichen Aufnahme vor dem künstlichen EQ, nach analytisch bestem konstantem Gain. Kleinerer dB-Wert bedeutet hier nur weniger Wellenformabweichung, keine gehörte Klangpräferenz.

| Kontrolle | Ohne ENHANCE | E50 | E100 |
|---|---:|---:|---:|
| beethoven-perturbed | -6.195 dB | -6.891 dB | -7.846 dB |
| beethoven-deficit | -3.161 dB | -3.325 dB | -3.521 dB |

Beide Störungen werden nur teilweise angenähert. Insbesondere wird die künstlich fehlende untere Mittenenergie im zweiten Kontrollfall nicht automatisch wieder aufgefüllt. Das ist eine dokumentierte Grenze, kein behaupteter Erfolg. Anhebungen sind im signierten Tonal-Vorschlagstest und mit gemessenen positiven Filterfrequenzgängen geprüft; die drei natürlichen Referenzgruppen ergeben in dieser Auswahl ausschließlich Absenkungen. Keine Bass-/Höhenanhebung wird für eine demonstrative Mindestwirkung erzwungen.
