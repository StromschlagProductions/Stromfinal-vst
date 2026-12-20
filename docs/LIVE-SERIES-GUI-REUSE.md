# LIVE SERIES GUI übernehmen · Referenz Stromclip v1.0

Diese Anleitung ist für neue, separate Codex-Umgebungen und Repositories von Stromvoice, Stromspacer und Stromfinal bestimmt. Sie enthält keine DSP-Implementierung dieser Produkte. Maßgeblich ist der unveränderliche [Release-Tag v1.0](https://github.com/StromschlagProductions/Stromclip-vst/tree/v1.0), nicht ein alter Standardbranch oder eine neue textliche Nachzeichnung der Oberfläche.

## Referenz holen und Dateien übernehmen

```sh
git clone --depth 1 --branch v1.0 https://github.com/StromschlagProductions/Stromclip-vst.git stromclip-reference
```

| Quelldatei bei v1.0 | Übernahme / Aufgabe |
|---|---|
| Source/LiveSeries.h | Unabhängige JUCE-GUI-Bausteine: Palette, Typografie, Caption, Panels, Look, Knöpfe, Taster, Resize-Griff, ZeroLatencyBadge |
| Source/ProductTypography.h und .cpp | Eingebettete Selawik-Bold-Typeface und `live::productFont` für Produkttitel; .cpp im neuen GUI-Target kompilieren |
| Assets/fonts/selawkb.ttf, OFL.txt und ORIGIN.md | Unveränderte Fontbytes, vollständige OFL-Lizenz und feste Herkunft zusammen übernehmen |
| Source/EditorGeometry.h | Konkretes Stromclip-Größenprofil und Screen-Fitting; für andere Seitenverhältnisse entsprechend im neuen Produkt anpassen |
| Source/PluginEditor.h und .cpp | Funktionierendes Integrationsmuster für Inhaltsfläche, Skalierung, Header und Resize; nicht den Stromclip-Signalmonitor in andere DSPs kopieren |
| Source/PluginProcessor.h und .cpp | Nur Muster der optionalen GUI-Zustandsfelder und Nichtparameteränderung lesen; keine Stromclip-Identitäten übernehmen |
| Assets/stromschlag-logo.png | Unverändertes originales Herstellerlogo |
| Assets/icons/*.svg | Vier originale, gepinnte Lucide-Produktsymbole |
| Assets/icons/ORIGIN.md und Assets/LUCIDE-LICENSE | Herkunft und ISC-Lizenz zusammen mit den Icons übernehmen |
| docs/LIVE-SERIES-DESIGN.md | Vollständige verbindliche Rollen und Gestaltung |
| LICENSE und THIRD_PARTY.md | Lizenzgrundlage der kopierten GUI-Bausteine und Abhängigkeiten beachten |

Die aktuelle Lizenz des kopierten Codes ist AGPL-3.0. JUCE 8.0.9 ist in dieser Referenz ebenfalls über seine Open-Source-Lizenz eingebunden. Keine fremden Hinweise entfernen. Vor einer anders lizenzierten Distribution müssen die entsprechenden Rechte vorliegen.

## Farben und Schriftrollen

Alle Farben direkt aus `live::chassis`, `display`, `control`, `gold`, `selected`, `signal`, `status`, `activity`, `secondary`, `text`, `line`, `ivory`, `input` verwenden. Keine parallele, leicht abweichende Palette anlegen.

`live::productFont(float height=38)` liefert ausschließlich die eingebettete Selawik Bold 1.01 mit deaktiviertem OS-Fallback. `live::font(float size, bool bold=false)` bleibt für funktionale native Beschriftungen unverändert. Rollen bei 100 %: Produkttitel 38, Funktionslabels 14–15, Legenden/Einheiten 13, technische Nebentexte/Footer 12,5, Reglerwerte und RESET 18, Maximalwert 26, große Aktivität bis 54 logische Pixel. `live::label(...)` zeichnet Text; `live::Caption` speichert Text, Rechteck, Größe, Farbe, Ausrichtung und Gewicht gemeinsam, sodass Rendering und Layout-Prüfung dieselben Daten verwenden.

Produkttitel mit `live::FontRole::productTitle` als letztem Caption-Argument markieren und mit `live::label(g, caption)` zeichnen. Für die Breitenprüfung `live::captionFont(caption)` verwenden. Standard-Captions behalten ihre bisherigen funktionalen Schriftrollen. `productFont` im GUI verwenden, niemals im Audio-Callback.

```cmake
juce_add_binary_data(MyAssets SOURCES Assets/stromschlag-logo.png Assets/fonts/selawkb.ttf)
target_sources(MyPlugin PRIVATE Source/ProductTypography.cpp)
target_link_libraries(MyPlugin PRIVATE MyAssets)
```

Der generierte Header heißt hier `BinaryData.h`, Namespace `BinaryData`, Ressource `selawkb_ttf`. Bei einem bewusst anderen BinaryData-Namespace ausschließlich diese Bindung in ProductTypography.cpp anpassen; niemals auf `FontOptions("Selawik", ...)` oder eine installierte Schrift ausweichen. Fontdatei und Lizenz müssen in beiden Distributionspaketen enthalten sein. [Recherche und verbindliche Fontentscheidung](PRODUKTTYPOGRAFIE.md).

Keine allgemeine Schriftverkleinerung als Ersatz für ausreichende Platzplanung. Hauptwerte, Funktionsnamen und Einheiten müssen bei Standardgröße lesbar sein.

## Look-and-Feel und Regler

`live::Look` leitet von `juce::LookAndFeel_V4` ab. `setLookAndFeel(&look)` auf dem Editor vererbt den Stil an seine Kinder. Das Look-Objekt muss länger leben als seine Benutzer; im Editor-Destruktor vor seinem Abbau `setLookAndFeel(nullptr)` aufrufen.

Rotary-Stil: `juce::Slider::RotaryHorizontalVerticalDrag`, Winkel 1,25π bis 2,75π. Die Implementierung `Look::drawRotarySlider` übernimmt Metallkante, Schatten, dunklen Kern und goldenen Positionsindikator. `createSliderTextBox` setzt 18-px-Wertefelder; Textbox-Maß in Stromclip 140×34. `getTextButtonFont` liefert 18-px-Tastertext. `drawCornerResizer` zeichnet den sichtbaren nativen Resize-Griff mit goldener Hervorhebung.

Parameteranbindung über eigene `AudioProcessorValueTreeState::SliderAttachment`-Instanzen. Wertebereiche, Standardwerte und Parameter-IDs gehören zum jeweiligen Produkt, nicht zum Designsystem. Sinnvolle Tooltips und native Tastaturbedienung erhalten.

## Panels und gemeinsames Statusfeld

`live::panel(g, bounds, colour=live::display)` zeichnet eine Displayfläche mit 9-px-Radius und 1-px-Rahmen. `live::ZeroLatencyBadge` stellt das gemeinsame 170×64-Feld bereit:

```cpp
const float headerAxisY = logoBounds.getCentreY();
const auto badge = live::ZeroLatencyBadge::alignedRight(canvasWidth - 24.0f, headerAxisY);
live::ZeroLatencyBadge::paint(g, badge);
```

`paint` zeichnet Rahmen, grünen Punkt und beide Textzeilen vollständig. Stromclip verwendet alternativ `paintFrame(g, badge)` und nimmt die zwei Rückgabewerte von `captions(badge)` in seinen zentralen Caption-Datensatz auf. Dadurch prüft `layoutProblems()` die tatsächlich gezeichneten Texte mit.

Header-Achse in Stromclip: y=67,5; Logo y=25/h=85, Titel y=35/h=65, Iconzentrum ebenfalls 67,5 und Badge y=35,5/h=64. Der Untertitel bleibt eine separate Zeile und bestimmt diese Achse nicht. Für andere Fensterbreiten nur die horizontale Position und den eigenen Header-Bezug anpassen. Kein zusätzlicher ausgeschriebener Herstellername neben dem Original-Logo.

Das Statusfeld ist eine Darstellung, kein Beweis der Latenzfreiheit. Nur für einen tatsächlich und gegenüber dem Host nachweislich latenzfreien Signalweg verwenden.

## Logo und Produktsymbole einbetten

Beispiel für die Ressourceneinbindung eines späteren Plugins:

```cmake
juce_add_binary_data(NewPluginAssets SOURCES
    Assets/stromschlag-logo.png
    Assets/icons/mic.svg)
target_link_libraries(NewPlugin PRIVATE NewPluginAssets juce::juce_gui_basics)
```

PNG wie in Stromclip über `juce::ImageCache::getFromMemory` laden. Die Originaldatei nicht ersetzen, nachzeichnen oder umgestalten. Hochwertige Skalierung erfolgt durch JUCE; die ursprüngliche Rasterauflösung ist eine feste Grenze dieses Assets.

| Produkt | Ressource |
|---|---|
| Stromclip | audio-waveform.svg; vorhandener nativer `live::waveformIcon(g,x,y,size)` bleibt ebenfalls verfügbar |
| Stromvoice | mic.svg |
| Stromspacer | audio-lines.svg |
| Stromfinal | sliders-horizontal.svg |

SVG im Konstruktor parsen und ein Drawable zwischenspeichern, nicht im Audio-Thread. Beispiel:

```cpp
auto svg = juce::parseXML(juce::String::fromUTF8(BinaryData::mic_svg, BinaryData::mic_svgSize));
if (svg) {
    svg->setAttribute("stroke", "#E0AA5A");
    productIcon = juce::Drawable::createFromSVG(*svg);
}
// Im GUI-Paint:
if (productIcon)
    productIcon->drawWithin(g, iconBounds, juce::RectanglePlacement::centred, 1.0f);
```

Die SVG-Quelldateien bleiben unverändert. Farbänderung betrifft nur die geladene Kopie. Ursprung und Lizenz stehen in Assets/icons/ORIGIN.md und Assets/LUCIDE-LICENSE.

## Skalierung, Host-DPI und Größe

Die eigene Gestaltung liegt in einem untergeordneten `Content : juce::Component`. Auch sämtliche Regler und Taster sind Kinder dieser Inhaltsfläche. **Den Editor selbst nicht mit einer eigenen Transformation überschreiben**, da der Host seine DPI-Transformation dort verwaltet.

Das funktionierende Muster steht in `StromclipEditor::resized()`:

```cpp
const float scale = std::min(float(getWidth()) / baseWidth,
                             float(getHeight()) / baseHeight);
content.setBounds(0, 0, baseWidth, baseHeight);
content.setTransform(juce::AffineTransform::scale(scale)
    .translated((getWidth() - baseWidth * scale) / 2,
                (getHeight() - baseHeight * scale) / 2));
```

`setResizable(true,true)`, passende `setResizeLimits(...)` und `getConstrainer()->setFixedAspectRatio(double(baseWidth)/baseHeight)` verwenden. Der native Resize-Griff bleibt ein gut treffbares Host-Bedienelement von 18 logischen Pixeln; OS-/Host-DPI wirkt zusätzlich darauf. Alle eigenen Inhalte skalieren gemeinsam und werden in Zielauflösung neu gezeichnet.

Stromclip: `EditorGeometry::base=660`, `minimum=495`, `maximum=1320`, Verhältnis 1:1, 75–200 %. `limit(side)` begrenzt den gespeicherten Wert. `fitToScreen(side,w,h)` berücksichtigt die bereits logische JUCE-Arbeitsfläche mit 64 Pixeln Reserve. Andere Produkte dürfen andere Grundmaße und Verhältnisse haben; deren Profil und Screen-Fitting im eigenen Repository entsprechend ableiten, ohne den Stromclip-Release zu verändern.

## GUI-Zustand und Thread-Grenzen

Muster in `StromclipProcessor::rememberEditorSide`, `getStateInformation` und `setStateInformation`:

- Eigene UI-Größe atomar speichern; keine zusätzlichen Klangparameter dafür anlegen.
- Änderungen im GUI-Thread als `withNonParameterStateChanged(true)` an den Host melden.
- Breite/Höhe als optionale UI-Eigenschaften mit dem Zustand speichern.
- Beim Recall Werte validieren und auf das eigene Verhältnis sowie verfügbare Arbeitsfläche begrenzen.
- Alte Zustände ohne UI-Werte mit der dokumentierten Standardgröße laden.
- Recall aus beliebigen Host-Threads nicht direkt auf GUI-Komponenten anwenden. Stromclip übernimmt das im GUI-Timer auf dem Message-Thread.
- Den tatsächlich angepassten Wert auch zurückspeichern, wenn die Zielgröße bereits der aktuellen Fenstergröße entspricht.

Der Stromclip-Audio-Callback liest keinerlei Fensterdaten. Neue Produkte dürfen GUI-Rendering, Font-/SVG-Laden oder Resize-Arbeit ebenfalls niemals im Audio-Thread ausführen. Für Signalvisualisierungen dient die feste SPSC-Queue als Architekturvorbild; produktbezogene Analyse darf den Audiopfad nicht blockieren.

## Identitäten und Übernahmeprüfung

Stromclip selbst behält alle alten IDs. **Ein neues Produkt braucht hingegen einen eigenen Plugin-Code, eine eigene Bundle-ID und eigene stabile Parameter-IDs.** Das Herstellerkürzel Strm bleibt gemeinsam; Stcl und audio.stromschlag.stromclip dürfen nicht für ein anderes Produkt kopiert werden.

Vor Abgabe eines neuen Produkts tatsächliche Editor-Screenshots bei Minimum, Standard, Zwischenwerten, Maximum und HiDPI vergleichen; Texte, Überlappungen, Griff, kontinuierliches Ziehen, Zustands-Recall und Bildschirm-Fitting prüfen. Die nativen Windows-Referenzbilder stehen beim [Release v1.0](https://github.com/StromschlagProductions/Stromclip-vst/releases/tag/v1.0). Keine neuen manuellen Studio-One-Prüfungen behaupten, wenn nur automatisierte Prüfungen vorliegen.

## Paketstandard bei der Übernahme

Für Folgereleases gilt zusätzlich der [aktuelle Paketstandard](PAKETIERUNG.md): Im Windows-Installations-ZIP nur der Produkt-VST3-Ordner, keine lose Dokumentation oder Assets daneben. Pflichtlizenzen im Bundle ablegen. Die historischen Paketwerkzeuge des eingefrorenen v1.0-Tags müssen vor einer neuen Veröffentlichung samt ihren Prüf-Gates daran angepasst werden; das bestehende v1.0 bleibt erhalten.
