"""Local-only v0.4 comparison. Input audio and derived audio are never uploaded."""
import argparse,pathlib,subprocess,json,hashlib
p=argparse.ArgumentParser();p.add_argument('--input',required=True);p.add_argument('--learn');p.add_argument('--audit',required=True);p.add_argument('--out',required=True);a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1];out=pathlib.Path(a.out).resolve()
if out==root or out==root.parent:raise SystemExit('Choose a separate private output directory')
out.mkdir(parents=True,exist_ok=True);(out/'.gitignore').write_text('*\n')
def decode(source,name):
 f=pathlib.Path(source).resolve(strict=True)
 info=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','a:0','-show_entries','stream=sample_rate,channels','-of','json',str(f)]))['streams'][0]
 if info['channels']!=2:raise SystemExit('Use the original stereo file')
 dest=out/(name+'.f32');subprocess.run(['ffmpeg','-v','error','-y','-i',str(f),'-map','0:a:0','-f','f32le','-acodec','pcm_f32le',str(dest)],check=True)
 return dest,int(info['sample_rate']),hashlib.sha256(f.read_bytes()).hexdigest()
raw,rate,sha=decode(a.input,'input');command=[str(pathlib.Path(a.audit).resolve(strict=True)),str(raw),str(out/'renders'),str(rate),'native-only'];meta={'input_sha256':sha,'native_sample_rate':rate,'resampling':False,'uploaded':False}
if a.learn:
 learned,learn_rate,learn_sha=decode(a.learn,'learn')
 if rate!=learn_rate:raise SystemExit('Input and LEARN passage must have the same native sample rate')
 command.append(str(learned));meta['learn_sha256']=learn_sha
subprocess.run(command,check=True)
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import resample_poly
meter=pyln.Meter(rate);items={}
for f in sorted((out/'renders').glob('*.f32')):
 x=np.fromfile(f,dtype='<f4').reshape(-1,2).astype(np.float64);loud=meter.integrated_loudness(x);peak=20*np.log10(max(1e-12,np.max(np.abs(resample_poly(x,4,1,axis=0)))));items[f.name]={'raw_lufs':float(loud),'raw_peak_4x_estimate_dbfs':float(peak)}
reference=items['e0-d0.f32']['raw_lufs'];target=min(reference,min(v['raw_lufs']-v['raw_peak_4x_estimate_dbfs']-1 for v in items.values()))
matched=out/'matched';matched.mkdir(exist_ok=True)
for name,item in items.items():
 x=np.fromfile(out/'renders'/name,dtype='<f4').reshape(-1,2);g=target-item['raw_lufs'];dest=matched/(pathlib.Path(name).stem+'.wav');sf.write(dest,x*10**(g/20),rate,subtype='PCM_24');decoded,_=sf.read(dest);loud=meter.integrated_loudness(decoded)
 if abs(loud-target)>.005:raise SystemExit('Decoded LUFS mismatch')
 item.update({'constant_file_gain_db':float(g),'matched_lufs':float(loud),'wav_sha256':hashlib.sha256(dest.read_bytes()).hexdigest()})
meta.update({'target_lufs':float(target),'files':items,'matching':'One constant gain per complete native-rate file. Offline 4x peak guard -1 dBFS estimate. No segment normalization.'});(out/'MANIFEST.json').write_text(json.dumps(meta,indent=2)+'\n');print('Local comparison ready:',matched)
