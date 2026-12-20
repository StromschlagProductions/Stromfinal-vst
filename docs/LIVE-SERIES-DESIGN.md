# LIVE SERIES · Designsystem 1.5 · Referenz Stromclip v1.0

Verbindlich für **Stromclip, Stromvoice, Stromspacer und Stromfinal**. Plugin-Auswahl, Metadaten, Bundle-/Dateinamen und Downloads verwenden diese normale Schreibweise. Innerhalb des GUI darf der Produktname weiterhin als STROMCLIP, STROMVOICE, STROMSPACER bzw. STROMFINAL gesetzt werden. Bestehende technische IDs werden bei rein visuellen Änderungen niemals neu vergeben.

Die goldene und gedämpft grüne Farbgebung bleibt unverändert. Das originale Herstellerlogo bleibt eine eigenständige Marke neben dem Produktsymbol. Bei vorhandenem Original-Logo entfällt ein zusätzlicher ausgeschriebener Herstellerschriftzug im Kopf.

| Rolle | HEX | Verwendung |
|---|---|---|
| Gehäuse | #15191E | Grundfläche |
| Display | #090D11 | Signalmonitor und Statusfelder |
| Bedienelement | #272D34 | Knöpfe, Taster und inaktive Balken |
| Gold | #E0AA5A | Position, Produktsymbol, Ceiling |
| Aktive Auswahl | #76542C | Auswahlflächen künftiger Serienprodukte |
| Signalgrün | #77C4A2 | Ausgangshüllkurve |
| Statusgrün | #79D5A0 | Latenzstatus |
| Dynamik / Clip | #D6A057 | Aktivitätswert und Balken |
| Sekundärtext | #AAB4BE | Einheiten und Erläuterung |
| Haupttext | #EEEEEE | Produktname und Bedienelemente |
| Rahmen | #39434D | Trennung, Displayraster, Kanten |
| Analoge Fläche | #C6B99B | Reserve für künftige analoge Instrumente |
| Eingang Graublau | #8296A8 | Eingangshüllkurve; ergänzende Serienfarbe |


## Kompakte Grundfläche und Header

Stromclip 1.0: 660 × 660 statt 900 × 660 logische Pixel (26,7 % schmaler, gleiche Höhe). Kein horizontales Stauchen: Monitor, Regler, Aktivität und Status wurden neu angeordnet. Außenabstand 24 px, Displayradius 9 px, Rahmen 1 px.

Kopf bis y=132: unverändertes 85-px-Herstellerlogo links; goldenes audio-waveform-Symbol und 38-px-Produkttitel höher angeordnet und auf die vertikale Logomitte ausgerichtet. Rechts gut lesbarer Zero-Latency-Status. Kein redundanter Herstellertext oberhalb des Titels. Untertitel 14 px. Fußzeile nur LIVE SERIES, Produktversion und Format; keine zusätzliche Herstellernennung.

Monitor y=144…378, darunter zwei Drehregler und rechts Clip Activity. Maximalwert und RESET y=580…625, Fußzeile ab y=631. Der Monitor benötigt keine volle Breitwanddarstellung. Eingang bleibt Graublau, Ausgang Grün, positive/negative Ceiling Gold. Bei niedriger Ceiling halten kurze goldene Hinweislinien die +/−-Zeichen getrennt und lesbar.

## Verbindliche Produktschrift

**Selawik Bold 1.01** ist die feste Produktschrift für **Stromclip, Stromvoice, Stromspacer und Stromfinal**. Ausschließlich aus `Assets/fonts/selawkb.ttf` einbetten, echter Bold-Schnitt, keine OS-Ersatzschrift und keine synthetische Fettung. `live::productFont(38)` / `live::FontRole::productTitle` verwenden. Das große I hat keine horizontalen Querbalken. Stromclip behält 38 logische Pixel, Rechteck und Mittelachse; Haupttext #EEEEEE und goldene Akzente #E0AA5A bleiben unverändert.

