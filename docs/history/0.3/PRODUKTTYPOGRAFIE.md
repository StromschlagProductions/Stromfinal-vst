# Produkttypografie · Recherche und verbindliche Entscheidung für 1.0

Für **Stromclip, Stromvoice, Stromspacer und Stromfinal** gilt ab dem Referenzstand Stromclip v1.0 verbindlich **Microsoft Selawik, Schnitt Bold, Version 1.01**, als unveränderte eingebettete TTF. Der Auftraggeber hat Selawik Bold ausdrücklich als Annäherung an die Windows-Homepage gewählt. Das große I ist ein einfacher senkrechter Strich ohne obere und untere Querbalken. Die ursprüngliche Kontur der eingebetteten Datei hat vier Punkte; sie wurde nicht verändert.

## Tatsächlich untersuchte Referenzen

| Repository / festgehaltener Commit | Produkttitel im tatsächlichen Quellcode | Befund |
|---|---|---|
| [Locations-vst dc93f2c](https://github.com/StromschlagProductions/Locations-vst/blob/dc93f2c43a95797d2ba6c21bd91af22507214d2c/Source/PluginEditor.cpp#L257) | `juce::FontOptions(24.0f, juce::Font::bold)` für LOCATIONS | Keine explizite Familie, keine TTF-/OTF-/WOFF-Ressource im Repository |
| [SpatialLab-vst 8272b72](https://github.com/StromschlagProductions/SpatialLab-vst/blob/8272b723b83271a56d477e8fb50035e02d44bf2c/Source/PluginEditor.cpp#L695) | `juce::FontOptions(40.0f, juce::Font::bold)` im Classic-Titel SPATIAL LAB; Texthelfer ebenfalls Bold | Keine explizite Familie, keine eingebettete Schriftdatei im Repository |
| [Homepage 10dfbd1](https://github.com/StromschlagProductions/StromschlagProductions.github.io/blob/10dfbd1e54f0d4d6a3bd852d4e8ee19f87d9157f/index.html) | `body { font-family: system-ui,-apple-system,'Segoe UI',sans-serif }`; Produkttitel `.info h3` erben die Familie, normales Browser-Bold | Keine feste Webfont für diese Titel; auf Windows üblicherweise Segoe UI, auf macOS San Francisco |

Die Referenz-PNGs in beiden Plugin-Repositories wurden ebenfalls angesehen. Ein Screenshot allein beweist jedoch keinen konkreten Fontnamen. Die JUCE-Platzhalter werden plattformabhängig aufgelöst; der untersuchte Windows-Backend-Code nennt Verdana als Sans-Standard, Linux verwendet eine Prioritätsliste installierter Familien. Deshalb wäre die Behauptung einer bereits identisch eingebetteten Referenzschrift falsch. Selawik ist die ausdrücklich freigegebene neue verbindliche Norm, keine angeblich schon in Spatial Lab oder Locations vorhandene Schriftressource.

Selawik ist Microsofts frei lizenzierte offene Alternative zu Segoe UI. Sie nähert sich der Windows-Homepage an, ist aber keine identische Segoe-UI-Datei; insbesondere Kerning und Hinting können abweichen. Eine perfekte geräteübergreifende Übereinstimmung mit der bisherigen `system-ui`-Homepage kann und soll damit nicht behauptet werden. An Homepage oder anderen Plugin-Repositories wurde nichts geändert.

## Implementierung und Lizenz

`Assets/fonts/selawkb.ttf` wird über `juce_add_binary_data` in das Plugin eingebunden. `Source/ProductTypography.cpp` erzeugt und hält die Typeface aus den Bytes, `live::productFont(38)` verwendet den echten Bold-Schnitt ohne synthetische Fettung und schaltet Font-Fallback aus. Ein Ladefehler wird nicht durch eine Systemschrift verdeckt. `live::FontRole::productTitle` kennzeichnet ausschließlich den Produkttitel in den gemeinsamen Caption-Daten; Rendering und Layoutprüfung nutzen dieselbe Schrift.

Titelhöhe 38, Titelrechteck, gemeinsame Mittelachse sowie goldene LIVE-SERIES-Palette bleiben erhalten. Alle funktionalen Beschriftungen, Wertefelder, Footer und das Zero-Latency-Feld behalten ihre bisherigen Schriftrollen. Die Produktschrift ist unabhängig von installierten OS-Schriften und benötigt keine separate Installation.

Herkunft, Archiv-/Font-Hashes und OFL-Hinweise: [Assets/fonts/ORIGIN.md](../Assets/fonts/ORIGIN.md) und [OFL.txt](../Assets/fonts/OFL.txt). Beide Release-Archive enthalten Font, Copyright und vollständige Lizenz. Die Kompatibilitätsprüfung pinnt die Fontbytes; native Prozessortests prüfen Familie/Schnitt, Höhe, deaktivierten Fallback, alle vier Produkttitel sowie die schmale I-Kontur. Native Windows-Release-Screenshots dokumentieren die tatsächliche Darstellung bei 75–200 % und 2× Pixeldichte.
