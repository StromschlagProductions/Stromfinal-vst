# Lizenzen und Herkunft

- Stromfinal-Quellcode: AGPL-3.0-only, `LICENSE`. Die übernommenen LIVE-SERIES-Komponenten von Stromclip stehen ebenfalls unter AGPL-3.0.
- JUCE 8.0.9, Commit `f72bad64d29715216226685810c5196bd0d79d77`, AGPLv3/commercial. Diese Release-Fassung verwendet die AGPLv3-Option. Der vollständige unveränderte Quellbaum und dessen Drittanbieter-Lizenzhinweise sind im Quellpaket enthalten. Archiv-SHA256: `53c9fc200c129a62bb6227d4951f324c8253a2f6743394ea9834aca6040e8cfb`.
- VST3-Schnittstelle und SDK im JUCE-Baum: Steinberg Media Technologies; mitgelieferte Lizenztexte unverändert beachten. VST ist eine Marke der Steinberg Media Technologies GmbH.
- Lucide `sliders-horizontal`: ISC, Lucide Contributors und Feather-Herkunft; vollständiger Text in `Assets/LUCIDE-LICENSE`. Nativ gezeichnete Vektorlinien.
- Originales Herstellerlogo unverändert aus Stromclip `dev/0.2`, Commit `512f9ade9d00251dc5214506bee32f968ddf3e37`, `Assets/stromschlag-logo.png`. Dort dokumentierter Ursprung: Gale-vst `3c2242fbf2677ddc45b1d9e7865f9e4f9d69d786`, `docs/logo-dunkel.png`. Markenrechte verbleiben beim Rechteinhaber.
- `Source/LiveSeries.h` und `ProductTypography.h/.cpp` direkt und unverändert aus dem vor Auslieferung verfügbar gewordenen offiziellen Stromclip-Tag **v1.0**, Commit `1dbd5a908664a2178f76e49331c991c08dc03e85`, übernommen. Skalierungsprinzip und Bildschirm-Fitting aus `EditorGeometry.h`/Editor übernommen, für ein 660×804-Layout angepasst. Das originale Lucide-SVG und dessen Herkunftsdatei entsprechen ebenfalls diesem Referenzstand.
- Produkttitel: unverändertes Microsoft Selawik Bold 1.01, `Assets/fonts/selawkb.ttf`, SHA256 `f0db5e174a90e0956ad7d2844bdca1d5e6da92ec65b2c04e57ba9b180668c904`. Copyright 2015 Microsoft Corporation; Reserved Font Name Selawik; SIL Open Font License 1.1. Vollständige Lizenz und feste Herkunft in `Assets/fonts/OFL.txt` und `ORIGIN.md`. Einbettung ohne Schriftinstallation, echter Bold-Schnitt, kein OS-Fallback. Funktionale Beschriftungen verwenden weiterhin native Sans Serif entsprechend Stromclip.
- Airwindows Logical4, Pressure4 und ButterComp2 wurden als Quellstudien untersucht. Die Quelldateien nennen MIT; es wurde **kein Airwindows-Code übernommen**. Kein fremder Dither/Noise, Hard-Clipping oder alternierendes Stereo-Verhalten integriert.
- pluginval 1.0.4 (Tracktion) dient ausschließlich als externes Prüfwerkzeug und wird nicht in das Plugin eingebunden. Python/NumPy/Matplotlib dienen der Messauswertung und sind keine Laufzeitabhängigkeiten des Plugins.
- Keine proprietären DSP-Implementierungen, Herstellerlogos oder Zielkurven übernommen. SSL, Waves, Brainworx, Studio One und weitere genannte Produkte bleiben Marken ihrer jeweiligen Rechteinhaber.

- Orchester-Messfixture und abgeleitete Audiobeispiele: **(O) EFF Open Audio License v1.0**, keine AGPL-Audiodateien. Vollständige Zuschreibung, Original-Tags, Quellen und Lizenztext in `Tests/fixtures/AUDIO-LICENSE.md`, `ORIGINAL-AUDIO-TAGS.json` und `OAL-1.0.html`. Aufführung: Fulda Symphonic Orchestra / Simon Schindler, Beethoven Symphonie Nr. 5, 2002.

## Zusätzliche Forschungsaufnahmen in v0.3 DEV

- Vivaldi, Frühling RV 269, I/II: John Harrison (Violine), Robert Turizziani (Dirigent), Wichita State University Chamber Players, 06.02.2000. Aufnahme-Copyright John Harrison; gewählte Lizenz CC BY-SA 4.0 aus der gewährten 1.0+-Lizenz. Ableitungen bleiben entsprechend lizenziert.
- Tschaikowski, Romeo and Juliet — overture fantasy: Skidmore College Orchestra / Musopen, Januar 2008. Aufnahme ausdrücklich gemeinfrei gewidmet (PD-author), mit dokumentierter Rechtefreigabe. Musopen-Zuschreibung bleibt erhalten.
- Fulda / Beethoven bleibt (O) EFF Open Audio License v1.0; keine Gleichsetzung mit der Lizenz anderer Aufnahmen.

Vollständige Quellen, Künstler, Lizenzlinks/-texte, Originalmetadaten, Revisions-IDs und SHA256 in Tests/fixtures/corpus03 und den Audioarchiven. Verschiedene Lizenzaufnahmen bleiben getrennte Audiodateien. Die Audio-Zusammenstellung ändert weder ihre Lizenzen noch die AGPL der Software. Historische 0.2-DSP-Kopien sind ausschließlich interne AGPL-Diagnose-/Referenzwerkzeuge und werden nicht in den ausgelieferten VST3-Prozessor eingebunden.

Die Orchesterquellen und Lizenzen aus Tests/fixtures/corpus03 werden für v0.4 unverändert weiterverwendet. Historische Diagnosequellen unter tools/history03 sind Referenzmaterial und werden nicht in den ausgelieferten VST3-Prozessor eingebunden. Aktuelle Vergleichsverarbeitung und konstante Lautheitsanpassung werden als Änderungen gekennzeichnet.
