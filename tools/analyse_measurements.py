"""Offline analysis of Measurements output. No subjective listening claims."""
import argparse,csv,json,pathlib
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
p=argparse.ArgumentParser();p.add_argument('directory');args=p.parse_args();root=pathlib.Path(args.directory)
plt.rcParams.update({'font.size':10,'axes.spines.top':False,'axes.spines.right':False,'figure.dpi':150})
def load(name):return np.genfromtxt(root/name,delimiter=',',names=True,encoding='utf-8',dtype=None)
def save(name):
 plt.tight_layout();plt.savefig(root/(name+'.png'));plt.savefig(root/(name+'.svg'));plt.close();svg=root/(name+'.svg');svg.write_text('\n'.join(line.rstrip() for line in svg.read_text().splitlines())+'\n')
curve=load('compressor-curve.csv');plt.figure(figsize=(7,4));plt.plot(curve['input_rms_dbfs'],curve['static_gr_db'],label='Statische Kennlinie');plt.plot(curve['input_rms_dbfs'],curve['measured_gr_db'],'--',label='Gemessen: 1-kHz-Sinus, 2 s');plt.xlabel('Eingangs-RMS / dBFS');plt.ylabel('Gain Reduction / dB');plt.title('British Glue · Basiskurve 2:1, Knee 6 dB, Threshold −30 dBFS');plt.grid(alpha=.2);plt.legend();save('compressor-curve')
time=load('attack-release.csv');plt.figure(figsize=(8,4));plt.plot(time['seconds'],time['short_burst_gr_db'],label='100-ms-Burst');plt.plot(time['seconds'],time['long_burst_gr_db'],label='1,5-s-Burst');plt.xlabel('Zeit / s');plt.ylabel('Gain Reduction / dB');plt.title('British Glue · Attack und programmabhängige Erholung');plt.grid(alpha=.2);plt.legend();save('attack-release')
sc=load('sidechain.csv');plt.figure(figsize=(7,4));plt.semilogx(sc['hz'],sc['gr_db'],'o-');plt.xlabel('Sinusfrequenz / Hz, gleicher Spitzenpegel 0,2');plt.ylabel('Gain Reduction / dB');plt.title('British Glue · Sidechain-Hochpass 80 Hz');plt.grid(alpha=.2);save('sidechain')
eq=load('tonal-response.csv');plt.figure(figsize=(7,4));
for profile in ['factory','orchestra']:
 d=eq[eq['profile']==profile];plt.semilogx(d['hz'],d['eq_db'],label=profile)
plt.xlabel('Frequenz / Hz');plt.ylabel('Nominale Korrektur / dB');plt.title('Sechs breite Minimum-Phase-Filter · ENHANCE 100 %');plt.grid(alpha=.2);plt.legend();save('tonal-response')
latency=load('latency.csv');plt.figure(figsize=(7,4));plt.plot(latency['sample'][:16],latency['input'][:16],'o-',label='Input');plt.plot(latency['sample'][:16],latency['neutral'][:16],'.',label='Neutral');plt.plot(latency['sample'][:16],latency['active'][:16],'x',label='Aktiv');plt.xlabel('Sampleindex');plt.ylabel('Amplitude');plt.title('Erste Antwort bei Sample 0 · kein Transportversatz');plt.legend();save('latency')
eqgrid=load('applied-eq-matrix.csv');plt.figure(figsize=(8,4))
for amount in [0,25,50,75,100]:
 d=eqgrid[(eqgrid['material']=='orchestra')&(eqgrid['input_rms']==-35)&(eqgrid['enhance']==amount)&(eqgrid['warmth']==0)];plt.semilogx(d['hz'],d['mean_applied_eq_db'],label=str(amount)+' %')
plt.xlabel('Frequenz / Hz');plt.ylabel('Mittlere angewandte EQ-Kurve / dB');plt.title('Orchester · ENHANCE-Raster · gemittelte Filterkoeffizienten');plt.grid(alpha=.2);plt.legend();save('applied-eq-matrix')
m=load('macro-matrix.csv');plt.figure(figsize=(8,4))
for material in ['synthetic','orchestra']:
 for mode in ['ENHANCE','WARMTH']:
  rows=m[(m['material']==material)&(m['input_rms']==-35)&((m['warmth']==0) if mode=='ENHANCE' else (m['enhance']==0))];amount=rows['enhance'] if mode=='ENHANCE' else rows['warmth'];keep=amount>0;plt.plot(amount[keep],rows['matched_difference_db'][keep],'o-',label=material+' '+mode)
