"""Fixed-level A/B exports and objective stage metrics; no subjective preference inference."""
import argparse,csv,hashlib,json,pathlib,shutil,subprocess,tempfile,zipfile
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import welch,resample_poly
p=argparse.ArgumentParser();p.add_argument('--audits',required=True,help='Parent of audit03-beethoven, audit03-vivaldi, audit03-romeo');p.add_argument('--out',required=True);p.add_argument('--report',required=True);a=p.parse_args();root=pathlib.Path(__file__).resolve().parents[1];out=pathlib.Path(a.out);report=pathlib.Path(a.report);out.mkdir(parents=True,exist_ok=True);report.mkdir(parents=True,exist_ok=True);rate=48000;meter=pyln.Meter(rate)
credits={
 'beethoven':{'artist':'Fulda Symphonic Orchestra, Conductor: Simon Schindler; Performer: Rebekka Herrmann (violine), Kristina Rill (viola)','title':'Beethoven - Symphonie Nr. 5 c-moll, op. 67, excerpts from I and II','license':'(O) EFF Open Audio License v1.0','license_url':'https://web.archive.org/web/20070208085151id_/http://www.eff.org/IP/Open_licenses/20010421_eff_oal_1.0.html','source':'http://www-plan.cs.colorado.edu/henkel/fso/index-en.html'},
 'vivaldi':{'artist':'John Harrison, violin; Robert Turizziani, conductor; Wichita State University Chamber Players','title':'Vivaldi - The Four Seasons, Spring RV 269, excerpts from I and II','license':'CC BY-SA 4.0; recording copyright John Harrison','license_url':'https://creativecommons.org/licenses/by-sa/4.0/','source':'http://JohnHarrisonViolin.com'},
 'romeo':{'artist':'Skidmore College Orchestra; source Musopen','title':'Tchaikovsky - Romeo and Juliet, overture fantasy, excerpts','license':'Public-domain performance dedication by Musopen; attribution retained','license_url':'https://commons.wikimedia.org/wiki/File:Pyotr_Ilyich_Tchaikovsky_-_romeo_and_juliet-_overture-fantasy.ogg','source':'https://musopen.org/'}
}
def read(path):return np.fromfile(path,dtype='<f4').reshape(-1,2).astype(np.float64)
def excerpt(x):
 parts=[]
 for start in [4,16,28]:
  part=x[start*rate:(start+4)*rate].copy();fade=np.linspace(0,1,480);part[:480]*=fade[:,None];part[-480:]*=fade[::-1,None];parts.append(part)
 return np.concatenate(parts)
