"""Objective v0.4 report and plots. No listening judgments."""
import argparse,pathlib,json,csv,shutil
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
p=argparse.ArgumentParser();p.add_argument('--repo',default='.');p.add_argument('--work',required=True);a=p.parse_args();repo=pathlib.Path(a.repo);work=pathlib.Path(a.work);folder=repo/'docs/messungen';m=json.loads((folder/'audio-comparisons.json').read_text());groups=list(m)
for file in (work/'measure04checked').glob('*.csv'):shutil.copyfile(file,folder/file.name)
lines=['# Stromfinal v0.4 DEV · Messbericht','','Fünf Prüfbedingungen: drei unterschiedliche reale Aufnahmegruppen (Beethoven, Vivaldi, Tschaikowski), zusätzlich zwei ausdrücklich künstliche lineare EQ-Veränderungen desselben Beethoven-Materials. Kein direktes Abhören hier möglich, keine subjektive Verbesserung behauptet. Die konkrete STROMSCORE-Abnahme steht aus.','','## Regelwege und Korrekturen','','| Bedingung | EQ-Ziele 110 / 330 / 1050 / 2900 / 6200 / 10000 Hz, dB bei E100 | D50 mittlere / maximale GR | D100 mittlere / maximale GR | D100 Roh-RMS Δ / Ausgangs-Peak dBFS |','|---|---|---|---|---|']
level_checks={};calibrations={};stages={}
for group in groups:
 c=list(csv.DictReader(open(folder/group/'calibrations.csv')));s=[v for v in csv.DictReader(open(folder/group/'stages.csv')) if 'SKIP' not in v['enhance']];native=c[0];calibrations[group]=native;stages[group]=s
 def stage(e,d):return next(v for v in s if v['condition']=='native' and float(v['enhance'])==e and float(v['dynamics'])==d)
 d50=stage(0,50);d100=stage(0,100);eq=' / '.join(f"{float(native['eq'+str(i)]):+.2f}" for i in range(6));lines.append(f"| {group} | {eq} | {float(d50['mean_gr']):.3f} / {float(d50['max_gr']):.3f} dB | {float(d100['mean_gr']):.3f} / {float(d100['max_gr']):.3f} dB | {float(d100['raw_rms_delta']):+.3f} / {float(d100['peak_dbfs']):+.3f} |")
 maxgr=0;maxthreshold=0;maxeq=0
 for row in c[1:]:
  maxthreshold=max(maxthreshold,abs((float(row['threshold'])-float(native['threshold']))-(float(row['input_rms'])-float(native['input_rms']))))
  for i in range(6):maxeq=max(maxeq,abs(float(row['eq'+str(i)])-float(native['eq'+str(i)])))
 for row in s:
  ref=stage(float(row['enhance']),float(row['dynamics']));maxgr=max(maxgr,abs(float(row['max_gr'])-float(ref['max_gr'])))
 level_checks[group]={'tested_input_rms_dbfs':[float(v['input_rms']) for v in c],'max_threshold_shift_error_db':maxthreshold,'max_eq_target_deviation_db':maxeq,'max_gr_deviation_db':maxgr}
 if maxthreshold>.02 or maxeq>.02 or maxgr>.02:raise SystemExit('Level consistency violation')
lines+=['','Die GR-Mittelwerte stammen aus sampleweiser Summierung; Maxima aus den tatsächlichen 100-ms-GR-Spitzen. Roh-RMS und Peak beziehen sich auf die vollständigen 36-s-Renders, keine Lautheitsanpassung. ENHANCE verändert bei gleichem DYNAMICS die GR nicht. Das Makeup ist eine feste profilspezifische Kurve, kein exakter LUFS-Normalisierer.','','## Lautheit und Dynamik separat','','Die Hördateien enthalten identisch die mittleren vier Sekunden der drei 12-s-Teilpassagen (4–8, 16–20, 28–32 s), jeweils identische 10-ms-Randblenden. Pro Bedingung ein gemeinsames Ziel, pro vollständiger 12-s-Datei genau ein konstanter Gain. Kein inneres oder abschnittsweises Lautheitsregeln. PCM24-FLACs nach dem Schreiben erneut gemessen; Abweichung vom Ziel <0,005 LU. Ursprünge, Rechte, Dateigains, Peak-Schätzungen und SHA256 in den Audioarchiven.','','| Bedingung | Ziel-LUFS | D50 Roh-LUFS Δ | D100 Roh-LUFS Δ | D100 100-ms-Dynamik Δ |','|---|---:|---:|---:|---:|']
for g,v in m.items():
 ref=v['files']['e0-d0.flac']['raw_metrics'];d50=v['files']['e0-d50.flac']['raw_metrics'];d100=v['files']['e0-d100.flac']['raw_metrics'];lines.append(f"| {g} | {v['target_lufs']:.3f} | {d50['lufs']-ref['lufs']:+.3f} | {d100['lufs']-ref['lufs']:+.3f} | {d100['rms_100ms_p90_p10_db']-ref['rms_100ms_p90_p10_db']:+.3f} dB |")
