# Stromfinal 1.1 · Teststand

- **STYLE:** AUTO, ORCHESTRAL, ACOUSTIC, POP, ROCK, SPEECH. Jeder Stil hat einen Zielverlauf mit Toleranzbereich (`Source/Style.h`). ORCHESTRAL beruht auf gemessenen Orchesteraufnahmen, etwas geöffnet; ACOUSTIC, POP und ROCK auf veröffentlichten Langzeitspektren; SPEECH auf gemessenen Sprechern. Das sind Arbeitsziele, keine Definition von gutem Klang.
- **ENHANCE** gleicht das gelernte Spektrum mit dem Zielbereich ab: sechs vorhandene Filter, regularisierte Anpassung, höchstens +6/−7 dB je Band und 8 dB gesamt. Innerhalb des Bereichs keine Korrektur. Fehlende Register und Soloquellen werden nicht aufgefüllt. Fester Lautheitsausgleich.
- **DYNAMICS:** Schwelle sinkt ab 20 % Reglerweg um bis zu 6 dB; Pegelausgleich 95 %.
- **Spitzenschutz** am Ausgang: Knie −2 dBFS, Samplespitzen unter −0,5 dBFS, ohne Lookahead, kein True-Peak-Limiter. Alles auf 0 bleibt bitgenau.
- **Analyse:** Material unter −50 dBFS RMS zählt nicht, Pausen werden relativ ausgeblendet, Übersteuerungen verwerfen die Analyse nicht. Die Automatik übernimmt nach 8 s ein erstes Profil und verfeinert es bei 20, 40 und 60 s.
- **Projekte:** Vor Abschluss der Analyse gespeicherte Projekte analysieren nach dem Laden weiter. Gespeicherte Profile gelten ab dem ersten Block. Gelernte v1.0-Profile bleiben bis zum nächsten LEARN unverändert (Architektur 4). Schema 5; v1.0 lädt mit 1.1 gespeicherte Zustände nicht.