def metrics(x):
 rms=np.sqrt(np.mean(x*x));peak=np.max(np.abs(x));blocks=x[:len(x)//4800*4800].reshape(-1,4800,2);rms_blocks=np.sqrt(np.mean(blocks*blocks,axis=(1,2)));dbs=20*np.log10(np.maximum(rms_blocks,1e-12));mid=(x[:,0]+x[:,1])*.5;side=(x[:,0]-x[:,1])*.5
 freq,power=welch(x,fs=rate,nperseg=8192,axis=0);power=np.mean(power,axis=1);bands=[np.sum(power[(freq>=lo)&(freq<hi)]) for lo,hi in [(20,160),(160,500),(500,1600),(1600,4500),(4500,9000),(9000,24001)]]
 return {'rms_dbfs':float(20*np.log10(rms)),'sample_peak_dbfs':float(20*np.log10(peak)),'peak_4x_estimate_dbfs':float(20*np.log10(np.max(np.abs(resample_poly(x,4,1,axis=0))))),'lufs':float(meter.integrated_loudness(x)),'crest_db':float(20*np.log10(peak/rms)),'rms_window_p90_p10_db':float(np.percentile(dbs,90)-np.percentile(dbs,10)),'correlation':float(np.corrcoef(x.T)[0,1]),'side_mid_db':float(10*np.log10(max(1e-24,np.mean(side*side))/max(1e-24,np.mean(mid*mid)))),'relative_band_energy_db':[float(10*np.log10(max(1e-24,v)/max(1e-24,np.sum(bands)))) for v in bands]}
credits['beethoven-denselearn']=dict(credits['beethoven'])
all_reports={};folders={}
with tempfile.TemporaryDirectory(dir=out) as tmp:
 base=pathlib.Path(tmp)
 for group in ['Stufendiagnose-0.2','Hoervergleiche-0.3']:
  folder=base/group;folder.mkdir();folders[group]=folder
 for material in credits:
  source=pathlib.Path(a.audits)/('audit03-'+material);rows=list(csv.DictReader(open(source/'stages.csv')));dry=excerpt(read(source/'dry.f32'));values={'dry':dry};properties={'dry':metrics(dry)};stageinfo={}
  for row in rows:
   name=row['file']
   if name=='03-e0-w0':continue
   if name=='03-e50-w50':continue
   values[name]=excerpt(read(source/(name+'.f32')));properties[name]=metrics(values[name]);stageinfo[name]=row
  safe=min(m['lufs']-m['peak_4x_estimate_dbfs']-1 for m in properties.values());target=min(properties['dry']['lufs'],safe);manifest={'credit':credits[material],'sample_rate':rate,'bits':24,'seconds':12,'selection':'Fixed middle four seconds of each 12-second source region (4–8,16–20,28–32), identical 10-ms cut fades. Full 36 s analysis/render precedes export. No cherry-picked preference selection.','matching':'One constant file gain to a common BS.1770 K-weighted integrated LUFS target across both versions and all stages for this material. No section or momentary normalization. Offline 4x peak estimate only, no plugin oversampling.','target_lufs':target,'input_raw_metrics':properties['dry'],'files':{}}
  for name,x in values.items():
   group='Stufendiagnose-0.2' if name.startswith('02-') else 'Hoervergleiche-0.3'
   groups=list(folders) if name=='dry' else [group]
   gain_db=target-properties[name]['lufs'];processed=x*10**(gain_db/20)
   for group in groups:
    dest=folders[group]/material;dest.mkdir(exist_ok=True);file=dest/(('00-Unbearbeitet' if name=='dry' else name)+'.flac');wav=base/'temporary.wav';sf.write(wav,processed,rate,subtype='PCM_24');tags={'ARTIST':credits[material]['artist'],'TITLE':credits[material]['title'],'LICENSE':credits[material]['license'],'LICENSE_URL':credits[material]['license_url'],'SOURCE':credits[material]['source'],'DESCRIPTION':'Derivative excerpt, Stromfinal '+name+'; fixed LUFS match. See METRICS.json and AUDIO-LICENSES.md; no subjective improvement claimed.'};cmd=['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),'-c:a','flac','-compression_level','8']
    for key,value in tags.items():cmd+=['-metadata',key+'='+value]
    subprocess.run(cmd+[str(file)],check=True);wav.unlink();decoded,_=sf.read(file);loud=meter.integrated_loudness(decoded);assert abs(loud-target)<.005
    manifest['files'][group+'/'+str(file.relative_to(folders[group]))]={'version_group':group,'fixed_file_gain_db':gain_db,'raw_metrics':properties[name],'matched_lufs_readback':loud,'stage':stageinfo.get(name,{}),'sha256':hashlib.sha256(file.read_bytes()).hexdigest()}
  all_reports[material]=manifest
  # Each archive carries the exact gain/metrics/rights for its own material files.
  for group,folder in folders.items():
   subset={**manifest,'files':{n.split('/',1)[1]:v for n,v in manifest['files'].items() if v['version_group']==group}};(folder/material/'METRICS.json').write_text(json.dumps(subset,indent=2)+'\n')
 for group,folder in folders.items():
  for name in ['AUDIO-LICENSES.md','SOURCES.json','COMMONS-METADATA.json','COMMONS-LICENSE-WIKITEXT.json','CORPUS.json','ORIGINAL-AUDIO-TAGS.json']:shutil.copyfile(root/'Tests/fixtures/corpus03'/name,folder/name)
  (folder/'beethoven-licence').mkdir()
  for name in ['AUDIO-LICENSE.md','OAL-1.0.html','ORIGINAL-AUDIO-TAGS.json','ORIGINAL-METADATA.json']:shutil.copyfile(root/'Tests/fixtures'/name,folder/'beethoven-licence'/name)
  notice=folder/'AUDIO-LICENSES.md';notice.write_text(notice.read_text().replace('../AUDIO-LICENSE.md','beethoven-licence/AUDIO-LICENSE.md').replace('../ORIGINAL-AUDIO-TAGS.json','beethoven-licence/ORIGINAL-AUDIO-TAGS.json').replace('../OAL-1.0.html','beethoven-licence/OAL-1.0.html'))
  (folder/'BITTE-LESEN.md').write_text('# Stromfinal v0.3 DEV · '+group+'\n\nAlle FLACs sind fest lautheitsangepasst, 48 kHz/Stereo/24 Bit. Pro Material ist 00-Unbearbeitet die gemeinsame Referenz. Identische Ausschnitte; keine abschnittsweise Normalisierung. Sämtliche Dateigains und unbearbeitete Messwerte in den jeweiligen METRICS.json. Die CSV/JSON unterscheidet Pegelverlust, Dynamik, Bandenergie und Stereoänderung; keine subjektiven Hörurteile wurden simuliert.\n\n02-static: gelernter EQ ohne laufende Boostfreigaben; 02-eq: tatsächlicher 0.2-EQ mit Freigaben; clarity/polish/glue/warmth jeweils isoliert. 02-full-50 bedeutet E50/W20, 02-full-100 E100/W100. 03-Dateinamen nennen beide Makros explizit. Für 0 % dient die unbearbeitete Referenz.\n\nLizenzen unterscheiden sich je Aufnahme. Quellen, Originalautoren, Rechtefreigaben und Änderungsangaben sind beigefügt. Die Musik ist kein AGPL-Softwarebestandteil. Diese generischen Aufnahmen ersetzen die konkrete STROMSCORE-Abnahme nicht.\n')
  archive=out/('Stromfinal-0.3-DEV-'+group+'.zip')
  with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
   for f in sorted(folder.rglob('*')):
    if f.is_file():z.write(f,str(f.relative_to(folder)))
  if archive.stat().st_size>=99_000_000:raise SystemExit('Audio archive exceeds repository single-file budget: '+str(archive))
  print('Wrote',archive,archive.stat().st_size,'bytes')
(report/'stage-comparisons.json').write_text(json.dumps(all_reports,indent=2)+'\n')
with open(report/'stage-summary.csv','w',newline='') as f:
 fields=['material','file','lufs_raw_delta','crest_delta_db','dynamic_window_delta_db','correlation_delta','side_mid_delta_db'];w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
 for material,m in all_reports.items():
  ref=m['input_raw_metrics']
  for name,data in m['files'].items():
   p=data['raw_metrics'];w.writerow({'material':material,'file':name,'lufs_raw_delta':p['lufs']-ref['lufs'],'crest_delta_db':p['crest_db']-ref['crest_db'],'dynamic_window_delta_db':p['rms_window_p90_p10_db']-ref['rms_window_p90_p10_db'],'correlation_delta':p['correlation']-ref['correlation'],'side_mid_delta_db':p['side_mid_db']-ref['side_mid_db']})
print('SUCCESS constant-LUFS A/B export, per-file decode checks, objective metrics and separate recording licences')
