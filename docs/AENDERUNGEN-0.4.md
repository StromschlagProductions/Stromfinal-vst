# Stromfinal v0.4 DEV · Änderungen

Der neue Auftrag ersetzt die vorherige ENHANCE-/WARMTH-Aufteilung. Zwei unabhängige Hauptfunktionen sind nun vollständig im VST3 integriert:

- ENHANCE dosiert einen materialrelativen automatischen EQ mit breiten Minimum-Phase-Bells und Shelves. Keine feste 0.2-Orchester-Zielverteilung, keine Pflicht-Badewanne. Anzeige der angewandten Kurve.
- DYNAMICS dosiert den stereo-gekoppelten British-Glue-Kompressor und ein festes, kalibriertes Makeup. Größerer musikalischer Regelbereich, keine pauschale 3-dB-Begrenzung. Gleicher pre-EQ-Detektor für Lernen und Verarbeitung.
- WARMTH und absichtliche Oberton-/Sättigungserzeugung entfallen aus dem Signalweg. Keine Stereo-/Bass-Mono-Zusatzmodule.
- Eigene angehängte ID sf_dynamics. Alte WARMTH-ID bleibt ausdrücklich wirkungslos und wird niemals auf DYNAMICS gemappt. Schema/Architektur 4, alte Lernprofile verlangen erneutes Lernen; bei Migration beginnt DYNAMICS neutral.
- Einmaliges automatisches Startprofil für Sofortbedienung, gezieltes LEARN MIX, früher Abschluss bei stabilen Daten ab 8 s, manueller FINISH ab 3 s. Kein permanentes Gain-/Threshold-Nachführen.
- LIVE-SERIES-Gestaltung mit drei Reglern, Logo, Schrift, gespeicherter Skalierung, echter EQ-/GR-Anzeige und Fußzeile v0.4 DEV.
- Weiterhin 0 Samples zusätzliche und gemeldete Transportlatenz. Native Tests, Sanitizer, pluginval und reproduzierbare lautheitsangepasste Vergleiche.

Technische Messergebnisse belegen Funktion, keine gehörte Verbesserung. Hier fehlt ein direkter Abhörweg. Die konkrete STROMSCORE-Aufnahme wurde weiterhin nicht geliefert; die praktische Anwenderabnahme bleibt offen. Persönliche Quelldateien und Vergleiche bleiben lokal. Keine offizielle Veröffentlichung, keine Änderungen an Homepage, Bundle, Stromclip oder Vorversionen. Nach Auslieferung praktische Rückmeldung abwarten.
