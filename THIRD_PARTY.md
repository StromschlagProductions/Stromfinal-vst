# Lizenzen und Herkunft

- Stromfinal-Quellcode: AGPL-3.0-only, `LICENSE`. Die übernommenen LIVE-SERIES-Komponenten von Stromclip stehen ebenfalls unter AGPL-3.0.
- JUCE 8.0.9, Commit `f72bad64d29715216226685810c5196bd0d79d77`, AGPLv3/commercial. Diese DEV-Fassung verwendet die AGPLv3-Option. Der vollständige unveränderte Quellbaum und dessen Drittanbieter-Lizenzhinweise sind im Quellpaket enthalten. Archiv-SHA256: `53c9fc200c129a62bb6227d4951f324c8253a2f6743394ea9834aca6040e8cfb`.
- VST3-Schnittstelle und SDK im JUCE-Baum: Steinberg Media Technologies; mitgelieferte Lizenztexte unverändert beachten. VST ist eine Marke der Steinberg Media Technologies GmbH.
- Lucide `sliders-horizontal`: ISC, Lucide Contributors und Feather-Herkunft; vollständiger Text in `Assets/LUCIDE-LICENSE`. Nativ gezeichnete Vektorlinien.
- Originales Herstellerlogo unverändert aus Stromclip `dev/0.2`, Commit `512f9ade9d00251dc5214506bee32f968ddf3e37`, `Assets/stromschlag-logo.png`. Dort dokumentierter Ursprung: Gale-vst `3c2242fbf2677ddc45b1d9e7865f9e4f9d69d786`, `docs/logo-dunkel.png`. Markenrechte verbleiben beim Rechteinhaber.
- `Source/LiveSeries.h` direkt aus demselben Stromclip-Stand übernommen. Skalierungsprinzip und Bildschirm-Fitting aus `EditorGeometry.h`/Editor übernommen, für ein 660×860-Layout angepasst.
- Schrift: native Sans Serif, regulär/fett wie im überprüften Stromclip-Code. Keine eingebettete Schriftdatei im geprüften `release/1.0` vorhanden; deshalb keine erfundene finale Schriftressource oder Schriftlizenz. Offene Designabhängigkeit siehe `docs/REFERENZEN.md`.
- Airwindows Logical4, Pressure4 und ButterComp2 wurden als Quellstudien untersucht. Die Quelldateien nennen MIT; es wurde **kein Airwindows-Code übernommen**. Kein fremder Dither/Noise, Hard-Clipping oder alternierendes Stereo-Verhalten integriert.
- pluginval 1.0.4 (Tracktion) dient ausschließlich als externes Prüfwerkzeug und wird nicht in das Plugin eingebunden. Python/NumPy/Matplotlib dienen der Messauswertung und sind keine Laufzeitabhängigkeiten des Plugins.
- Keine proprietären DSP-Implementierungen, Herstellerlogos oder Zielkurven übernommen. SSL, Waves, Brainworx, Studio One und weitere genannte Produkte bleiben Marken ihrer jeweiligen Rechteinhaber.