Die Referenz-Repositories legen nur JUCE Sans Serif Bold fest und enthalten keine eigene Schriftdatei. Nach Prüfung der Homepage wurde Selawik ausdrücklich als offene Annäherung an Segoe UI unter Windows freigegeben. Keine Behauptung einer identischen ursprünglichen Referenzfamilie. [Recherche und Entscheidung](PRODUKTTYPOGRAFIE.md), [Herkunft/Hashes](../Assets/fonts/ORIGIN.md), vollständige [SIL-OFL-1.1](../Assets/fonts/OFL.txt) verbindlich mit übernehmen. Die übrigen funktionalen Schriftrollen bleiben unverändert.

## Lesbarkeit

Funktionale Beschriftungen grundsätzlich 14–15 logische Pixel bei Standardgröße, Monitorlegende/Einheiten mindestens 13, sekundäre technische Hinweise und Footer 12,5. Zahlenfelder der Regler 18 px, RESET 18 px, Maximalwert 26 px, Clip-Aktivität bis 54 px. Bei extrem langen Aktivitätszahlen wird nur dieser Zahlenwert passend verkleinert. Keine automatische Verkleinerung aller Labels, um ein ungeeignetes Layout zu kaschieren.

Serifenlose native Schrift, Hauptwerte mit hohem Kontrast. Textfelder bleiben direkt editierbar, Doppelklick auf einen Regler setzt 0 dB. Tastatur- und Hostgesten bleiben über die JUCE-Attachments erhalten. Große Lesbarkeit ist schon bei 100 % erforderlich; Zoom ergänzt sie.

## Freie Skalierung und Bildschirm-/DPI-Verhalten

Alle LIVE SERIES-Oberflächen sind über einen sichtbaren Griff frei und proportional skalierbar. Seitenverhältnis verbindlich; Inhalte werden gemeinsam skaliert, nicht nur Fenster oder einzelne Schriftgrößen. Stromclip 1.0 verwendet 75–200 % (495–1320 Pixel). Die größere Mindestskalierung gegenüber den 50 % älterer Produkte ist eine bewusste Lesbarkeitsentscheidung.

Eigene Inhaltsfläche mit gleichmäßigem AffineTransform, unangetastete Host-Skalierung, Vektor-/Schriftrendering in Zielauflösung. Fenstergröße als Nichtparameterzustand speichern, bei erneutem Öffnen und Projekt-Recall wiederherstellen und auf kleinere logische Arbeitsflächen begrenzen. Der native Resize-Griff bleibt logisch 18 px groß und wird durch die OS-/Host-DPI-Skalierung mit abgebildet. Das originale Logo wird nicht ersetzt oder nachgezeichnet; seine Rasterauflösung bleibt erhalten.

## Gemeinsame Produktsymbole und Komponenten

| Produkt | Lucide-Bezug |
|---|---|
| Stromclip | audio-waveform |
| Stromvoice | mic |
| Stromspacer | audio-lines |
| Stromfinal | sliders-horizontal |

Symbole bleiben Gold und ersetzen niemals das Herstellerlogo. ISC-Lizenz in Assets/LUCIDE-LICENSE beibehalten. In Stromclip sind nur das zugehörige Produktsymbol und seine zwei Klangregler sichtbar.

Source/LiveSeries.h zentralisiert Palette, Schriftrollen, Caption-Datensätze, Panels, Rotary-Look und Resize-Griff. Source/EditorGeometry.h definiert Grundmaß, Grenzen und Bildschirm-Fitting. Die Audio-Engine ist davon unabhängig. Die tatsächlichen Caption-Rechtecke und verwendeten Schriftmaße dienen zugleich den GUI-Prüfungen auf Überlappungen und abgeschnittene Texte. Künftige Produkte übernehmen die Regeln, nicht zwangsläufig das quadratische Stromclip-Layout.


