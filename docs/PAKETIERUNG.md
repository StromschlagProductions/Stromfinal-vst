# Verbindlicher Standard für künftige Downloadpakete

## Einzelnes Windows-x64-VST3-Installationspaket

Das ZIP enthält an seiner Wurzel **genau einen vollständigen Ordner `<Produkt>.vst3/`**. Beim Entpacken sieht der Anwender ausschließlich diesen Ordner, den er in sein VST3-Verzeichnis kopiert.

```text
<Produkt>-v<Version>-Windows-x64-VST3.zip
└── <Produkt>.vst3/
    └── Contents/...
```

**Keine losen Zusatzdateien oder Zusatzordner im Windows-ZIP:** kein README, keine Installationstexte, keine Docs, Assets, Screenshots, Tests, Prüflogs, Buildinformationen, Quellcodedateien oder separaten Lizenzordner neben dem Plugin. Bereits in die Plugin-Binärdatei eingebettete Grafik-/Fontressourcen nicht nochmals als Assets-Verzeichnis mitliefern.

Rechtlich erforderliche unveränderte Copyright-/Lizenztexte und der Verweis auf den zugehörigen vollständigen Quellcode liegen ausschließlich innerhalb des installierbaren Bundles, beispielsweise unter `<Produkt>.vst3/Contents/Resources/Licenses/`. Diese Pflichttexte nicht ersatzlos löschen. Zusätzliche Anwenderdokumentation bleibt außerhalb des Windows-Installationspakets im Repository beziehungsweise im separaten Source-Archiv.

## Getrennte Quellcode- und Nachweispakete

Das Source-ZIP bleibt vollständig: passender Produktquellcode, JUCE, Ressourcen, erforderliche Lizenzen und Dokumentation. Screenshots, Testprotokoll, Buildinformationen und SHA256-Datei können zusätzlich als separate Release-Assets angeboten werden; sie werden nicht in das Windows-Installationspaket gelegt.

## Abnahme vor dem nächsten Release

Beim nächsten Release die vorhandenen Paketwerkzeuge **und** ihre Archiv-/Lizenz-/Provenienzprüfungen gemeinsam an diesen Standard anpassen. Ältere Werkzeugstände erwarten teilweise noch lose Root-Dateien; diese Erwartungen nicht in Folgereleases übernehmen. Das Paket-Gate muss nach dem Packen sämtliche ZIP-Einträge prüfen: Die Menge der Root-Verzeichnisse ist exakt `{<Produkt>.vst3}`, und jeder enthaltene Dateipfad beginnt mit `<Produkt>.vst3/`. Zusätzlich Vollständigkeit des Bundles, erforderliche Lizenzhinweise im Bundle, CRC, SHA256 und Identität des unveränderten nativen Moduls prüfen.

**Bestehende veröffentlichte Releases, insbesondere v1.0, werden dafür nicht neu gepackt, ersetzt oder neu veröffentlicht.** Diese Vorgabe betrifft künftige einzelne Plugin-Downloads. Das getrennte Hörspiel-Bundle und dessen bisherige Produktauswahl erhalten dadurch keine neue Paketstruktur.
