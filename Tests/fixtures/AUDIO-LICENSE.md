# (O) Orchester-Testmaterial · EFF Open Audio License v1.0

**Originalaufführung:** Fulda Symphonic Orchestra (Fuldaer Symphonisches Orchester), Dirigent **Simon Schindler**, Großer Saal der Orangerie Fulda, **10. März 2002**.

**Unverändert übernommene originale ARTIST-Angabe:** `Fulda Symphonic Orchestra, Conductor: Simon Schindler; Performer: Rebekka Herrmann (violine), Kristina Rill (viola)`. Die ursprünglichen Audio-Tags beider Dateien stehen vollständig in `ORIGINAL-AUDIO-TAGS.json`; diese Autorenangabe wird auch in den Vergleichsdateien beibehalten.

**Komposition:** Ludwig van Beethoven, *Symphonie Nr. 5 c-moll, op. 67*, Sätze I (Allegro con brio) und II (Andante con moto). Die Komposition ist gemeinfrei; die Aufnahme und daraus abgeleitete Audiobeispiele stehen weiterhin unter **(O) EFF Open Audio License, Version 1.0**. Sie werden nicht als gemeinfreie Aufnahme oder als AGPL-Audio bezeichnet.

Originalquelle und angegebener Kontakt: http://www-plan.cs.colorado.edu/henkel/fso/index-en.html

Bezogene Dateien:

- https://commons.wikimedia.org/wiki/File:Ludwig_van_Beethoven_-_Symphonie_5_c-moll_-_1._Allegro_con_brio.ogg — Upload: User OldakQuill; Originaldatei SHA256 `874cc0e66bfe6eda29640711f565d8e7bbdc3f274d662466c5a6df615adde793`.
- https://commons.wikimedia.org/wiki/File:Ludwig_van_Beethoven_-_Symphonie_5_c-moll_-_2._Andante_con_moto.ogg — Originaldatei SHA256 `a1226055b47aa147cdc7d0aec97b64043297733c4b7d9fcd7192c384811d4f51`.

Die jeweilige Dateibeschreibungsseite nennt ausdrücklich `OAL-1` für die Aufführung. Das zusätzliche Public-Domain-Template des ersten Satzes betrifft die **Komposition**. Diese Unterscheidung ist in `ORIGINAL-METADATA.json` und den ursprünglichen Beschreibungsseiten nachvollziehbar.

Die vollständigen Lizenzbedingungen sind unverändert in `OAL-1.0.html` beigefügt. Bezugsquelle: https://web.archive.org/web/20070208085151id_/http://www.eff.org/IP/Open_licenses/20010421_eff_oal_1.0.html . Der Text bezeichnet sich als Version 1.0.1 mit ausschließlich typografischen Korrekturen gegenüber 1.0. Er erlaubt Bearbeitungen und Weitergabe mit beibehaltener Originalattribution und denselben Lizenzbedingungen. Audiobearbeitungen und Vergleichsdateien in diesem Projekt werden entsprechend ebenfalls unter OAL-1 bereitgestellt. Die Software ist ein unabhängiges Werk unter AGPL; diese Zusammenstellung ändert die Audiolizenz nicht.

## Bearbeitung des Testausschnitts

`orchestra-reference.f32` enthält 36 Sekunden: Satz II 10–22 s, Satz II 60–72 s und Satz I 25–37 s. Jedes Segment erhält an den Schnittgrenzen 10 ms Fade, anschließend gemeinsames Resampling auf 48 kHz/Stereo und eine einzige feste Pegelskalierung auf −27 dBFS RMS. Format: interleaved Float32 Little Endian. Details und Prüfsumme in `orchestra-reference.json`.

Die gesonderten Plugin-Vergleichsdateien enthalten zusätzlich die jeweils bezeichnete Stromfinal-Bearbeitung. Bei lautheitsangepassten Varianten kommt ausschließlich eine dokumentierte feste Dateiverstärkung hinzu. Keine automatische Lautheitsnachführung im Plugin, keine Bearbeitung der Autorenangaben oder Lizenzbedingungen. Aus der Verwendung folgt keine Empfehlung oder Mitwirkung des Orchesters bzw. Dirigenten an Stromfinal.
