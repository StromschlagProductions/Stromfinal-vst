# Stromfinal v0.3 DEV · Testprotokoll

Technische Stabilität und messbare Veränderung sind keine klangliche Abnahme. Die STROMSCORE-Präferenzprüfung steht ausdrücklich aus.

Lokale Tests prüfen samplegenaue Neutralität/Bypass, Mono/Stereo, sechs Sample Rates und mehrere Blockgrößen, Sample-0-Impulsantwort, keine Audio-Callback-Allokationen, Kompressorgrundkennlinie, begrenzte tatsächliche GR, Auto Release, ungültige Samples, Lernfehler und abgebrochene Kalibrierung, Blockpartitionen, unveränderte Parameter-IDs, Architekturmigration 1/2→3, 32 Analysebänder und stets Null-EQ. WARMTH 0 % wird auch bei vorheriger aktiver Färbung unabhängig vom Filterzustand exakt neutral geprüft.

Die vollständige 0.2-Diagnose muss bitidentisch zum unveränderten Originalpfad sein; ausgeschaltete Stufen exakt neutral. Der neue VST3-Prozessor wird zusätzlich in einem unabhängigen Host über reale native LEARN-/FINISH-Eingaben, tatsächliche Zustandsdaten und Parameterautomation geprüft. Interne Module sind keine GUI- oder VST3-Expertenparameter.

Wirksamkeitstests fordern für ENHANCE **keinen künstlichen Mindestunterschied**. Sie prüfen stattdessen Null-EQ, maximal 3 dB tatsächliche GR bei 100 %, maximal 1,5 dB bei 50 %, pegelkonsistente Kalibrierung nach erneutem Lernen und bewusste Neutralität bei ungeeigneter/musikalisch nicht begründbarer Korrektur. Technische Farbmessungen dokumentieren geraden/ungeraden Anteil, Grundtonänderung, IMD und unerklärte Spektralbins bei 44,1/48 kHz, nominalem Referenzpegel und Überlast. Kein globaler Aliasfreiheits- oder Qualitätsbeweis aus einem endlichen Raster.

ASan/UBSan, native Prozessor-/GUI-Tests und pluginval Strictness 8 unter Windows und Linux sind Bestandteil der abschließenden Buildvalidierung. Die vollständigen Endprotokolle und Buildzuordnung werden mit den DEV-Paketen konsolidiert.
