# Stromfinal 1.0 · Windows-Installation

Das [Windows-x64-VST3-Paket](https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/v1.0/Stromfinal-v1.0-Windows-x64-VST3.zip) enthält den vollständigen Ordner **Stromfinal.vst3**. Vor dem Austausch DAW schließen, Projekt und bisheriges Bundle sichern. Diesen gesamten Ordner nach `C:\Program Files\Common Files\VST3\` kopieren; keine innere DLL einzeln installieren. Keine zweite umbenannte Kopie mit derselben ID anlegen.

Host neu starten oder neu scannen. Hersteller **Stromschlag Audio**, Produkt **Stromfinal**, Versionsanzeige **v1.0**. Statische MSVC-Laufzeit; kein separates Redistributable erforderlich. Entfernung durch Löschen ausschließlich dieses Bundle-Ordners bei geschlossenem Host.

[Upgrade und Zustandskompatibilität](UPGRADE.md). Originale IDs, Parameter, Standardwerte und gespeicherte Fenstergröße bleiben erhalten. Die praktische Abnahme des angegebenen Entwicklungsstands wurde durch den Nutzer bestätigt; für das offizielle Release werden automatisierte native Tests erneut ausgeführt.
