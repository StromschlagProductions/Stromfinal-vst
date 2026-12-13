# Stromfinal 0.1 DEV

**Zero Latency Mix Finalizer · Stromschlag Audio · LIVE SERIES**

Eigenständiges JUCE-VST3 für Mono- und Stereo-Musikbusse. Drei Regler, lokale Kalibrierung, kausale Minimum-Phase-Filter und eigenständige stereo-gekoppelte VCA-Kompression. Keine offizielle Veröffentlichung. Die musikalische Abnahme in Studio One Pro 8 steht aus.

## DEV-Downloads

- [Windows x64 VST3](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.1/downloads/Stromfinal-0.1-DEV-Windows-x64-VST3.zip)
- [Vollständiger Quellcode einschließlich JUCE](https://github.com/StromschlagProductions/Stromfinal-vst/raw/refs/heads/dev/0.1/downloads/Stromfinal-0.1-DEV-Source.zip)
- [SHA256-Prüfsummen](downloads/SHA256SUMS.txt) · [Testprotokoll](docs/TESTPROTOKOLL.md) · [Installationsanleitung](docs/INSTALLATION.md)

Die GUI-Fußzeile zeigt verbindlich **LIVE SERIES · v0.1 DEV · VST3**. Verwendete Designreferenz: offizielles Stromclip `v1.0`, Commit `1dbd5a908664a2178f76e49331c991c08dc03e85`, einschließlich unveränderter eingebetteter Selawik Bold und Lizenzhinweise. Stromclip selbst wurde nicht verändert.

## Bedienung und Installation

Windows x64: DAW schließen, das vollständige Verzeichnis `Stromfinal.vst3` aus dem DEV-Paket nach `C:\Program Files\Common Files\VST3\` kopieren. Keine bestehende Installation anderer Plugins ersetzen. Studio One neu starten und Plugins suchen lassen. Das Plugin heißt **Stromfinal**. Zum Entfernen ausschließlich dieses Verzeichnis löschen.

- **ENHANCE 0–100 %**, Standard 50 %: konservative Tonkorrektur, langsame Clarity-Absenkungen und British Glue. Die Kennlinie `e × (0,6 + 0,4e)` begrenzt mittlere Intensitäten.
- **WARMTH 0–100 %**, Standard 20 %: dezente bandbegrenzte Sättigung im Körperbereich. Kein Rauschen, Brummen, Übersprechen oder Wow/Flutter.
- **OUTPUT −24…+24 dB**, Standard 0 dB: manuelle Verstärkung. Ausgang darf 0 dBFS überschreiten. Die Warnung hält drei Sekunden. Für Spitzenbegrenzung Stromclip nachschalten.
- **LEARN MIX**: repräsentatives Musikmaterial mit ruhigen, mittleren und dichten Passagen abspielen. Automatischer Abschluss nach 30 Sekunden gültigem Signal; Stille verlängert die Analyse bis 60 Sekunden. **FINISH** erlaubt einen früheren Abschluss ab 10 Sekunden Nutzsignal. Unter 10 Sekunden bleiben die bisherigen Einstellungen erhalten.
- **CANCEL** bricht ab, **RESET** setzt nur die Kalibrierung zurück. Regler bleiben unverändert.
- **BYPASS** vergleicht mit dem vollständig unbearbeiteten Eingang einschließlich Umgehung von OUTPUT. Kurze Überblendung verhindert Schaltgeräusche. Es gibt keine automatische Pegelnachführung; für Hörvergleiche manuell auf gleiche Lautheit achten.
- Reglerwerte sind editierbar, Doppelklick stellt den jeweiligen Standard wieder her. Resize-Griff unten rechts; regulär 75–200 %. Auf kleineren Bildschirmen wird weiter eingepasst. Größe und Kalibrierung werden mit dem DAW-Projekt gespeichert.

Die Werkseinstellungen funktionieren ohne LEARN MIX. Ein fehlgeschlagener, übersteuerter oder abgebrochener Durchlauf ersetzt keine gültige Kalibrierung. Es werden ausschließlich Merkmale und Parameter gespeichert, keine Audioaufnahmen. Keine Netzwerk- oder Cloudanalyse.

## Anzeigen

Das graublaue Diagramm zeigt die gemessene Energie von sechs kausalen Analysebändern, kein hochauflösendes FFT-Spektrum. Die linke Achse gibt Bandenergie in dBFS an. Die goldene Kurve zeigt den kombinierten Frequenzgang der angewendeten Tonal-/Clarity-Filter, rechte Achse dB. Das cremefarbene Instrument zeigt die tatsächliche, geglättete Kompressor-Gain-Reduction. Ausgangsmeter zeigen digitale Sample Peaks, keine True Peaks.

## Bauen

CMake ≥3.22, C++17, unter Windows Visual Studio 2022 x64. JUCE 8.0.9 wird per geprüftem Archiv geladen; das vollständige Quellpaket enthält diesen Stand bereits unter `third_party/JUCE`.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure -V
```

Linux: Abhängigkeiten siehe `.github/workflows/dev.yml`; `-A x64` weglassen, `-DCMAKE_BUILD_TYPE=Release` ergänzen. Ausgabe: `build/Stromfinal_artefacts/Release/VST3/Stromfinal.vst3`. Keine automatische Plugin-Installation. Portable DSP-Tests: `-DAUDIO_DSP_ONLY=ON`; Sanitizer: zusätzlich `-DSTROMFINAL_SANITIZERS=ON`.

Technik, Messungen, Herkunft und verbleibende Grenzen stehen unter `docs/`. Der Höhen-Exciter ist in dieser DEV-Version deaktiviert. Zielcharakteristik und Kompressor sind eigenständige heuristische Entwicklungen; keine Behauptung einer exakten SSL-/Townhouse-Emulation oder empirisch optimierten Orchesterkurve.

Lizenz: AGPL-3.0-only; JUCE, VST3, Lucide und Markenhinweise siehe `LICENSE`, `THIRD_PARTY.md` und beigefügten JUCE-Quellbaum. Nach DEV-Auslieferung Entwicklungsstopp bis zur praktischen Abnahme.
