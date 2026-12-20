"""Known, documented linear perturbation of a licensed reference, no subjective judgment."""
import argparse,pathlib,json,hashlib
import numpy as np
from scipy.signal import sosfilt
p=argparse.ArgumentParser();p.add_argument('input');p.add_argument('output');p.add_argument('--body-db',type=float,default=8);p.add_argument('--presence-db',type=float,default=-8);a=p.parse_args();source=pathlib.Path(a.input);dest=pathlib.Path(a.output);x=np.frombuffer(source.read_bytes(),dtype='<f4').reshape(-1,2).astype(np.float64);sos=[]
filters=[{'hz':330,'gain_db':a.body_db,'q':.7},{'hz':2900,'gain_db':a.presence_db,'q':.75}]
for f in filters:
 A=10**(f['gain_db']/40);w=2*np.pi*f['hz']/48000;alpha=np.sin(w)/(2*f['q']);sos.append(np.array([1+alpha*A,-2*np.cos(w),1-alpha*A,1+alpha/A,-2*np.cos(w),1-alpha/A])/(1+alpha/A))
y=sosfilt(np.array(sos),x,axis=0);scale=np.sqrt(np.mean(x*x)/np.mean(y*y));y*=scale
if np.max(np.abs(y))>=1:raise SystemExit('Known perturbation would clip')
dest.write_bytes(y.astype('<f4').tobytes());dest.with_suffix('.json').write_text(json.dumps({'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'known_linear_filters':filters,'sample_rate':48000,'constant_rms_return_gain_db':float(20*np.log10(scale)),'output_sha256':hashlib.sha256(dest.read_bytes()).hexdigest(),'purpose':'Controlled EQ recovery experiment on real licensed music, not an actual bad recording or a subjective listening judgment.'},indent=2)+'\n')