## Verbindlicher Referenzstand und Produktfamilie

Finale Referenz: [Stromclip v1.0](https://github.com/StromschlagProductions/Stromclip-vst/tree/v1.0). Die vier Produkte bleiben eigenständig und erhalten jeweils ein eigenes Repository. Eine spätere gemeinsame Homepage-Präsentation erfolgt außerhalb des vorhandenen Bundles und ist nicht Bestandteil dieses Releases.

| Produkt | Untertitel | Symbol |
|---|---|---|
| Stromclip | Zero Latency Peak Clipper | audio-waveform |
| Stromvoice | Zero Latency Narrator Channel | mic |
| Stromspacer | Intelligent Dialogue Unmasking | audio-lines |
| Stromfinal | Zero Latency Mix Finalizer | sliders-horizontal |

**ZERO LATENCY · INTELLIGENT PROCESSING · SIMPLE CONTROL** gilt als gemeinsame Produktphilosophie. Diese Tabelle beschreibt Referenzen für spätere Aufträge; die drei weiteren Plugins sind hier nicht implementiert.

## Gemeinsame Mittelachse und Zero-Latency-Feld

Logo, Produktsymbol, Titel und Statusfeld liegen auf einer gemeinsamen horizontalen Mittelachse. In Stromclip: Logo y=25, Höhe 85, Achse **y=67,5**. Das 170×64 große Statusfeld liegt deshalb bei **y=35,5**, sein Zentrum ebenfalls bei 67,5. Der Untertitel ist ausdrücklich kein Bezug für diese Ausrichtung.

`live::ZeroLatencyBadge` in Source/LiveSeries.h liefert Geometrie, Rahmen, Statuspunkt und die beiden Caption-Datensätze. Inhalt unverändert: ZERO LATENCY und 0 SAMPLES / 0.00 ms. Die Schnittstelle nimmt die rechte Kante und die Mittelachse des jeweiligen Headers entgegen. Das Feld darf nur verwendet werden, wenn tatsächliche und gemeldete Verarbeitungslatenz nachweislich 0 Samples sind.

Die vier originalen Lucide-SVGs liegen mit festgehaltener Herkunft in Assets/icons/. Stromclip behält seinen bestehenden nativen Wellenformzeichner; spätere Produkte können die passende SVG-Datei direkt übernehmen. Lizenzhinweise bleiben Bestandteil jedes Quell- und Binärpakets.

Konkrete APIs, Kopierumfang und Beispielcode: [GUI-Wiederverwendung](LIVE-SERIES-GUI-REUSE.md). Neue Umgebungen übernehmen diese Dateien vom Release-Tag v1.0 und verwenden die veröffentlichten nativen Screenshots als visuelle Referenz. Kein separates Designsystem-Repository erforderlich.

## Verbindlicher Versionsstandard für offizielle Releases

Alle vier Produkte verwenden ein kleines v ohne Leerzeichen vor der öffentlichen Versionsnummer: **LIVE SERIES · v1.0 · VST3**. Entwicklungsstände tragen **v0.1 DEV**, **v0.2 DEV** usw. Dieser Release-Abschluss übernimmt den vorhandenen Look, das Original-Logo, Selawik Bold und die bestehende Palette unverändert.

## Verbindliche Download-Paketierung für Folgereleases

Das einzelne Windows-VST3-ZIP enthält **ausschließlich `<Produkt>.vst3/`**, ohne lose Dokumentation, Assets, Prüfnachweise oder Lizenzordner daneben. Pflichtlizenzen innerhalb des Bundles unter `Contents/Resources/Licenses/`; Source und Dokumentation bleiben vollständig im separaten Source-Archiv. Paketwerkzeuge und Archiv-Gates vor dem nächsten Release entsprechend anpassen. Vorhandene v1.0-Tags und Release-Assets bleiben unverändert. [Vollständiger Paketstandard](PAKETIERUNG.md).
