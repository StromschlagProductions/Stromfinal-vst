# STROMFINAL – Zero Latency Mix Finalizer

VST3-Plugin für die Summe: Es hört sich die Musik an, gleicht den Klang an die gewählte Stilrichtung an und macht sie offener, wärmer, breiter, dichter und lauter. Dabei entsteht keine zusätzliche Verzögerung, es läuft also auch live und beim Einspielen mit.

**⬇ Download (Windows · VST3):** https://github.com/StromschlagProductions/Stromfinal-vst/releases/latest

![Stromfinal](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.1/Stromfinal-v1.1-100.png)

## Was Stromfinal kann

- **0 Samples Latenz**, tatsächlich und gemeldet. Kein Vorausschauen, kein verzögerter Signalanteil.
- **Analysiert von selbst**, sobald Musik läuft: nach 8 Sekunden steht ein erstes Profil, in der ersten Minute wird es verfeinert. Pausen und Grundrauschen zählen nicht mit. Mit LEARN MIX lässt sich gezielt eine Stelle lernen.
- **STYLE** gibt die Klangrichtung vor: ORCHESTRAL, ACOUSTIC, POP, ROCK oder SPEECH. AUTO erkennt sie selbst. Umschalten geht jederzeit ohne neues Lernen.
- **Vier Regler**, jeder bei 0 ganz aus. Stehen alle auf 0, kommt das Signal unverändert heraus.
- **Passt sich der Aufnahme an:** Dumpfe Aufnahmen bekommen mehr Glanz als helle, schmale mehr Breite als breite, leise mehr Lautheit als fertig laute.
- **Zeigt, was passiert:** Zielbereich, Eingangsspektrum und angewendete Klangkurve mit Werten in dB, dazu Pegelabsenkung und Make-up.
- **Spitzenschutz am Ausgang:** hält die Samplespitzen unter −0,5 dBFS.
- Alle Regler automatisierbar, Fenstergröße 75–200 %, wird mit dem Projekt gespeichert.

## Regler

| Regler | Wirkung |
|---|---|
| **ENHANCE** | Zieht den Klang in den Zielbereich des Stils und fügt Höhenglanz, Wärme durch neue Obertöne und Stereobreite hinzu. Die Lautstärke bleibt etwa gleich. |
| **DYNAMICS** | Buskompression, dazu getrennte Verdichtung von Bass, Mitten und Höhen. Leise Details kommen nach vorn. Das MAKE-UP holt die weggeregelte Lautstärke von selbst zurück. |
| **LOUDNESS** | Macht das Ergebnis lauter und fängt die Spitzen ab. |
| **OUTPUT** | Ausgangspegel, −24 bis +24 dB. |
| **STYLE** | Zielklang, AUTO oder von Hand. |
| **BYPASS** | Umgeht alles, auch OUTPUT. |

Neben dem Ausgangspegel steht **LIMIT**, sobald Spitzen abgefangen werden.

## So geht es am schnellsten

1. Plugin als letztes auf die Summe legen und die Musik laufen lassen, am besten eine laute, typische Stelle.
2. Warten, bis der Stil angezeigt wird. Passt er nicht, unter STYLE einen anderen wählen.
3. Mit den Vorgabewerten anfangen und nach Gehör nachregeln. 30 bis 60 % sind meist ein guter Bereich, 100 % ist absichtlich sehr deutlich.

## Hinweise

- Je mehr LOUDNESS, desto kleiner wird der Abstand zwischen leisen und lauten Stellen. Bei Musik mit großem Bogen lieber sparsam einsetzen.
- Bei hohen Werten wird auch vorhandenes Rauschen hörbarer.
- Der Spitzenschutz begrenzt Samplespitzen. Zwischen den Samples können Spitzen darüber liegen, bei sehr hellem Material und hohen Werten auch deutlich. Für eine fertige Veröffentlichung gehört dahinter ein True-Peak-Limiter.
- Einzelne Instrumente kann Stromfinal nicht aus einem fertigen Mix herauslösen.

## Installation (Windows)

1. Über den Download-Link oben das ZIP `Stromfinal-…-Windows-x64-VST3.zip` laden.
2. ZIP entpacken und den **ganzen Ordner** `Stromfinal.vst3` nach `C:\Program Files\Common Files\VST3` kopieren.
3. DAW neu starten bzw. Plugins neu scannen.

Mehr dazu: [Installation](https://github.com/StromschlagProductions/Stromfinal-vst/blob/v1.1/docs/INSTALLATION.md) · [Upgrade](https://github.com/StromschlagProductions/Stromfinal-vst/blob/v1.1/docs/UPGRADE.md) · [Technik](https://github.com/StromschlagProductions/Stromfinal-vst/blob/v1.1/docs/TECHNIK.md)

## Versionen

- **1.1** – ENHANCE wirkt jetzt deutlich hörbar: Zielklang je Stil, dazu Glanz, Wärme und Breite. DYNAMICS verdichtet stärker und gleicht die Lautstärke selbst aus. Neuer Regler LOUDNESS, neue Auswahl STYLE, neuer Spitzenschutz. Zuverlässigere Analyse. Die Anzeige nennt Klangänderung und Make-up in dB. [Release-Hinweise](https://github.com/StromschlagProductions/Stromfinal-vst/releases/tag/v1.1).
- **1.0** – Erste offizielle Version. [Release-Hinweise](https://github.com/StromschlagProductions/Stromfinal-vst/releases/tag/v1.0).

## Qualität und Prüfung

Wenige Regler heißen nicht, dass wenig dahintersteckt. Vor jeder Veröffentlichung laufen automatisch:

- **pluginval, Stufe 8**, unter Windows und Linux: laden, Abtastraten und Puffergrößen wechseln, Einstellungen speichern und laden, alle Regler mit Zufallswerten.
- **Tests der Klangberechnung**, zusätzlich mit Speicher- und Fehlerprüfern: Latenz, Wirkung jedes Reglers an echter Musik, Spitzenschutz, Projekte aus älteren Versionen.
- **Echtzeitsicher:** Während der Wiedergabe wird kein Speicher angefordert und nirgends gewartet.

Testprotokoll, Prüfsummen und der vollständige Quellcode liegen bei jedem Release.

Quellcode bauen: CMake ab 3.22, C++17, unter Windows Visual Studio 2022. `cmake -S . -B build -A x64`, dann `cmake --build build --config Release`. Der aktuelle Quellcode liegt im Tag [v1.1](https://github.com/StromschlagProductions/Stromfinal-vst/tree/v1.1), der Standardbranch enthält ältere Entwicklungsstände. Gebaut mit [JUCE](https://juce.com) 8, Lizenz AGPL-3.0. Stromfinal gehört zur LIVE SERIES und ist nicht Teil des Hörspiel-Bundles.

*Stromfinal soll das Mischen nicht ersetzen und auch nicht das Lernen, was einen Mix ausgewogen macht. Ich bin dankbar, dass ich diesen Weg selbst gegangen bin. Das Plugin soll nur die technische Umsetzung am Ende einfacher machen.*

– Lars Eickstädt, Stromschlag Audio
