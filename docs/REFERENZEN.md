# Referenzen und Designabgleich

## Stromclip

Zu Arbeitsbeginn am 13.12.2026 war noch kein offizieller Release verfügbar. Entsprechend Auftrag wurde zunächst `dev/0.2` untersucht. Vor Auslieferung wurde der inzwischen veröffentlichte offizielle Tag **v1.0** erneut geprüft und zur verbindlichen finalen GUI-Referenz gemacht. Der alte Standardbranch `dev/0.1` wurde nicht verwendet.

| Rolle | Branch und Commit |
|---|---|
| Vorgeschriebene Ausgangsgrundlage | `dev/0.2`, `512f9ade9d00251dc5214506bee32f968ddf3e37` |
| Zusätzlicher 1.0-Designvergleich | `release/1.0`, `f061105ff30c30062476f15010c883176778c40a` |
| **Finale übernommene Referenz** | **`v1.0`, `1dbd5a908664a2178f76e49331c991c08dc03e85`** |

Untersucht: `docs/LIVE-SERIES-DESIGN.md`, `Source/LiveSeries.h`, `Source/EditorGeometry.h`, Editor, Prozessor, Assets, Build-System, Tests, Screenshot-Werkzeug, Workflows und Lizenzhinweise. Keine Änderungen oder Pushes an Stromclip oder anderen Bestandsprojekten.

Direkt übernommen: Original-Logo, Lucide-Lizenz, gemeinsame Palette, Schriftrollen, Rahmen, Drehregler, Textboxen, Resize-Griff und Zero-Latency-Badge. `LiveSeries.h`, `ProductTypography.h/.cpp` und die Fontdatei sind mit dem offiziellen Tag `v1.0` identisch. Proportionale Inhaltsfläche und Größen-Recall folgen Stromclip; Stromfinal verwendet ein eigenes hochformatiges 660×804-Layout in v0.4 DEV (v0.1: 660×860). Das offizielle Designsystem und seine technische Übernahmeanleitung sind unverändert als Referenzdokumente beigefügt.

Das goldene Symbol folgt exakt den Pfaden der mitgelieferten `sliders-horizontal.svg`. Logo, Symbol, Titel und Statusfeld liegen auf der gemeinsamen vertikalen Header-Achse 67,5. Der Produkttitel verwendet wie Stromclip 38 logische Pixel, die übrigen Schriftrollen bleiben erhalten.

**Finalisierte Produktschrift übernommen:** Selawik Bold 1.01, unveränderte vollständige TTF aus `v1.0`, echter Bold-Schnitt, deaktivierter OS-Fallback. SHA256: `f0db5e174a90e0956ad7d2844bdca1d5e6da92ec65b2c04e57ba9b180668c904`. OFL-1.1-Lizenz, Copyright und Herkunft sind in beiden Distributionspaketen enthalten. Die Entscheidung der Referenz ist in `PRODUKTTYPOGRAFIE.md` dokumentiert. Funktionale native Schriften können sich zwischen Windows und Linux unterscheiden; der Produkttitel besitzt diese OS-Abhängigkeit nicht.

Verbindlicher Nachtrag des Auftraggebers: Versionsnummern in der unteren GUI-Fußzeile immer mit kleinem vorangestellten `v`. Stromfinal zeigt entsprechend **LIVE SERIES · v0.4 DEV · VST3**. Die übernommenen Referenzdokumente beschreiben den unveränderten veröffentlichten Stromclip-Stand; dieser wurde einschließlich seiner Binärdateien nicht verändert. Der Nachtrag gilt verbindlich für die gesamte LIVE SERIES bei künftigen GUI-Versionen. Er wird hier in Stromfinal umgesetzt; der bereits veröffentlichte Stromclip-Release wird ausdrücklich nicht nachträglich verändert. Weitere 0.2-Vorgaben: [LIVE-SERIES-NACHTRAG](LIVE-SERIES-NACHTRAG.md).

