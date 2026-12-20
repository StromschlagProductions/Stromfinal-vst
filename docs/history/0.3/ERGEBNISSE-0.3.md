# Stromfinal v0.3 DEV · Quantitative Untersuchung

Keine subjektive Präferenz wurde gemessen oder behauptet. Die folgenden Werte unterscheiden Pegel, Dynamik und Formänderung. Die Audio-ZIPs enthalten feste LUFS-Anpassungen, keine momentane oder abschnittsweise Regelung.

## Identische Ausschnitte und fester Abgleich

| Material / Lernbedingung | Ziel-LUFS | Dateipaare / Varianten inkl. Referenzen |
|---|---:|---:|
| beethoven | -26.270 | 21 |
| vivaldi | -21.045 | 21 |
| romeo | -23.600 | 21 |
| beethoven-denselearn | -26.270 | 21 |

Vier Prüfbedingungen aus drei Aufnahmegruppen: Beethoven mit kompletter 36-s-Lernpassage sowie derselbe unveränderte Eingang mit ausschließlich der dichten letzten 12-s-Passage als Lernquelle. Dieser direkte Vergleich verwendet auch dieselbe Ziel-Lautheit. Vivaldi und Tschaikowski verwenden jeweils die komplette 36-s-Montage. Hördateien: dieselben mittleren vier Sekunden jeder Teilpassage, insgesamt 12 s. Alle Fälle werden gezeigt; keine Auswahl nach behauptetem klanglichen Vorteil.

## Pegelverlust und Dynamik getrennt

LUFS- und Crest-Änderungen beziehen sich auf die **nicht lautheitsangepassten** 12-s-Exporte. Die nachfolgenden konstanten Dateigains entfernen nur den Gesamtpegelunterschied; sie stellen verlorene Dynamik oder Klangfarbe nicht wieder her. GR stammt aus dem vollständigen 36-s-Render.

| Bedingung | Stufe | Roh-LUFS Δ | Crest Δ dB | 100-ms-Dynamik Δ dB | mittlere GR dB | maximale GR dB |
|---|---|---:|---:|---:|---:|---:|
| beethoven | 02-glue-50 | -1.593 | -0.716 | -1.782 | 0.829 | 5.039 |
| beethoven | 02-warmth-50 | -0.632 | +0.453 | -0.578 | 0.000 | 0.000 |
| beethoven | 02-full-50 | -1.943 | -0.275 | -1.761 | 0.829 | 5.039 |
| beethoven | 03-e50-w0 | +0.137 | +0.015 | -0.071 | 0.076 | 1.128 |
| beethoven | 03-e0-w50 | -0.025 | +0.075 | +0.001 | 0.000 | 0.000 |
| beethoven | 03-e50-w20 | +0.130 | +0.018 | -0.081 | 0.076 | 1.128 |
| vivaldi | 02-glue-50 | -3.504 | -1.209 | -3.674 | 1.522 | 6.118 |
| vivaldi | 02-warmth-50 | -0.302 | -1.039 | -0.326 | 0.000 | 0.000 |
| vivaldi | 02-full-50 | -3.859 | -1.821 | -3.749 | 1.522 | 6.118 |
| vivaldi | 03-e50-w0 | -0.223 | -0.405 | -0.707 | 0.117 | 1.330 |
| vivaldi | 03-e0-w50 | -0.039 | -0.170 | +0.004 | 0.000 | 0.000 |
| vivaldi | 03-e50-w20 | -0.236 | -0.453 | -0.708 | 0.117 | 1.330 |
| romeo | 02-glue-50 | -2.540 | +0.611 | -3.304 | 1.128 | 5.216 |
| romeo | 02-warmth-50 | -0.528 | -0.921 | -0.643 | 0.000 | 0.000 |
| romeo | 02-full-50 | -2.805 | +0.270 | -3.700 | 1.128 | 5.216 |
| romeo | 03-e50-w0 | -0.043 | +0.277 | -0.184 | 0.105 | 1.209 |
| romeo | 03-e0-w50 | -0.020 | +0.041 | -0.001 | 0.000 | 0.000 |
| romeo | 03-e50-w20 | -0.047 | +0.307 | -0.180 | 0.105 | 1.209 |
| beethoven-denselearn | 02-glue-50 | -0.777 | -0.486 | -0.958 | 0.486 | 4.053 |
| beethoven-denselearn | 02-warmth-50 | -0.438 | +0.304 | -0.377 | 0.000 | 0.000 |
| beethoven-denselearn | 02-full-50 | -1.116 | -0.037 | -0.827 | 0.486 | 4.053 |
| beethoven-denselearn | 03-e50-w0 | +0.080 | -0.003 | -0.010 | 0.024 | 0.635 |
| beethoven-denselearn | 03-e0-w50 | -0.014 | +0.062 | +0.009 | 0.000 | 0.000 |
| beethoven-denselearn | 03-e50-w20 | +0.076 | -0.002 | -0.006 | 0.024 | 0.635 |

## Gelernte Korrekturen und Arbeitspegel

