# Stromfinal 1.1 · Technik

Signalweg: Eingang → Korrektur-EQ → Veredelung (ENHANCE) → Buskompression, Bandverdichtung und Make-up (DYNAMICS) → Lautheitsstufe (LOUDNESS) → OUTPUT → Spitzenschutz. Alles kausal und Sample für Sample: kein Lookahead, keine Verzögerung, minimalphasige Filter. Stehen ENHANCE, DYNAMICS, LOUDNESS und OUTPUT auf 0, ist der Ausgang bitgleich mit dem Eingang.

## Analyse

32 logarithmische Bänder von 35 Hz bis 18 kHz in 100-ms-Fenstern, dazu Pegel, Detektorpegel und Seitenanteil. Material unter −50 dBFS RMS und Stellen mehr als 20 dB unter dem Mittel zählen nicht. Die Automatik übernimmt nach 8 s Musik ein erstes Profil und verfeinert es bei 20, 40 und 60 s. LEARN MIX endet bei gleichmäßigem Material nach 8 s, sonst spätestens nach 30 s Musik oder 60 s insgesamt. Einzelne Übersteuerungen verwerfen die Analyse nicht.

## STYLE und Korrektur-EQ

Jeder Stil hat einen Zielverlauf mit Toleranzbereich (`Source/Style.h`). ORCHESTRAL beruht auf gemessenen Orchesteraufnahmen, etwas geöffnet; ACOUSTIC, POP und ROCK auf veröffentlichten Langzeitspektren; SPEECH auf gemessenen Sprechern. Das sind Arbeitsziele, keine Definition von gutem Klang. AUTO unterscheidet nach Schlaganteil, Pegelbewegung, Bass und Höhen; ROCK wählt AUTO nicht.

Sechs Filter (110, 330, 1.050, 2.900, 6.200, 10.000 Hz) bringen das Spektrum in den Bereich, höchstens +6/−7 dB je Band und 8 dB gesamt. Innerhalb des Bereichs keine Korrektur. Fehlende Register und Soloquellen werden nicht aufgefüllt.

## Veredelung

Bei 100 % und mittlerem Material: Tiefen +1,9 dB (90 Hz), Mulm −1,8 dB (330 Hz), Präsenz +3,6 dB (ab 2,6 kHz), Höhen +4,4 dB (ab 8 kHz). Obertöne zweiter und dritter Ordnung aus 70–220 Hz und 2,2–6,5 kHz, pegelunabhängig dosiert. Seitensignal oberhalb 450 Hz bis +2,6 dB. Die Beträge richten sich nach dem gelernten Profil: Helles, Bassreiches und bereits Breites bekommt weniger. Ein fester, aus dem Spektrum berechneter Ausgleich hält die Lautheit ungefähr gleich.

## DYNAMICS

- **British Glue:** 2:1, 3 dB Knie, 30 ms Ansprechzeit, programmabhängiges Zurücklaufen 100–600 ms, Detektor vor dem EQ mit 80-Hz-Hochpass. Schwelle fest auf P90 des Detektors minus 5 dB, ab 20 % Reglerweg bis 2 dB tiefer.
- **Bandverdichtung:** drei Bänder (Trennung 180 Hz und 2,5 kHz), geregelt relativ zum eigenen Pegel der letzten Sekunden: bis −8 dB bei Spitzen, bis +5 dB bei leisen Details. Der große Bogen bleibt. Ausklänge und Rauschen werden nicht zusätzlich angehoben. Umgesetzt mit Shelf-Filtern, daher ohne Phasendrehung im Ruhezustand.
- **Make-up:** Mittelwert der tatsächlichen Absenkung über rund 4 s, nach Leistung gewichtet, höchstens 12 dB je Stufe. Er folgt der Absenkung, nicht dem Pegel: In Pausen steigt nichts an. Die Nadel zeigt Glue und Bandverdichtung zusammen.

## LOUDNESS und Spitzenschutz

Anhebung bei 100 % zwischen 3 und 9 dB, abhängig vom gelernten Pegel. Dahinter ein kurzer Pegelregler und eine sofort greifende, weiche Decke bei −1 dBFS. Am Ausgang der Spitzenschutz: Knie −2 dBFS, Samplespitzen unter −0,5 dBFS. Ohne Vorausschau lassen sich Spitzen zwischen den Samples nicht sicher begrenzen; bei sehr hellem Material wurden mit allen Reglern auf 100 % bis +2 dBTP gemessen. Kein Ersatz für einen True-Peak-Limiter.

## Messwerte

Orchesterausschnitt, −13,9 LUFS, alle Regler 100 %: −10,5 LUFS, Lautheitsumfang 5,6 → 3,0 LU, Höhen um 6 kHz +8,5 dB, um 13 kHz +12 dB. 21 weitere Aufnahmen (Orchester, Klavier, Pop, Elektronik, Sprache): ENHANCE allein ändert die Lautheit meist um weniger als 1 dB, im Einzelfall um 2 dB; DYNAMICS allein um −1,1 bis +1,4 dB.

## Projekte

Schema 6, Kalibrierungsarchitektur 5. Gelernte v1.0-Profile bleiben bis zum nächsten LEARN samplegleich, unterhalb des Spitzenschutzes. Gespeicherte Profile gelten ab dem ersten Block. Einzelheiten in [MIGRATION.md](MIGRATION.md).
