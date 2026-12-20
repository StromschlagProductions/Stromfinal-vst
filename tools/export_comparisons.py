"""Export licensed real-music comparisons with fixed file gains and verifiable metrics."""
import argparse,pathlib,json,csv,hashlib,subprocess,shutil,zipfile
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import resample_poly
p=argparse.ArgumentParser();p.add_argument('--work',required=True);p.add_argument('--out',required=True);p.add_argument('--repo',default='.');a=p.parse_args();work=pathlib.Path(a.work);out=pathlib.Path(a.out);repo=pathlib.Path(a.repo);out.mkdir(parents=True,exist_ok=True);report=repo/'docs/messungen';report.mkdir(parents=True,exist_ok=True)
meter=pyln.Meter(48000)
credits={
 'beethoven':{'ARTIST':'Fulda Symphonic Orchestra, Conductor: Simon Schindler; Performer: Rebekka Herrmann (violine), Kristina Rill (viola)','TITLE':'Beethoven Symphony No.5, op.67, excerpts from I and II','LICENSE':'(O) EFF Open Audio License v1.0','LICENSE_URL':'https://web.archive.org/web/20070208085151id_/http://www.eff.org/IP/Open_licenses/20010421_eff_oal_1.0.html','SOURCE':'http://www-plan.cs.colorado.edu/henkel/fso/index-en.html'},
 'vivaldi':{'ARTIST':'John Harrison, violin; Robert Turizziani, conductor; Wichita State University Chamber Players','TITLE':'Vivaldi The Four Seasons, Spring RV269, excerpts from I and II','LICENSE':'CC BY-SA 4.0; recording copyright John Harrison','LICENSE_URL':'https://creativecommons.org/licenses/by-sa/4.0/','SOURCE':'http://JohnHarrisonViolin.com'},
 'romeo':{'ARTIST':'Skidmore College Orchestra; source Musopen','TITLE':'Tchaikovsky Romeo and Juliet overture-fantasy, excerpts','LICENSE':'Public-domain performance dedication by Musopen; attribution retained','LICENSE_URL':'https://commons.wikimedia.org/wiki/File:Pyotr_Ilyich_Tchaikovsky_-_romeo_and_juliet-_overture-fantasy.ogg','SOURCE':'https://musopen.org/'}
}
def excerpt(x):
 parts=[]
 for lo in (4,16,28):
  part=x[lo*48000:(lo+4)*48000].copy();ramp=np.linspace(0,1,480);part[:480]*=ramp[:,None];part[-480:]*=ramp[::-1,None];parts.append(part)
 return np.concatenate(parts)
