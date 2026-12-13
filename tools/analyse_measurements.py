"""Reproducible plots and numerical gates for tools/measure.cpp. No audio alteration."""
import argparse,csv,json,pathlib
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
p=argparse.ArgumentParser();p.add_argument('directory');args=p.parse_args();root=pathlib.Path(args.directory)
plt.rcParams.update({'font.size':10,'axes.spines.top':False,'axes.spines.right':False,'figure.dpi':150})
def load(name):return np.genfromtxt(root/name,delimiter=',',names=True)
def save(name):
 plt.tight_layout();plt.savefig(root/(name+'.png'));plt.savefig(root/(name+'.svg'));plt.close()
curve=load('compressor-curve.csv');plt.figure(figsize=(7,4));plt.plot(curve['input_rms_dbfs'],curve['static_gr_db'],label='Statische Kennlinie');plt.plot(curve['input_rms_dbfs'],curve['measured_gr_db'],'--',label='Gemessen: 1-kHz-Sinus, 2 s');plt.xlabel('Eingangs-RMS / dBFS');plt.ylabel('Gain Reduction / dB');plt.title('British Glue · 2:1, 6 dB Knee, Threshold −18 dBFS');plt.grid(alpha=.2);plt.legend();save('compressor-curve')
time=load('attack-release.csv');plt.figure(figsize=(8,4));plt.plot(time['seconds'],time['short_burst_gr_db'],label='100-ms-Burst');plt.plot(time['seconds'],time['long_burst_gr_db'],label='1,5-s-Burst');plt.xlabel('Zeit / s');plt.ylabel('Gain Reduction / dB');plt.title('British Glue · Attack und programmabhängige Erholung');plt.grid(alpha=.2);plt.legend();save('attack-release')
sc=load('sidechain.csv');plt.figure(figsize=(7,4));plt.semilogx(sc['hz'],sc['gr_db'],'o-');plt.xlabel('Sinusfrequenz / Hz, gleicher Spitzenpegel 0,65');plt.ylabel('Gain Reduction / dB');plt.title('British Glue · Wirkung der Sidechain-Hochpassgewichtung');plt.grid(alpha=.2);save('sidechain')
eq=load('tonal-response.csv');plt.figure(figsize=(7,4));plt.semilogx(eq['hz'],eq['eq_db'],color='#b77f2d');plt.xlabel('Frequenz / Hz');plt.ylabel('Kombinierte Korrektur / dB');plt.title('Tonal Balance · Vier Bells an der statischen −1,5-dB-Grenze');plt.grid(alpha=.2);save('tonal-response')
latency=load('latency.csv');plt.figure(figsize=(7,4));plt.stem(latency['sample'][:16],latency['input'][:16],linefmt='grey',markerfmt='o',basefmt=' ');plt.plot(latency['sample'][:16],latency['neutral'][:16],'.',label='Neutral');plt.plot(latency['sample'][:16],latency['active'][:16],'x',label='Aktiv');plt.xlabel('Sampleindex');plt.ylabel('Amplitude');plt.title('Kein Transportversatz · erste Antwort bei Sample 0');plt.legend();save('latency')
rows=[]
for row in csv.DictReader(open(root/'renders.csv')):
 x=np.fromfile(root/row['file'],dtype='<f8');n=len(x);k1=int(row['bin1']);k2=int(row['bin2']);sr=int(row['sample_rate']);spectrum=np.abs(np.fft.rfft(x))*2/n
 mask=np.ones(len(spectrum),dtype=bool);mask[0]=False;mask[k1]=False
 result={'sample_rate':sr,'frequency_hz':k1*sr/n,'second_frequency_hz':k2*sr/n}
 if k2:
  mask[k2]=False;result['imd_db']=float(20*np.log10(max(1e-18,np.linalg.norm(spectrum[mask])/np.linalg.norm(spectrum[[k1,k2]]))))
 else:
  harmonics=np.array([i*k1 for i in range(2,20) if i*k1<n//2],dtype=int)
  result['thd_db']=float(20*np.log10(max(1e-18,np.linalg.norm(spectrum[harmonics])/spectrum[k1])));mask[harmonics]=False
  other=float(20*np.log10(max(1e-18,np.linalg.norm(spectrum[mask]))));result['other_dbfs']=other
  # Includes aliased products, numerical leakage and all unexplained bins.
  if other>-85:raise SystemExit(f'Unexplained nonlinear products exceed -85 dBFS: {result}')
 rows.append(result)
 if sr==44100 and k2==0 and 80<k1*sr/n<120:
  plt.figure(figsize=(8,4));plt.plot(np.fft.rfftfreq(n,1/sr),20*np.log10(np.maximum(spectrum,1e-9)));plt.xlim(0,5000);plt.ylim(-180,0);plt.xlabel('Frequenz / Hz');plt.ylabel('Amplitude / dBFS');plt.title('Wärme 100 % · 100-Hz-Sinus, Peak 0,9, 44,1 kHz');plt.grid(alpha=.2);save('warmth-spectrum')
summary={'method':'65536 coherent samples after 65536-sample warmup; no window. Unity Enhance=0, Warmth=100%, Output=0. Other bins include aliasing and numerical leakage, not a global alias guarantee. Values below -140 dBFS are treated as numerical floor.','nonlinear':rows,'combined_static_eq_min_db':float(np.min(eq['eq_db'])),'neutral_first_sample':int(latency['sample'][np.flatnonzero(latency['neutral'])[0]]),'active_first_sample':int(latency['sample'][np.flatnonzero(latency['active'])[0]]),'neutral_error':float(np.max(np.abs(latency['input']-latency['neutral'])))}
(root/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps(summary,indent=2))
