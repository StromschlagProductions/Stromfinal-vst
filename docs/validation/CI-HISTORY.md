# Native Validierung · Entwicklungsverlauf

Der DSP-Stand ist seit c3f9788 unverändert. Die folgenden Korrekturen betreffen ausschließlich Diagnose und Testwerkzeuge:

- Erster nativer Lauf: Windows-Testhost kollidierte mit min/max-Makros aus windows.h. NOMINMAX wird vor allen System-Headern gesetzt.
- Zweiter nativer Lauf: MSVC benötigt den expliziten <string>-Include für std::to_string im Offline-Messwerkzeug. Include ergänzt.
- Windows x64 bestand danach sämtliche nativen Prozessor-/GUI-/VST3-Tests, den erhaltenen 0.1-VST3-Vergleich und pluginval Strictness 8 (Workflow 49362951617, Commit c252b95).
- Linux-DSP, Wirksamkeit, Prozessor, GUI und Sanitizer bestanden; der erste native virtuelle Mausklick wurde im VST3-Host jedoch nicht zuverlässig zugestellt. Ein eigener frischer 1280×1024-Testdesktop reproduzierte dies: diagnosticLearnStatus blieb READY, die Analyse hatte nicht begonnen. Keine stillschweigend unwirksame erfolgreiche Kalibrierung wurde akzeptiert.
- Der Host bestätigt deshalb nun LEARN-Start und Abschluss über nur lesbare Zustandsdiagnosen, hält native Klicks 80 ms, fokussiert das tatsächliche Fenster und wiederholt bei fehlender OS-Zustellung höchstens einmal. Er fordert anschließend ausdrücklich CALIBRATED und tatsächlich gelernte Parameter. Keine direkten DSP-/Button-Callbacks oder vorgetäuschten Kalibrierungen.

Der abschließende native Workflow und seine vollständigen Protokolle stehen in BUILDINFO.json bzw. den übrigen Dateien unter validation/. Historische fehlgeschlagene Läufe sind nicht als bestandene Endprüfungen gezählt.