| Bedingung | Engine | Threshold dBFS | interne Referenzverstärkung dB | Makeup max. dB | EQ 330 Hz | EQ 2,9 kHz |
|---|---|---:|---:|---:|---:|---:|
| beethoven | 0.2 | -29.423 | 13.556 | 0.800 | -2.512 | +2.657 |
| beethoven | current | -21.423 | 5.701 | 0.542 | +0.000 | +0.000 |
| vivaldi | 0.2 | -29.955 | 14.317 | 0.800 | -1.024 | +0.143 |
| vivaldi | current | -21.955 | 7.827 | 0.481 | +0.000 | +0.000 |
| romeo | 0.2 | -31.671 | 14.482 | 0.800 | -2.261 | +2.346 |
| romeo | current | -23.671 | 6.794 | 0.642 | +0.000 | +0.000 |
| beethoven-denselearn | 0.2 | -26.420 | 9.556 | 0.800 | -2.815 | +2.276 |
| beethoven-denselearn | current | -18.420 | 2.993 | 0.183 | +0.000 | +0.000 |

Die 32 logarithmischen Analysefilter werden in 0.2 zu sechs Gruppen mit [8, 6, 5, 6, 3, 4] Filtermitten zusammengefasst. Überlappende konstant-Q-Bänder sind keine disjunkte physikalische Energieteilung. Die Sollwerte −9/−7,5/−6,5/−8/−15/−18 dB plus Charakteroffsets sind daher keine belegte universelle Orchesterbalance. Eine natürliche Umverteilung von Instrumenten verändert diese Merkmale auch ohne einen Klangfehler. In 0.3 dienen sie nur noch der Diagnose, niemals der EQ-Steuerung.

## WARMTH: gleicher nominaler Arbeitsgain, andere Harmonik

1-kHz-Testsinus, −25 dBFS RMS, nominal +9 dB Arbeitsgain, maximale WARMTH. Diese isolierte technische Messung ist keine kalibrierte musikalische Präferenzprüfung.

| Modul | Rate | Grundton Δ dB | H2 dBc | H3 dBc | gesamte THD dBc |
|---|---:|---:|---:|---:|---:|
| warmth2 | 44100 | +0.426 | -309.48 | -25.50 | -25.37 |
| warmth3 | 44100 | +0.050 | -27.79 | -44.33 | -27.67 |
| warmth2 | 48000 | +0.426 | -305.18 | -25.49 | -25.36 |
| warmth3 | 48000 | +0.050 | -27.79 | -44.32 | -27.66 |

Schlechtester unerklärter Einzeltonanteil für WARMTH 0.3 im definierten Raster einschließlich +12 dB Überlast: -123.83 dBc, Prüfgrenze −80 dBc. Diese Bins enthalten mögliche Aliasprodukte und numerische Restanteile. 224 kohärente Fälle insgesamt, 44,1/48 kHz. Kein pauschaler Beweis von Aliasfreiheit bei beliebigem Signal.

## Gegenbeispiele und offene Entscheidung

- In 0.2 ist WARMTH bei diesen generischen Aufnahmen messbar deutlich. Das erklärt die beim konkreten STROMSCORE-Material berichtete Unhörbarkeit ausdrücklich **nicht**. Materialmaskierung, tatsächlich angesteuerter Körperanteil, gespeicherte Kalibrierung, Host-/Versions-/Automationszustand bleiben bis zur passenden Quelldatei und zum damaligen Zustand zu prüfen.
- Die Klangverteilung solistischer Streicher wird in 0.3 nicht automatisch aufgefüllt oder umgeformt. Ein geringer ENHANCE-Unterschied bei gleichmäßigen/leisen Stellen ist zulässig und kein Anlass für künstliche Mindestbearbeitung.
- WARMTH repariert keine bereits rauen Obertöne. Zusätzliche Färbung kann dort unnötig oder störend sein. Die Stellung 0 % ist ein gleichwertiger Kandidat, kein fehlgeschlagener Test.
- Eine asymmetrische Nichtlinearität bewahrt reine Gegenphase nicht exakt. Die gemessenen Stereoänderungen der Musik sind dokumentiert, aber kein Beweis erhaltener subjektiver Tiefe. Mono-/Raumprüfung mit STROMSCORE ist erforderlich.
- Bei nahezu konstantem Testpegel erzeugt der neue Glue nach konstantem Pegelabgleich nahezu keine Formänderung. Dieses technische Gegenbeispiel begründet keinen hörbaren Nutzen des Kompressors.

## Noch fehlende tatsächliche Hörabnahme

Benötigt werden die unbearbeitete beanstandete STROMSCORE-Passage, dieselbe LEARN-Passage, das 0.2-Preset bzw. der Prozessorzustand und Regler-/Output-/Bypasswerte. Eine Versions-/Dateiprüfung hilft, doppelte Installationen oder alte Host-Caches von einer DSP-Ursache zu unterscheiden. Die generischen A/B-Dateien beantworten diese konkrete Frage nicht. Es gibt keine automatische oder bereits behauptete musikalische Freigabe.

## Reales Gegenbeispiel ohne Formnutzen

Im ruhigen Beethoven-Ausschnitt 4–8 s erzeugt ENHANCE 100 % / WARMTH 0 % praktisch nur einen konstanten Pegel: +0.542 dB. Nach analytischem konstantem Gainabgleich verbleiben -151.90 dB relative Fehlerenergie (hier als Amplituden-RMS-Differenz angegeben). Das ist kein gemessener klanglicher oder dynamischer Nutzen. Ein separates lautheitsangepasstes Original/ENHANCE-Paar liegt im Hörvergleichsarchiv unter Gegenbeispiel-Beethoven-Ruhig. Es wird keine subjektive Präferenz erfunden; unverändert/keine Präferenz ist ein legitimes Ergebnis.
