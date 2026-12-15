# Stromfinal v0.2 DEV · Quantitative Ergebnisse

RMS-angepasster Differenzpegel relativ zum Eingang; weniger negative Werte bedeuten stärkere Formänderung. Synthetisches Diagnosemodell: Auswertung der dichten Passage. Orchester: voller 36-s-Verlauf. Alle Werte nach eigener Kalibrierung, hier −35 dBFS RMS.

| Material | ENHANCE | WARMTH | Differenz dB | mittlere GR dB | maximale GR dB |
|---|---:|---:|---:|---:|---:|
| synthetic | 25 % | 0 % | -26.16 | 1.41 | 1.57 |
| synthetic | 50 % | 0 % | -19.60 | 3.05 | 3.39 |
| synthetic | 75 % | 0 % | -15.56 | 4.93 | 5.48 |
| synthetic | 100 % | 0 % | -12.57 | 7.04 | 7.83 |
| synthetic | 0 % | 25 % | -33.49 | 0.00 | 0.00 |
| synthetic | 0 % | 50 % | -22.37 | 0.00 | 0.00 |
| synthetic | 0 % | 75 % | -15.93 | 0.00 | 0.00 |
| synthetic | 0 % | 100 % | -10.99 | 0.00 | 0.00 |
| orchestra | 25 % | 0 % | -20.41 | 0.38 | 2.33 |
| orchestra | 50 % | 0 % | -13.54 | 0.83 | 5.04 |
| orchestra | 75 % | 0 % | -9.31 | 1.34 | 8.14 |
| orchestra | 100 % | 0 % | -6.29 | 1.91 | 11.63 |
| orchestra | 0 % | 25 % | -24.91 | 0.00 | 0.00 |
| orchestra | 0 % | 50 % | -15.58 | 0.00 | 0.00 |
| orchestra | 0 % | 75 % | -10.08 | 0.00 | 0.00 |
| orchestra | 0 % | 100 % | -6.13 | 0.00 | 0.00 |

Neutral 0/0 ist in der Double-Engine samplegenau identisch; beim tatsächlichen Float-VST3-Roundtrip liegt der Vergleich mit dem ursprünglichen Double-Testsignal am numerischen Float-Boden. Die zusätzliche VST3-Impulsprüfung vergleicht exakt darstellbare Werte und bestätigt Sample-0-Antwort.

### Vergleich mit dem tatsächlichen 0.1-VST3

| VST3-Version | ENHANCE | WARMTH | Differenz bei −35 RMS / dB |
|---|---:|---:|---:|
| 0.1 | 100 % | 0 % | -37.12 |
| 0.1 | 0 % | 100 % | -91.87 |
| 0.2 | 100 % | 0 % | -12.57 |
| 0.2 | 0 % | 100 % | -10.99 |

Identischer Host, identisches dynamisches Testsignal und identische Auswertestelle; jeweils echte neue LEARN-Kalibrierung. 0.1 beendet automatisch nach 30 s, 0.2 lernt das vollständige 32-s-Modell mit FINISH. Dies ist ein technischer Vorher/Nachher-Nachweis, kein subjektiver Hörtest.

### Pegelkalibrierung

| Material | Eingangs-RMS dBFS | Detektor P70 dBFS | Detektor P90 dBFS | Threshold dBFS | WorkGain dB |
|---|---:|---:|---:|---:|---:|
| synthetic | -35 | -32.89 | -31.31 | -39.89 | 20.61 |
| synthetic | -25 | -22.89 | -21.31 | -29.89 | 10.61 |
| synthetic | -18 | -15.89 | -14.31 | -22.89 | 3.61 |
| synthetic | -12 | -9.89 | -8.31 | -16.89 | -2.39 |
| orchestra | -35 | -36.72 | -28.42 | -37.42 | 21.56 |
| orchestra | -25 | -26.72 | -18.42 | -27.42 | 11.56 |

Orchester bei ENHANCE/WARMTH 50/50, jeweils nach den ersten zwei Sekunden jeder 12-s-Passage:

| Abschnitt | mittlere GR dB | maximale GR dB |
|---|---:|---:|
| 1 | 0.111 | 0.867 |
| 2 | 0.097 | 0.817 |
| 3 | 2.594 | 5.006 |

Nominale kombinierte EQ-Kurve der geprüften Profile: -2.294…+3.995 dB. Schlechtester unerklärter Einzelton-Spektralanteil nominal: -129.32 dBc; einschließlich +12-dB-Überlast: -81.66 dBc (Prüfgrenze −80 dBc). 224 Nichtlinearitätsfälle insgesamt. Vollständige THD-/IMD-Werte einschließlich absichtlich starker Maximalfärbung in `messungen/summary.json`.

LUFS-Ziel der 24-s-Hörvergleiche: -30.107 LUFS, fester Originalpegel-Dateigain 0.000 dB. 12 FLACs, sechs Varianten jeweils original und angepasst. Keine Online-Nachführung.

### Obertonentwicklung der beiden unabhängigen Module

1-kHz-Sinus, −25 dBFS RMS, nominale interne Referenz +13 dB. Harmonic Polish wird mit der ENHANCE-Kennlinie dosiert; diese Tabelle isoliert dessen nichtlinearen Anteil, während ENHANCE im Plugin zusätzlich EQ, Clarity und Kompression steuert. Werte unter −140 dB sind numerischer Boden.

| Modul | Sample Rate | Makro | THD dB |
|---|---:|---:|---:|
| warmth | 44100 | 0 % | -287.64 |
| warmth | 44100 | 25 % | -43.24 |
| warmth | 44100 | 50 % | -32.02 |
| warmth | 44100 | 75 % | -26.97 |
| warmth | 44100 | 100 % | -24.39 |
| harmonic | 44100 | 0 % | -287.64 |
| harmonic | 44100 | 25 % | -59.97 |
| harmonic | 44100 | 50 % | -53.42 |
| harmonic | 44100 | 75 % | -49.39 |
| harmonic | 44100 | 100 % | -46.40 |
| warmth | 48000 | 0 % | -285.63 |
| warmth | 48000 | 25 % | -43.22 |
| warmth | 48000 | 50 % | -32.01 |
| warmth | 48000 | 75 % | -26.96 |
| warmth | 48000 | 100 % | -24.37 |
| harmonic | 48000 | 0 % | -285.63 |
| harmonic | 48000 | 25 % | -59.96 |
| harmonic | 48000 | 50 % | -53.41 |
| harmonic | 48000 | 75 % | -49.38 |
| harmonic | 48000 | 100 % | -46.39 |

Die tatsächlichen mittleren EQ-Koeffizienten wurden für alle 60 Makro-/Material-/Pegelvarianten erfasst. Ihre kombinierten Kurven stehen in `messungen/applied-eq-matrix.csv` und als Rasterabbildung. Dies zeigt den EQ-Anteil einschließlich signalabhängiger Freigabe und Clarity; es ist keine lineare Übertragungsfunktion des gesamten dynamischen/nichtlinearen Plugins.