lines+=['','4x-Peak ist eine Offline-Schätzung, kein zertifizierter True-Peak-Meter. Sample-Peak und 4x-Schätzung werden getrennt gespeichert. Das Plugin besitzt keinen Ausgangslimiter.','','## Pegelprüfung','','Jede nicht übersteuernde Eingangspegelvariante wird erneut gelernt. −18/−12 dBFS RMS würden bei diesen hochdynamischen Originalen die Eingangspeaks über 0 dBFS heben und sind deshalb in stages.csv als SKIP begründet. Das kontrollierte synthetische Signal deckt alle vier Pegel −35/−25/−18/−12 ab. EQ, relative Schwelle und GR sind in den geprüften Musikpegeln innerhalb 0,02 dB konsistent. Roh-/Ausgangspegel und Lautheit sind eigenständige Größen.','','## Kontrollfälle und Grenzen','','Die künstlichen Änderungen sind keine tatsächlichen Fehler der Originalaufnahmen. Bekanntes lineares EQ: einmal 330 Hz +8 dB / 2,9 kHz −8 dB, einmal 330 Hz −12 dB / 2,9 kHz +6 dB, jeweils dokumentierte breite RBJ-Bells und genau eine Rückskalierung auf den ursprünglichen RMS. Die Orchestrierung bleibt gleich. Der EQ korrigiert nur die vom neuen Modell unterstützten Kontraste; fehlende Energie wird nicht zwangsläufig aufgefüllt. Unkorrigierte Bereiche bleiben als Gegenbeispiel enthalten. Das beweist die Grenzen der materialrelativen Hypothese und wird nicht als vollständige Wiederherstellung bezeichnet.','','Die goldene EQ-Kurve kann klein oder neutral bleiben. Eine affine Spektralneigung und einzelne schmalbandige Quellen werden nicht zwangskorrigiert. Eine Pegeländerung ohne Form-/Dynamiknutzen ist kein Qualitätsgewinn. Auch bei einer rechnerischen Verringerung einer bekannten EQ-Störung ist kein musikalischer Präferenzgewinn bewiesen. Körperverlust oder ungewollte Präsenzänderung sind in der praktischen Abnahme ausdrücklich zu prüfen.','','## Reproduzierbarkeit und tatsächliches Plugin','','Die Offline-Vergleiche lernen bewusst die komplette ausgewählte 36-s-Montage mit derselben Kernanalyse und rendern danach mit denselben Engine-Zielen. Der Plugin-Worker kann LEARN bei stabilen Daten früher beenden (die native Prüfung protokolliert die tatsächlich verwendete Dauer). Für bitnahe Vergleiche deshalb exakt dieselbe tatsächlich analysierte LEARN-Passage verwenden, nicht nur dieselbe Audiodatei. Ein viersekündiger gemeinsamer Vorlauf desselben Anfangs stabilisiert die Filter/Kompression der Exporte; die kurzen Hördateien vermeiden dessen Anfang. Die Trace-Zeitachse ist ein 100-ms-Raster, mit durch den Block-Vorlauf bis zu einem Raster-Schritt verschoben; separate Sample-0-Impulsmessungen prüfen die Transportlatenz.','','Zum Wiederholen: prepare_corpus.py, perturb_reference.py, StageAudit, export_comparisons.py, report_finalizer.py; Quelldateihashes und Regionen in Tests/fixtures/corpus03. Für persönliches STROMSCORE nur das lokale compare_finalizer.py verwenden und den Ausgabeordner privat halten. Kein persönliches Audio wurde hochgeladen.']
import soundfile as sf
recovery={}
lines+=['','## Bekannte EQ-Veränderungen: objektiver Restfehler','','Vergleich zur ursprünglichen Aufnahme vor dem künstlichen EQ, nach analytisch bestem konstantem Gain. Kleinerer dB-Wert bedeutet hier nur weniger Wellenformabweichung, keine gehörte Klangpräferenz.','','| Kontrolle | Ohne ENHANCE | E50 | E100 |','|---|---:|---:|---:|']
for g in ['beethoven-perturbed','beethoven-deficit']:
 base=work/'audio-delivery04/Stromfinal-0.4-DEV-Kontrollvergleich'/g
 ref,_=sf.read(base/'source-before-known-EQ.flac');values={}
 for name in ['e0-d0','e50-d0','e100-d0']:
  x,_=sf.read(base/(name+'.flac'));scale=np.sum(x*ref)/np.sum(x*x);values[name]=float(10*np.log10(np.sum((ref-scale*x)**2)/np.sum(ref*ref)))
 recovery[g]=values;lines.append(f"| {g} | {values['e0-d0']:.3f} dB | {values['e50-d0']:.3f} dB | {values['e100-d0']:.3f} dB |")
