"""Fetch hash-pinned, attributed research recordings and build fixed-level montages.
No user recordings are uploaded. For private material use stromscore_compare.py.
"""
import argparse,hashlib,json,pathlib,subprocess,urllib.request
import numpy as np
p=argparse.ArgumentParser();p.add_argument('out');p.add_argument('--cache',required=True);a=p.parse_args();root=pathlib.Path(__file__).resolve().parents[1];cache=pathlib.Path(a.cache);out=pathlib.Path(a.out);cache.mkdir(parents=True,exist_ok=True);out.mkdir(parents=True,exist_ok=True)
sources=json.loads((root/'Tests/fixtures/corpus03/SOURCES.json').read_text());audio={};tags={}
for s in sources:
 f=cache/s['file']
 if not f.exists():
  req=urllib.request.Request(s['url'],headers={'User-Agent':'StromfinalDevelopment/0.3 (https://github.com/StromschlagProductions/Stromfinal-vst)'})
  with urllib.request.urlopen(req,timeout=60) as response:f.write_bytes(response.read())
 if hashlib.sha256(f.read_bytes()).hexdigest()!=s['sha256']:raise SystemExit('Source checksum mismatch: '+str(f))
 decoded=subprocess.check_output(['ffmpeg','-hide_banner','-loglevel','error','-i',str(f),'-f','f32le','-ac','2','-ar','48000','-']);audio[s['key']]=np.frombuffer(decoded,dtype='<f4').reshape(-1,2).astype(np.float64)
 tags[s['key']]=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_format','-of','json',str(f)]))
# Three fixed 12-second regions each, with one common gain per corpus, never section normalization.
specs={'vivaldi':[('vivaldi-allegro',12),('vivaldi-largo',20),('vivaldi-allegro',110)],'romeo':[('romeo',15),('romeo',300),('romeo',700)]};manifest={}
for name,segments in specs.items():
 parts=[]
 for key,start in segments:
  x=audio[key][start*48000:(start+12)*48000].copy()
  if len(x)!=12*48000:raise SystemExit('Source segment outside recording')
  fade=np.linspace(0,1,480);x[:480]*=fade[:,None];x[-480:]*=fade[::-1,None];parts.append(x)
 x=np.concatenate(parts);scale=10**(-27/20)/np.sqrt(np.mean(x*x));x*=scale
 # Retain relative dynamics; use only a common extra attenuation if a high crest factor needs it.
 if np.max(np.abs(x))>10**(-3/20):
  extra=10**(-3/20)/np.max(np.abs(x));x*=extra;scale*=extra
 data=x.astype('<f4').tobytes();f=out/(name+'.f32');f.write_bytes(data);manifest[name]={'file':f.name,'sample_rate':48000,'channels':2,'seconds':36,'segments':segments,'gain_db':float(20*np.log10(scale)),'rms_dbfs':float(10*np.log10(np.mean(x*x))),'peak_dbfs':float(20*np.log10(np.max(np.abs(x)))),'sha256':hashlib.sha256(data).hexdigest(),'edits':'12 s regions joined, 10 ms fades, one common fixed gain; no section normalization. Peak guard uses another common attenuation only.'}
(out/'CORPUS.json').write_text(json.dumps(manifest,indent=2)+'\n');(out/'ORIGINAL-AUDIO-TAGS.json').write_text(json.dumps(tags,indent=2)+'\n');print(json.dumps(manifest,indent=2))
