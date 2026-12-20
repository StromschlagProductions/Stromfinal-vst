"""Local-only preparation of the actual STROMSCORE comparison. No network calls or uploads.
Accepts WAV/FLAC and optional JUCE XML/.vstpreset containing a literal STROMFINAL_STATE.
Other proprietary DAW container formats must first be exported as a VST3 preset.
"""
import argparse,hashlib,json,pathlib,subprocess,xml.etree.ElementTree as ET
p=argparse.ArgumentParser();p.add_argument('--input',required=True);p.add_argument('--learn');p.add_argument('--state02');p.add_argument('--audit',required=True);p.add_argument('--out',required=True);a=p.parse_args();out=pathlib.Path(a.out).resolve();out.mkdir(parents=True,exist_ok=True)
if (out/'.git').exists():raise SystemExit('Choose a separate output directory, not the repository root')
(out/'.gitignore').write_text('*\n')
def convert(source,name):
 source=pathlib.Path(source).resolve();probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(source)]));audio=next(s for s in probe['streams'] if s['codec_type']=='audio');rate=int(audio['sample_rate']);dest=out/name;subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(source),'-f','f32le','-ac','2','-ar',str(rate),str(dest)],check=True);return dest,rate,hashlib.sha256(source.read_bytes()).hexdigest()
raw,rate,checksum=convert(a.input,'input.f32');learn='-';state='-';meta={'input_sha256':checksum,'sample_rate':rate,'resampling':'none; native source rate','processing':'Stereo float32 offline rendering. Fixed source level. Analysis source may be a separate dense passage. No uploads.','state02_supplied':bool(a.state02)}
if a.learn:
 learn,learn_rate,learn_checksum=convert(a.learn,'learn.f32')
 if learn_rate!=rate:raise SystemExit('Input and learning excerpt must have the same native sample rate')
 meta['learn_sha256']=learn_checksum
if a.state02:
 data=pathlib.Path(a.state02).read_bytes();start=data.find(b'<STROMFINAL_STATE');end=data.find(b'</STROMFINAL_STATE>',start)
 if start<0 or end<0:raise SystemExit('No literal Stromfinal state found. Export the v0.2 VST3 preset or provide its processor XML; do not use an undocumented DAW container.')
 xml=ET.fromstring(data[start:end+len(b'</STROMFINAL_STATE>')]);cal=xml.find('CALIBRATION')
 if xml.get('schema')!='2' or cal is None or cal.get('architecture')!='2':raise SystemExit('Expected v0.2 schema/architecture 2')
 values=dict(cal.attrib)
 for param in xml.findall('PARAM'):values[param.get('id')]=param.get('value')
 state=out/'state02.txt';state.write_text(''.join(f'{k} {float(v):.17g}\n' for k,v in values.items()));meta['state02_sha256']=hashlib.sha256(data).hexdigest();meta['saved_parameters']={k:v for k,v in values.items() if k.startswith('sf_')};meta['saved_state_note']='The 02-saved-state-full render includes the saved output gain and bypass. Standard isolated stage renders use Output 0 dB. v0.3 learns anew from the supplied learning passage.'
subprocess.run([a.audit,str(raw),str(out/'renders'),'stromscore',str(learn),str(state),str(rate)],check=True)
# Full-length fixed-LUFS A/B files at the native sample rate. No momentary gain correction.
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import resample_poly
meter=pyln.Meter(rate);items={};reference=None
for file in sorted((out/'renders').glob('*.f32')):
 x=np.fromfile(file,dtype='<f4').reshape(-1,2).astype(np.float64);loud=meter.integrated_loudness(x);peak=20*np.log10(np.max(np.abs(resample_poly(x,4,1,axis=0))));items[file.name]={'lufs':float(loud),'peak_4x_estimate_dbfs':float(peak),'rms_dbfs':float(10*np.log10(np.mean(x*x)))}
 if file.name=='dry.f32':reference=loud
if reference is None or not np.isfinite(reference):raise SystemExit('No valid dry reference')
target=min(reference,min(v['lufs']-v['peak_4x_estimate_dbfs']-1 for v in items.values()));matched=out/'matched';matched.mkdir(exist_ok=True)
for name,item in items.items():
 x=np.fromfile(out/'renders'/name,dtype='<f4').reshape(-1,2).astype(np.float64);file=matched/(pathlib.Path(name).stem+'.wav');file_gain=target-item['lufs'];sf.write(file,x*10**(file_gain/20),rate,subtype='PCM_24');decoded,_=sf.read(file);readback=meter.integrated_loudness(decoded)
 if abs(readback-target)>.005:raise SystemExit('LUFS readback mismatch')
 item.update({'fixed_file_gain_db':float(file_gain),'matched_lufs':float(readback),'wav_sha256':hashlib.sha256(file.read_bytes()).hexdigest()})
meta['matched_target_lufs']=float(target);meta['files']=items;meta['matching']='One constant gain per complete file, common BS.1770 integrated target, offline 4x peak guard -1 dBFS estimate; no section normalization. Native sample rate, PCM24.'
(out/'STROMSCORE-MANIFEST.json').write_text(json.dumps(meta,indent=2)+'\n');print('Local matched comparison ready:',matched)
