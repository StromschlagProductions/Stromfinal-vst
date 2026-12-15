"""Export a real orchestral no-shape-change counterexample; no preference is invented."""
import argparse,hashlib,json,pathlib,subprocess,tempfile,zipfile
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import resample_poly
p=argparse.ArgumentParser();p.add_argument('audit');p.add_argument('archive');p.add_argument('report');a=p.parse_args();root=pathlib.Path(a.audit);rate=48000;meter=pyln.Meter(rate)
def read(name):return np.fromfile(root/name,dtype='<f4').reshape(-1,2).astype(np.float64)[4*rate:8*rate].copy()
x=read('dry.f32');y=read('03-e100-w0.f32');scale=np.sum(x*y)/np.sum(y*y);error=20*np.log10(max(1e-20,np.linalg.norm(x-scale*y)/np.linalg.norm(x)));raw_gain=20*np.log10(np.sqrt(np.mean(y*y)/np.mean(x*x)))
if error>-70:raise SystemExit('Selected example is not an effectively gain-only case; report honestly instead of calling it unchanged')
info={'source':'Beethoven / Fulda Symphonic Orchestra / Simon Schindler; original attribution and OAL licence elsewhere in this archive','region':'4–8 seconds of the complete reference montage; same audio and original calibration as main comparison','enhance_percent':100,'warmth_percent':0,'raw_rms_gain_db':float(raw_gain),'shape_error_after_best_constant_gain_db':float(error),'interpretation':'Technical counterexample: essentially only gain, no demonstrated tonal/dynamic improvement. This is not a subjective listening result. Zero/Bypass is a legitimate preference. Each 4 s file receives one constant gain; no within-file gain changes.','files':{}}
items={'A-Unbearbeitet':x,'B-Enhance-100':y};target=min(-27,min(meter.integrated_loudness(v)-20*np.log10(np.max(np.abs(resample_poly(v,4,1,axis=0))))-1 for v in items.values()));info['target_lufs']=float(target)
with tempfile.TemporaryDirectory() as tmp:
 folder=pathlib.Path(tmp)
 for name,v in items.items():
  gain=target-meter.integrated_loudness(v);wav=folder/'temp.wav';sf.write(wav,v*10**(gain/20),rate,subtype='PCM_24');f=folder/(name+'.flac');subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),'-c:a','flac','-metadata','ARTIST=Fulda Symphonic Orchestra, Conductor: Simon Schindler; Performer: Rebekka Herrmann (violine), Kristina Rill (viola)','-metadata','TITLE=Beethoven - Symphony No.5, op.67, quiet counterexample excerpt','-metadata','LICENSE=(O) EFF Open Audio License v1.0; see enclosed full licence and attribution','-metadata','DESCRIPTION=Stromfinal v0.3 DEV gain-only counterexample. Fixed LUFS gain, no subjective improvement claimed.',str(f)],check=True);wav.unlink();decoded,_=sf.read(f);assert abs(meter.integrated_loudness(decoded)-target)<.005;info['files'][f.name]={'fixed_gain_db':float(gain),'sha256':hashlib.sha256(f.read_bytes()).hexdigest()}
 archive=pathlib.Path(a.archive);prefix='Gegenbeispiel-Beethoven-Ruhig/'
 with zipfile.ZipFile(archive,'a',zipfile.ZIP_DEFLATED) as z:
  if any(n.startswith(prefix) for n in z.namelist()):raise SystemExit('Counterexample already present; regenerate base archive before appending')
  for f in folder.glob('*.flac'):z.write(f,prefix+f.name)
  z.writestr(prefix+'MESSWERTE.json',json.dumps(info,indent=2)+'\n')
pathlib.Path(a.report).write_text(json.dumps(info,indent=2)+'\n');print('SUCCESS real counterexample:',round(error,2),'dB shape error; raw gain',round(raw_gain,3),'dB')
