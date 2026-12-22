# Stromfinal v1.1 · tatsächliches Release-Testprotokoll

Getesteter Produkt-Commit: `2579d8e5c8e29a3e85ddb590f9aa85b216deba98`. Abgenommene Grundlage: `dev/1.1` / `37fe08a8ef907814fc813af3320d2b45453a7262`.

[Abgeschlossener nativer Validierungslauf](https://github.com/StromschlagProductions/Stromfinal-vst/actions/runs/51101363301). Windows-, Linux- und Sanitizer-Jobs sind vollständig erfolgreich. Paket-/Screenshot-Erstellung und Veröffentlichung verwenden exakt diesen Produkt-Commit.

| Prüfung | Tatsächliches Ergebnis |
|---|---|
| Windows x64 | Nativer Release-Build, alle bestehenden CTest-Prüfungen bestanden |
| Linux | Nativer Build und alle bestehenden Prozessor-/Zustands-/GUI-Prüfungen bestanden |
| pluginval | Strictness 8 unter Windows und Linux, vollständig abgeschlossenes SUCCESS ohne Fehlermarker |
| ASan/UBSan | Vorhandene instrumentierte Prüfungen bestanden; Umfang siehe vollständige Logs |
| Audio/Kompatibilität | Profile aus v1.0 klingen unterhalb des Spitzenschutzes samplegleich zu eingefrorenem v1.0; IDs erhalten, STYLE und LOUDNESS angehängt, Schema 6 lädt alle früheren Zustände; ENHANCE, DYNAMICS mit Make-up und LOUDNESS an echter Musik geprüft; Samplespitzen unter −0,5 dBFS, alles auf 0 bitgenau, 0 Samples Zusatzlatenz |
| GUI | v1.1, sechs echte Windows-Aufnahmen (75–200 % und 2× Pixeldichte); vorhandene Skalierungs-, Recall- und Bypass-Prüfungen bestanden |
| Pakete | CRC, SHA256, AMD64-PE, VST3-Name/Version/CIDs, Binärhash, vollständiger passender Quellcode, JUCE und Lizenzen geprüft |

Rohprotokolle und tatsächlichen Diagnosedaten liegen im vollständigen Source-Paket unter `docs/releases/v1.1/validation/`. Der genaue Stand und die eingefrorenen Quelldateihashes stehen in `docs/BUILDINFO.json`. Die Quellen im Source-Archiv wurden gegen sämtliche aufgezeichneten Release-Build-Eingaben geprüft. Die veröffentlichte DLL bleibt bytegleich mit dem validierten Windows-Build.

Der Auftraggeber hat den neuen Klang anhand einer Hörprobe aus einer eigenen Orchesteraufnahme freigegeben. Eine Studio-One-Sitzung wird nicht behauptet. Screenshots stammen aus dem tatsächlichen Editor mit den vorhandenen dokumentierten Testsignalen. Der Spitzenschutz begrenzt Samplespitzen ohne Lookahead und ist kein True-Peak-Limiter. Einzelheiten und Grenzen in docs/TECHNIK.md.