def metrics(x):
 power=np.mean(x*x);peak=np.max(np.abs(x));blocks=x[:len(x)//4800*4800].reshape(-1,4800,2);rms=10*np.log10(np.maximum(1e-24,np.mean(blocks*blocks,axis=(1,2))))
 return {'lufs':float(meter.integrated_loudness(x)),'rms_dbfs':float(10*np.log10(max(1e-24,power))),'sample_peak_dbfs':float(20*np.log10(max(1e-12,peak))),'peak_4x_estimate_dbfs':float(20*np.log10(max(1e-12,np.max(np.abs(resample_poly(x,4,1,axis=0)))))),'crest_db':float(20*np.log10(max(1e-12,peak)/max(1e-12,np.sqrt(power)))),'rms_100ms_p90_p10_db':float(np.percentile(rms,90)-np.percentile(rms,10)),'correlation':float(np.corrcoef(x.T)[0,1]),'side_mid_db':float(10*np.log10(max(1e-24,np.mean((x[:,0]-x[:,1])**2))/max(1e-24,np.mean((x[:,0]+x[:,1])**2))))}
def load(path):return np.fromfile(path,dtype='<f4').reshape(-1,2).astype(np.float64)
def rights(folder):
 for source,name in [(repo/'Tests/fixtures/corpus03/AUDIO-LICENSES.md','AUDIO-LICENSES.md'),(repo/'Tests/fixtures/corpus03/SOURCES.json','SOURCES.json'),(repo/'Tests/fixtures/corpus03/COMMONS-METADATA.json','COMMONS-METADATA.json'),(repo/'Tests/fixtures/corpus03/COMMONS-LICENSE-WIKITEXT.json','COMMONS-LICENSE-WIKITEXT.json')]:shutil.copyfile(source,folder/name)
 legacy=folder/'beethoven-licence';legacy.mkdir(exist_ok=True)
 for name in ['OAL-1.0.html','AUDIO-LICENSE.md','ORIGINAL-AUDIO-TAGS.json','ORIGINAL-METADATA.json']:shutil.copyfile(repo/'Tests/fixtures'/name,legacy/name)
 p=folder/'AUDIO-LICENSES.md';p.write_text(p.read_text()+'\nCurrent export: Stromfinal v0.4 DEV / constant loudness matching / 12-second derivative excerpts. Full Beethoven OAL licence and original metadata in beethoven-licence/. Vivaldi derivative FLACs are CC BY-SA 4.0, same attribution and licence link in FLAC tags. Musopen performance dedication evidence is retained in COMMONS-LICENSE-WIKITEXT.json. Known Beethoven perturbation is an explicitly documented additional linear EQ change; not an original defective recording.\n')
allmetrics={}
for group in ['beethoven','vivaldi','romeo','beethoven-perturbed','beethoven-deficit']:
 folder=out/('Stromfinal-0.4-DEV-Kontrollvergleich' if group.startswith('beethoven-') else 'Stromfinal-0.4-DEV-Hoervergleiche');folder.mkdir(exist_ok=True);dest=folder/group;dest.mkdir(exist_ok=True);audit=work/('audit04checked-'+group);data={f.stem:excerpt(load(f)) for f in audit.glob('*.f32')}
 if group.startswith('beethoven-'):
  data['source-before-known-EQ']=excerpt(load(work/'corpus03/beethoven.f32'));shutil.copyfile(work/('corpus03/'+group+'.json'),dest/'KNOWN-PERTURBATION.json')
 raw={k:metrics(v) for k,v in data.items()};target=min(raw['e0-d0']['lufs'],min(v['lufs']-v['peak_4x_estimate_dbfs']-1 for v in raw.values()));items={}
 for name,x in sorted(data.items()):
  g=target-raw[name]['lufs'];file=dest/(name+'.flac');tmp=work/'export04.wav';sf.write(tmp,x*10**(g/20),48000,subtype='PCM_24');cmd=['ffmpeg','-v','error','-y','-i',str(tmp),'-c:a','flac']
  for key,val in credits['beethoven' if group.startswith('beethoven-') else group].items():cmd+=['-metadata',key+'='+val]
  cmd+=['-metadata','comment=Stromfinal v0.4 DEV derivative excerpt. Fixed LUFS gain; no subjective improvement claimed. See METRICS.json, AUDIO-LICENSES.md and known-perturbation metadata where present.',str(file)];subprocess.run(cmd,check=True);decoded,_=sf.read(file);after=metrics(decoded)
  if abs(after['lufs']-target)>.005:raise SystemExit('Fixed gain LUFS readback mismatch')
  items[file.name]={'raw_metrics':raw[name],'constant_file_gain_db':float(g),'matched_metrics':after,'sha256':hashlib.sha256(file.read_bytes()).hexdigest()}
 for f in audit.glob('*.csv'):shutil.copyfile(f,dest/f.name)
 meta={'group':group,'target_lufs':float(target),'sample_rate':48000,'source_regions_in_36s_montage':[[4,8],[16,20],[28,32]],'crossfades':'10ms fade in/out each region, identical for all variants','matching':'One constant gain per whole 12s file, common BS.1770 integrated target, offline 4x peak guard -1 dBFS estimate. No segment normalizer.','files':items,'actual_stromscore':False,'subjective_listening_verdict':None};(dest/'METRICS.json').write_text(json.dumps(meta,indent=2)+'\n');allmetrics[group]=meta
 # Keep only compact objective results in the source package; raw renders stay outside the repository.
 d=report/group;d.mkdir(exist_ok=True)
 for f in dest.glob('*.csv'):shutil.copyfile(f,d/f.name)
 if group.startswith('beethoven-'):shutil.copyfile(dest/'KNOWN-PERTURBATION.json',d/'KNOWN-PERTURBATION.json')
for folder in out.glob('Stromfinal-0.4-DEV-*'):
 if not folder.is_dir():continue
 rights(folder);(folder/'README.txt').write_text('Stromfinal v0.4 DEV. Same excerpt at fixed integrated loudness. eXX=ENHANCE, dXX=DYNAMICS; e0-d0 is unprocessed. Each group has separate dry, EQ-only, compressor-only and combined 0/25/50/75/100 comparisons. METRICS.json documents every constant file gain, raw/decoded loudness, separate peaks and SHA256. CSV files contain real EQ curves and temporal gain reduction. Controlled perturbation files are explicitly artificial linear EQ changes of real licensed music. No subjective improvement is claimed; no actual STROMSCORE source was supplied.\n')
 with zipfile.ZipFile(out/(folder.name+'.zip'),'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
  for f in sorted(folder.rglob('*')):
   if f.is_file():z.write(f,str(f.relative_to(folder)))
(report/'audio-comparisons.json').write_text(json.dumps(allmetrics,indent=2)+'\n');print('Exported',sum(len(v['files']) for v in allmetrics.values()),'fixed-LUFS FLACs; all decoded gains verified')