plt.xlabel('Makro / %');plt.ylabel('RMS-angepasstes Differenzsignal / dB relativ Input');plt.title('Tatsächliche Formänderung nach Pegelabgleich');plt.grid(alpha=.2);plt.legend();save('macro-effects')
t=load('real-trace.csv');plt.figure(figsize=(9,5));plt.subplot(211);plt.plot(t['seconds'],t['input_rms'],label='Input RMS');plt.plot(t['seconds'],t['detector_db'],label='Kompressordetektor');plt.plot(t['seconds'],t['threshold'],label='Angewandter Threshold');plt.ylabel('dBFS');plt.legend();plt.subplot(212);plt.plot(t['seconds'],t['gr_db'],color='#a47930');plt.xlabel('Sekunden');plt.ylabel('Tatsächliche GR / dB');plt.title('Orchester · ENHANCE 50 %, WARMTH 50 %');save('real-dynamics')
rows=[]
for row in csv.DictReader(open(root/'renders.csv')):
 x=np.fromfile(root/row['file'],dtype='<f8');n=len(x);k1=int(row['bin1']);k2=int(row['bin2']);sr=int(row['sample_rate']);s=np.abs(np.fft.rfft(x))*2/n;mask=np.ones(len(s),dtype=bool);mask[0]=mask[k1]=False
 result={'module':row['module'],'sample_rate':sr,'amount':float(row['amount']),'work_gain_db':float(row['work_gain_db']),'frequency_hz':k1*sr/n,'second_frequency_hz':k2*sr/n}
 if k2:
  mask[k2]=False;result['imd_db']=float(20*np.log10(max(1e-20,np.linalg.norm(s[mask])/np.linalg.norm(s[[k1,k2]]))))
 else:
  harmonics=np.array([i*k1 for i in range(2,400) if i*k1<n//2],dtype=int);result['thd_db']=float(20*np.log10(max(1e-20,np.linalg.norm(s[harmonics])/s[k1])));mask[harmonics]=False
  other=float(20*np.log10(max(1e-20,np.linalg.norm(s[mask])/s[k1])));result['other_dbc']=other
  if other>-80:raise SystemExit(f'Unexplained nonlinear products exceed -80 dBc: {result}')
 rows.append(result)
 if sr==44100 and k2==0 and 80<k1*sr/n<120 and row['module']=='warmth' and float(row['work_gain_db'])==13 and float(row['amount'])==1:
  plt.figure(figsize=(8,4));plt.plot(np.fft.rfftfreq(n,1/sr),20*np.log10(np.maximum(s,1e-12)));plt.xlim(0,5000);plt.ylim(-180,-20);plt.xlabel('Frequenz / Hz');plt.ylabel('Amplitude / dBFS');plt.title('WARMTH 100 % · 100 Hz, Input −25 dBFS RMS, Referenz +13 dB');plt.grid(alpha=.2);save('warmth-spectrum')
assert latency['neutral'][0]==.5 and np.max(np.abs(latency['input']-latency['neutral']))==0
assert abs(latency['active'][0])>0
for material in ['synthetic','orchestra']:
 for mode in ['enhance','warmth']:
  sel=m[(m['material']==material)&(m[mode]==100)&(m['warmth' if mode=='enhance' else 'enhance']==0)]
  assert np.min(sel['matched_difference_db'])>-24
  assert np.ptp(sel['matched_difference_db'])<.1
summary={'method':'65536 coherent samples after 65536-sample warmup; no window. Modules independently at maximum, input -25 dBFS RMS, fixed work references +13 / +19 / +25 dB (nominal / +6 / +12 dB overload). Other bins include aliased products, numerical leakage and unexplained bins; this finite set is not a global alias guarantee. Values below -140 dBc are numerical floor. IMD intentionally includes musical intermodulation and is not synonymous with aliasing.','nonlinear':rows,'combined_static_eq_min_db':float(np.min(eq['eq_db'])),'combined_static_eq_max_db':float(np.max(eq['eq_db'])),'neutral_first_sample':0,'active_first_sample':0,'neutral_error':0,'effect_matrix_rows':len(m),'real_level_skips':'-18 and -12 dBFS RMS would clip original high-crest orchestra. Synthetic material covers all four levels.','subjective_listening_test_performed':False}
(root/'summary.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