lines+=['','Beide Störungen werden nur teilweise angenähert. Insbesondere wird die künstlich fehlende untere Mittenenergie im zweiten Kontrollfall nicht automatisch wieder aufgefüllt. Das ist eine dokumentierte Grenze, kein behaupteter Erfolg. Anhebungen sind im signierten Tonal-Vorschlagstest und mit gemessenen positiven Filterfrequenzgängen geprüft; die drei natürlichen Referenzgruppen ergeben in dieser Auswahl ausschließlich Absenkungen. Keine Bass-/Höhenanhebung wird für eine demonstrative Mindestwirkung erzwungen.']
(folder/'known-eq-recovery.json').write_text(json.dumps(recovery,indent=2)+'\n')
(folder/'level-consistency.json').write_text(json.dumps(level_checks,indent=2)+'\n');(repo/'docs/ERGEBNISSE-0.4.md').write_text('\n'.join(lines)+'\n')
plt.rcParams.update({'figure.dpi':150,'font.size':9,'axes.spines.top':False,'axes.spines.right':False})
fig,axes=plt.subplots(len(groups),1,figsize=(10,12),sharex=True)
for ax,g in zip(axes,groups):
 rows=list(csv.DictReader(open(folder/g/'eq-response.csv')))
 for e in [0,50,100]:
  selected=[r for r in rows if r['condition']=='native' and float(r['enhance'])==e];ax.semilogx([float(r['frequency_hz']) for r in selected],[float(r['gain_db']) for r in selected],label=f'E{e}')
 ax.set_title(g);ax.set_ylim(-3.5,3.5);ax.set_ylabel('EQ / dB');ax.grid(alpha=.2);ax.legend(loc='lower left',ncol=3)
axes[-1].set_xlabel('Hz');fig.tight_layout();fig.savefig(folder/'eq-curves.png');fig.savefig(folder/'eq-curves.svg');plt.close(fig)
fig,axes=plt.subplots(len(groups),1,figsize=(10,12),sharex=True)
for ax,g in zip(axes,groups):
 for d in [0,50,100]:
  rows=list(csv.DictReader(open(folder/g/f'e0-d{d}-trace.csv')));ax.plot([float(r['seconds']) for r in rows],[float(r['gr_db']) for r in rows],label=f'D{d}')
 ax.set_title(g);ax.set_ylabel('GR / dB');ax.set_ylim(bottom=0);ax.grid(alpha=.2);ax.legend(loc='upper left',ncol=3)
axes[-1].set_xlabel('Zeit / s, 100-ms-Raster');fig.tight_layout();fig.savefig(folder/'gain-reduction.png');fig.savefig(folder/'gain-reduction.svg');plt.close(fig)
for f in folder.glob('*.svg'):f.write_text('\n'.join(line.rstrip() for line in f.read_text().splitlines())+'\n')
print('Objective report, actual EQ curves, GR time series and level-consistency checks complete')
