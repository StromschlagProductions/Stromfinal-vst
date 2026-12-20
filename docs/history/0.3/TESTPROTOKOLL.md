# Stromfinal v0.3 DEV · Testprotokoll

Technische Stabilität und messbare Veränderung sind keine klangliche Abnahme. Die STROMSCORE-Präferenzprüfung steht ausdrücklich aus.

Lokale Tests prüfen samplegenaue Neutralität/Bypass, Mono/Stereo, sechs Sample Rates und mehrere Blockgrößen, Sample-0-Impulsantwort, keine Audio-Callback-Allokationen, Kompressorgrundkennlinie, begrenzte tatsächliche GR, Auto Release, ungültige Samples, Lernfehler und abgebrochene Kalibrierung, Blockpartitionen, unveränderte Parameter-IDs, Architekturmigration 1/2→3, 32 Analysebänder und stets Null-EQ. WARMTH 0 % wird auch bei vorheriger aktiver Färbung unabhängig vom Filterzustand exakt neutral geprüft.

Die vollständige 0.2-Diagnose muss bitidentisch zum unveränderten Originalpfad sein; ausgeschaltete Stufen exakt neutral. Der neue VST3-Prozessor wird zusätzlich in einem unabhängigen Host über reale native LEARN-/FINISH-Eingaben, tatsächliche Zustandsdaten und Parameterautomation geprüft. Interne Module sind keine GUI- oder VST3-Expertenparameter.

Wirksamkeitstests fordern für ENHANCE **keinen künstlichen Mindestunterschied**. Sie prüfen stattdessen Null-EQ, maximal 3 dB tatsächliche GR bei 100 %, maximal 1,5 dB bei 50 %, pegelkonsistente Kalibrierung nach erneutem Lernen und bewusste Neutralität bei ungeeigneter/musikalisch nicht begründbarer Korrektur. Technische Farbmessungen dokumentieren geraden/ungeraden Anteil, Grundtonänderung, IMD und unerklärte Spektralbins bei 44,1/48 kHz, nominalem Referenzpegel und Überlast. Kein globaler Aliasfreiheits- oder Qualitätsbeweis aus einem endlichen Raster.

ASan/UBSan, native Prozessor-/GUI-Tests und pluginval Strictness 8 unter Windows und Linux sind Bestandteil der abschließenden Buildvalidierung. Die vollständigen Endprotokolle und Buildzuordnung werden mit den DEV-Paketen konsolidiert.

## Abschließende native Buildvalidierung

[Workflow 49617480267](https://github.com/StromschlagProductions/Stromfinal-vst/actions/runs/49617480267), Produktionsquellen **57a00626d2e3f091304b09d89e4d0bb3e9724e17**, 15.12.2026 UTC: sämtliche Jobs erfolgreich.

| Prüfung | Ergebnis |
|---|---|
| Windows x64, native CTest | 6/6: DSP, Effects, LegacyIntegrity, Processor, VST3Native, VST3Orchestra |
| Linux, native CTest | 7/7, zusätzlich ProcessorSanitizers |
| ASan/UBSan | 3/3 portable Tests erfolgreich; zusätzlicher nativer Prozessor-/GUI-Lauf erfolgreich |
| pluginval 1.0.4 Strictness 8 | Windows und Linux SUCCESS |
| Erhaltener 0.2-Windows-VST3 im unabhängigen Host | erfolgreich; unveränderte Binärdatei |
| Zustände / IDs | unverändert vier Parameter; alte Architekturen 1/2 verlangen erneutes Lernen; Architektur 3 mit Null-EQ |
| Native Latenz | 0 Samples gemeldet; neutraler/aktiver Impuls beginnt bei Sample 0 |
| Historische Stufentrennung | 1.383.424 Einzelprüfungen, vollständiger Pfad bitidentisch, ausgeschalteter Pfad exakt neutral |
| DSP | 2.247.078 Einzelprüfungen |
| Neue Effekt-/Neutralitätsprüfungen | 6.168.421 Einzelprüfungen, ohne erzwungenen Mindestunterschied für ENHANCE |
| Prozessor / GUI | 13.031 Einzelprüfungen je nativem Lauf |
| Farbspektren | 224 kohärente Fälle bei 44,1/48 kHz, nominal und +6/+12 dB Überlast |
| Musik-A/B | drei Aufnahmegruppen, vier Lernbedingungen, identische Ausschnitte; feste LUFS-Dateigains mit PCM24-Leseprüfung |
| Tatsächliches STROMSCORE | Material/Zustand fehlen; keine Hörabnahme behauptet |

Die abschließend beigelegten Screenshots stammen aus dem nativen Windows-Editor. Produktionsquellen, Fonts/Logo, Plugin-CIDs und sämtliche Bytes des nativen VST3-Bundles werden bei der Paketkonsolidierung verglichen. Diagnose-/Exportskripte und Berichte werden nach dem nativen Build finalisiert; sie ändern den Plugin-Binärstand nicht. Buildzuordnung und Einzeldateihashes in BUILDINFO.json / validation/DELIVERY-CHECKS.json; Archiv-SHA256 separat in downloads/SHA256SUMS-0.3.txt.

Das konkrete lokale STROMSCORE-Vergleichswerkzeug wurde mit dem rechtmäßig lizenzierten Referenzfixture und einem tatsächlichen 0.2-Zustand geprüft: vollständige native-rate PCM24-WAVs, feste LUFS-Anpassung mit Leseprüfung, gespeicherte Makro-/Output-/Bypass-Reproduktion und Output-only-Kontrolle. Dies war ausdrücklich **kein** Test mit der noch fehlenden STROMSCORE-Musik.

Die native Musikfixture ist hochdynamisch: −35 und −25 dBFS RMS sind ohne Übersteuerung prüfbar; −18/−12 dBFS RMS würden die Originalspitzen über 0 dBFS heben und wurden deshalb für dieses Musiksignal ausgelassen. Das synthetische, kontrollierte Signal deckt alle vier Pegel nach jeweils neuem Lernen ab. Die beiden Musikpegel zeigen gleiche kompressionsbezogene Differenzen und gleiche WARMTH-Differenzen nach Skalierung; das beweist Pegelkonsistenz für diese Fixture, keine universelle Klangqualität.

Das vollständige ausgelieferte Quellarchiv wurde in ein leeres Verzeichnis entpackt, unabhängig konfiguriert und im portablen Modus neu gebaut. CTest: 3/3 erfolgreich (DSP, Effects, LegacyIntegrity). ZIP-CRC aller vier Auslieferungsarchive fehlerfrei. Windows-PE ist AMD64; keine externe MSVC-Laufzeit-DLL erforderlich. Eingebettete Schrift/Logo, stabile Klassen-IDs und alle 4.258 gepinnten JUCE-Quelldateien geprüft.
