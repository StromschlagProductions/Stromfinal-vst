# Zustände und Automation · v1.0

VST3-Produktidentität, Hersteller/Plugin-Codes Strm/Stfn und Bundle-ID audio.stromschlag.stromfinal bleiben erhalten. Gleichzeitige Installation mehrerer Versionen mit gleicher ID vermeiden; Originalordner und Sessions vorher sichern.

| Reihenfolge | ID | Aufgabe in 0.4 |
|---|---|---|
| 0 | sf_enhance (Version hint 1) | nur automatischer EQ |
| 1 | sf_warmth (Version hint 1) | stillgelegt, keinerlei Audiofunktion |
| 2 | sf_output (Version hint 1) | manuelle Ausgangsverstärkung |
| 3 | sf_bypass (Version hint 1) | globaler Bypass inklusive OUTPUT |
| 4, neu angehängt | sf_dynamics (Version hint 1) | nur Buskompression + statisches Makeup |

Die alte WARMTH-ID bleibt für historische Host-Zuordnung erhalten. Sie wird als „Warmth (retired, no effect)“ gekennzeichnet, in der Plugin-GUI nicht angezeigt, für neue Automation als nicht automatisierbar markiert. Auch falls ein Host alte WARMTH-Ereignisse zustellt, werden sie im Audiopfad vollständig ignoriert. Keine Zuordnung auf DYNAMICS, auch nicht anhand des bisherigen Parameterindexes. Die neue ID sf_dynamics ist eigenständig und wird am Ende angehängt.

Schema 1/2/3: alte vier Parameterwerte und Fensterbreite bleiben erhalten. Neue DYNAMICS erhält **0 %**, unabhängig vom alten WARMTH-Wert oder alten ENHANCE-Wert. Das alte Lernprofil wird verworfen; RELEARN MIX fordert gezieltes Lernen an, automatisches Startlernen bleibt dafür gesperrt. Der aktuelle Wert von ENHANCE bleibt erhalten, wirkt aber erst auf ein neues gültiges EQ-Profil. **ENHANCE-Automation verändert ihre Bedeutung gegenüber 0.3**, wo sie allein Kompression steuerte. Eine unveränderte klangliche Wiedergabe alter Sessions wird nicht behauptet. Für alte Klangstände die gesicherte Originalversion verwenden.

Schema/Architektur 4 speichert die neue EQ-/Detektor-/Makeup-Kalibrierung, fünf Parameter und die Profilherkunft (automatisch/manuell). Die stillgelegte ID und ihr Wert dürfen weiterhin mitgespeichert werden; sie bleiben wirkungslos. Zustandsvalidierung lehnt unbekannte/fehlende/mehrfache Parameter, ungültige numerische Werte und unpassende Kalibrierungen ab. Tests enthalten tatsächliche von 0.1/0.2/0.3 exportierte Zustände, einen hohen historischen WARMTH-Wert und eine Audio-Neutralitätsprüfung trotz zugestellter WARMTH-Werte.

## Ergänzung v1.1

| Reihenfolge | ID | Aufgabe |
|---|---|---|
| 5, neu angehängt | sf_style (Version hint 2) | Zielklang; 0 = AUTO |
| 6, neu angehängt | sf_loudness (Version hint 2) | Lautheit |

Schema 6. Zustände mit Schema 1–5 werden geladen; fehlende Parameter erhalten STYLE AUTO und LOUDNESS 0 %. Kalibrierungsarchitektur 5; Architektur 4 (v1.0) bleibt als eigenes Profil samplegleich wirksam, bis neu gelernt wird. v1.0 lehnt Schema 5 und 6 ab.