## Öffentlich dokumentierte Kompressor-Eigenschaften

Tatsächlich gelesene Herstellerquelle:

https://support.solidstatelogic.com/hc/en-gb/articles/4408670926109-SSL-Bus-Compressor-2-Plug-in-User-Guide

Die Quelle dokumentiert Threshold, Ratio, Attack, Release, Makeup, Sidechain-Hochpass, bewegtes GR-Instrument und zusätzliche Latenz bei aktivem Oversampling. Sie bestätigt die funktionalen Bezugspunkte, veröffentlicht jedoch keine vollständige Schaltungs-/Detektormodellierung oder numerische Knee-Kennlinie. Daraus wird keine exakte SSL-Kennlinie abgeleitet.

Stromfinal verwendet eine eigene Feedforward-RMS-/Log-Domain-Architektur: 2:1, kontinuierliches 3-dB-Knee, 30-ms-Gain-Attack, langsamer Programmzustand und gekoppelte 100–600-ms-Release-Koeffizienten. Kein Anspruch auf identische Zeitkonstanten, Feedback-Topologie, VCA-Nichtlinearität oder Bauteilverhalten einer SSL-Konsole. Die charakteristische Makroabstimmung besteht aus diesen kombinierten Eigenschaften; ihre musikalische Eignung bleibt eine praktische Abnahmefrage.

## Airwindows-Quellstudien

Referenzstand `6d87013e5091dbc907af7d62ab9451c0afb44b6e`, Repository https://github.com/airwindows/airwindows, untersucht am 13.12.2026. Dateien unter `plugins/WinVST/`:

| Studie | Tatsächlich im Code beobachtet | Entscheidung |
|---|---|---|
| `Logical4/Logical4Proc.cpp` | Mehrstufige polarisierte ButterComp-Regelkreise, sample-rate-skalierte Reaktionsgeschwindigkeiten, sukzessive Stereo-Konvergenz, zusätzliche Power-Sag-Färbung, Hard-Clip-Sicherungen und Dither | Kein Code übernommen. Zu viele eigenständige Färbungs-/Regelmechanismen für transparentes Orchester-Finishing; keine Begründung allein aus dem Namen „Logical“. |
| `Pressure4/Pressure4Proc.cpp` | Gemeinsames Stereo-Eingangssignal für Gain-Steuerung, alternierende Reglerzustände, dynamische `muSpeed`-Zeitkonstanten und nichtlineare Koeffizientenumformung | Technische Bestätigung, dass programmabhängige Erholung und gemeinsame Gain-Steuerung sinnvoll sind. Eigener kontinuierlicher Regler ohne alternierende Zustände. |
| `ButterComp2/ButterComp2Proc.cpp` | Getrennte positive/negative Zielgrößen, outputabhängige Recovery, kanalbezogene Steuerung und explizite Noise-/Dither-Anteile | Nicht integriert: keine künstlichen Störanteile, keine unbegründete kanalweise Entkopplung, keine behauptete VCA-Schaltungsemulation. |

Die drei Quelldateien nennen die MIT-Lizenz. Mangels Codeübernahme entsteht daraus keine zusätzliche Laufzeitkomponente. Die externen Plugins wurden nicht als Binärreferenzen gemessen; die Studien betreffen den tatsächlichen Code und sein erkennbares Regelverhalten.

Kommerzielle Referenzplugins von SSL, Waves und Brainworx sind hier nicht installiert. Es gab keinen Direktvergleich oder subjektiven Hörtest mit diesen Produkten. Rechtmäßig bereitgestelltes reales STROMSCORE-/Orchestermaterial lag nicht vor. Die historischen Schaltungsstudien sind keine aktuellen Hörtests. In 0.4 werden außerdem drei rechtmäßig verfügbare Orchesteraufnahmegruppen sowie eine dokumentierte lineare Kontrollveränderung verwendet. Daraus wird keine subjektive Qualitätsverbesserung behauptet.
