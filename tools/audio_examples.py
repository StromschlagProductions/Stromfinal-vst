"""Produce licensed FLAC comparisons from real Measurements renders. Offline fixed gains only."""
import argparse,hashlib,json,pathlib,shutil,subprocess,tempfile,zipfile
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
p=argparse.ArgumentParser();p.add_argument('measurements');p.add_argument('out');a=p.parse_args();root=pathlib.Path(__file__).resolve().parents[1];m=pathlib.Path(a.measurements);out=pathlib.Path(a.out);out.mkdir(parents=True,exist_ok=True)
names={'dry':'01-Unbearbeitet','e50-w0':'02-Enhance-50','e100-w0':'03-Enhance-100','e0-w50':'04-Warmth-50','e0-w100':'05-Warmth-100','e50-w50':'06-Enhance-50-Warmth-50'}
rate=48000;meter=pyln.Meter(rate);audio={};stats={}
for key in names:
 x=np.fromfile(m/(key+'.f32'),dtype='<f4').reshape(-1,2).astype(np.float64)
 # Middle eight seconds of each 12-second section, preserving all three intensity regions.
 x=np.concatenate([x[int((i*12+2)*rate):int((i*12+10)*rate)] for i in range(3)])
 fade=np.linspace(0,1,480)
 for i in range(3):x[i*8*rate:i*8*rate+480]*=fade[:,None];x[(i+1)*8*rate-480:(i+1)*8*rate]*=fade[::-1,None]
 audio[key]=x;stats[key]={'lufs_before_file_gain':meter.integrated_loudness(x),'peak_dbfs_before_file_gain':20*np.log10(np.max(np.abs(x)))}
raw_gain=min(0,-1-max(v['peak_dbfs_before_file_gain'] for v in stats.values()))
target=min(v['lufs_before_file_gain'] for v in stats.values())
# Allow <= -1 dBFS sample peak for every matched file, using one common target.
target=min(target,min(v['lufs_before_file_gain']-v['peak_dbfs_before_file_gain']-1 for v in stats.values()))
artist='Fulda Symphonic Orchestra, Conductor: Simon Schindler; Performer: Rebekka Herrmann (violine), Kristina Rill (viola)'
manifest={'format':'FLAC PCM24, stereo, 48000 Hz, 24 seconds','plugin_input_rms_dbfs':-27,'edits':'Engine renders full 36 s reference after full learning. Listening files take middle 8 s of each 12 s region, with 10 ms fades.','raw_common_file_gain_db':raw_gain,'matched_target_lufs':target,'matching':'One constant gain per file. ITU-R BS.1770 K-weighted integrated loudness using pyloudnorm. No real-time normalization, compression or limiting added offline. Sample peak guard -1 dBFS.','license':'(O) EFF Open Audio License v1.0; original attribution retained; full license enclosed.','files':{}}
with tempfile.TemporaryDirectory(dir=out) as tmp:
 folder=pathlib.Path(tmp)
 for mode in ['Originalpegel','Lautheitsangepasst']:
  (folder/mode).mkdir()
  for key,label in names.items():
   g=raw_gain if mode=='Originalpegel' else target-stats[key]['lufs_before_file_gain'];x=audio[key]*10**(g/20);wav=folder/'temporary.wav';sf.write(wav,x,rate,subtype='PCM_24');f=folder/mode/(label+'.flac')
   command=['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),'-c:a','flac','-compression_level','8']
   tags={'ARTIST':artist,'TITLE':'Symphonie Nr. 5 c-moll, op. 67','COMPOSER':'Ludwig van Beethoven','CONDUCTOR':'Simon Schindler','ENSEMBLE':'Fulda Symphonic Orchestra','DATE':'2002-03-10','LOCATION':'Grosser Saal der Orangerie Fulda','LICENSE':'(O) EFF Open Audio License v1.0; see enclosed OAL-1.0.html','SOURCE':'http://www-plan.cs.colorado.edu/henkel/fso/index-en.html','DESCRIPTION':f'Stromfinal v0.2 DEV comparison: {label}, {mode}. Movements I and II excerpts. Derivative under OAL-1.0.'}
   for k,v in tags.items():command+=['-metadata',k+'='+v]
   subprocess.run(command+[str(f)],check=True);wav.unlink()
   manifest['files'][str(f.relative_to(folder))]={**stats[key],'fixed_file_gain_db':g,'measured_lufs':meter.integrated_loudness(x),'sample_peak_dbfs':20*np.log10(np.max(np.abs(x))),'sha256':hashlib.sha256(f.read_bytes()).hexdigest()}
 for name in ['AUDIO-LICENSE.md','OAL-1.0.html','ORIGINAL-AUDIO-TAGS.json','ORIGINAL-METADATA.json']:
  shutil.copyfile(root/'Tests/fixtures'/name,folder/name)
 (folder/'MESSWERTE.json').write_text(json.dumps(manifest,indent=2)+'\n')
 (folder/'BITTE-LESEN.md').write_text('# Stromfinal v0.2 DEV · Orchestervergleich\n\n24 Sekunden, Beethoven / Fulda Symphonic Orchestra / Simon Schindler; vollständige Originalattribution und OAL-Lizenz liegen bei.\n\n`Originalpegel`: gleicher Plugin-Eingang und gleicher fester Dateigain für alle Varianten. `Lautheitsangepasst`: zusätzlich je Datei ein fester, gemessener LUFS-Abgleich. Werte in MESSWERTE.json. ENHANCE umfasst EQ, Clarity, Harmonic Polish und British Glue; WARMTH ist unabhängig. Keine erfundenen Hörurteile. Diese historische Aufnahme ersetzt nicht die praktische Abnahme mit STROMSCORE.\n\nZum Vergleichen jeweils nur eine Datei abspielen, gleiche Stelle vergleichen und Ausgangslautstärke angenehm einstellen.\n')
 with zipfile.ZipFile(out/'Stromfinal-0.2-DEV-Audio-Vergleiche.zip','w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for f in sorted(folder.rglob('*')):
   if f.is_file():z.write(f,str(f.relative_to(folder)))
(m/'audio-comparison.json').write_text(json.dumps(manifest,indent=2)+'\n')
print('Audio comparison archive:',out/'Stromfinal-0.2-DEV-Audio-Vergleiche.zip')
