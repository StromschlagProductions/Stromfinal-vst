# Praktische Abnahme in Studio One Pro 8

Diese Prüfung wurde hier nicht durchgeführt. Sie dient der vorgesehenen Abnahme mit den tatsächlichen STROMSCORE-/Spitfire-Instrumenten des Auftraggebers. Nach DEV-Auslieferung ruht die Entwicklung bis zu dieser Rückmeldung.

## Vorbereitung

Ein Projektduplikat mit ausreichend Ausgangsreserve verwenden. Stromfinal auf den gemeinsamen Musikbus legen. Für die isolierte Beurteilung vorerst zusätzliche Summen-Maximizer oder Kompressoren umgehen. Soll Stromclip nachgeschaltet werden, beide Geräte getrennt beurteilen.

## Technischer Kurztest

- Pluginname **Stromfinal**, Fußzeile **LIVE SERIES · v0.1 DEV · VST3**, Host-Latenz 0 Samples.
- ENHANCE=0, WARMTH=0, OUTPUT=0 dB: nach 40 ms Glättung neutraler Durchgang. Vollständigen BYPASS einschließlich OUTPUT prüfen.
- Fenster am sichtbaren Griff verkleinern/vergrößern. Projekt speichern, schließen und erneut öffnen: Größe und Einstellungen bleiben erhalten.
- OUTPUT anheben und Übersteuerungswarnung beobachten. Es darf keine absolute Pegelbegrenzung erwartet werden.

## Musikalischer Durchlauf

Zunächst die Werkseinstellungen 50 % ENHANCE, 20 % WARMTH und 0 dB OUTPUT mit ruhigen Streicherflächen, Flöten/Celli, mittlerer Intensität und einer dichten dramatischen Passage hören. Auf Transienten, Raumtiefe, Streichercharakter, Flötenschärfe und Basskontrolle achten. Ruhige Passagen müssen ihren Abstand zu den dramatischen Abschnitten behalten.

Danach LEARN MIX aktivieren und diese wechselnden Intensitäten zusammenhängend für mindestens 30 Sekunden gültiges Musiksignal abspielen. Der Status wechselt zu CALIBRATED. Bei ungeeignetem oder übersteuertem Material erneut mit gültigem Material beginnen; ein fehlgeschlagener Lauf darf die vorherige Kalibrierung nicht ersetzen. CANCEL und RESET bei Bedarf separat prüfen.

Mit BYPASS vergleichen und OUTPUT für die bearbeitete Seite manuell auf möglichst gleichen Lautheitseindruck abstimmen. Eine bloße Pegelanhebung ist kein Qualitätsgewinn. Kleine ENHANCE-/WARMTH-Werte ebenfalls beurteilen; eine subtile Einstellung darf der hohen Intensität vorzuziehen sein. Der Höhen-Exciter ist bewusst deaktiviert.

## Rückmeldung

Für jede Auffälligkeit hilfreich: Windows-Version, Studio-One-Version, Samplerate, Audioblockgröße, Mono/Stereo, drei Reglerwerte, LEARN-Status, betroffene musikalische Passage und ein reproduzierbarer Ablauf. Klangurteil und technische Fehler getrennt notieren. Es wird keine exakte SSL-/Townhouse-Emulation versprochen.
