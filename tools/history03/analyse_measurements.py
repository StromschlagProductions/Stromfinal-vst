"""Reproducible technical checks, not a listening preference test."""
import argparse,csv,json,pathlib
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
p=argparse.ArgumentParser();p.add_argument('directory');a=p.parse_args();root=pathlib.Path(a.directory);plt.rcParams.update({'figure.dpi':150,'font.size':10,'axes.spines.top':False,'axes.spines.right':False})
def save(name):
 plt.tight_layout();plt.savefig(root/(name+'.png'));plt.savefig(root/(name+'.svg'));plt.close();f=root/(name+'.svg');f.write_text('\n'.join(x.rstrip() for x in f.read_text().splitlines())+'\n')
rows=[]
for row in csv.DictReader(open(root/'renders.csv')):
 x=np.fromfile(root/row['file'],dtype='<f8');n=len(x);k=int(row['bin1']);k2=int(row['bin2']);s=np.abs(np.fft.rfft(x))*2/n;mask=np.ones(len(s),bool);mask[0]=mask[k]=False
 r={'module':row['module'],'sample_rate':int(row['sample_rate']),'frequency_hz':k*int(row['sample_rate'])/n,'second_frequency_hz':k2*int(row['sample_rate'])/n,'work_gain_db':float(row['work_gain_db']),'amount':float(row['amount'])}
 if k2:
  mask[k2]=False;r['imd_dbc']=float(20*np.log10(max(1e-20,np.linalg.norm(s[mask])/np.linalg.norm(s[[k,k2]]))))
 else:
  h=np.array([i*k for i in range(2,400) if i*k<n//2],int);r['thd_dbc']=float(20*np.log10(max(1e-20,np.linalg.norm(s[h])/s[k])));mask[h]=False;r['other_dbc']=float(20*np.log10(max(1e-20,np.linalg.norm(s[mask])/s[k])));r['fundamental_gain_db']=float(20*np.log10(s[k]/(10**(-25/20)*np.sqrt(2))))
  for harmonic in [2,3]:r[f'h{harmonic}_dbc']=float(20*np.log10(max(1e-20,s[harmonic*k]/s[k]))) if harmonic*k<len(s) else None
  if r['module']=='warmth3' and r['other_dbc']>-80:raise SystemExit('Alias/unexplained gate failed: '+str(r))
 rows.append(r)
lat=np.genfromtxt(root/'latency.csv',delimiter=',',names=True);assert np.max(np.abs(lat['input']-lat['neutral']))==0;assert lat['active'][0]!=0
levels=np.genfromtxt(root/'level-matrix.csv',delimiter=',',names=True);assert np.max(levels['max_gr']-3*levels['enhance']/100)<1e-5
for mode in ['enhance','warmth']:
 d=levels[levels[mode]==100];assert np.ptp(d['difference_db'])<.01
plt.figure(figsize=(8,4))
for module in ['warmth2','warmth3']:
 for harmonic in [2,3]:
  r=[r for r in rows if r['module']==module and r['sample_rate']==48000 and r['work_gain_db']==9 and r['second_frequency_hz']==0 and 999<r['frequency_hz']<1001];plt.plot([v['amount']*100 for v in r],[max(-140,v[f'h{harmonic}_dbc']) for v in r],'o-',label=module+' H'+str(harmonic))
plt.ylim(-100,-15);plt.xlabel('WARMTH / %');plt.ylabel('Oberton relativ zum Grundton / dBc');plt.title('Isolierte Farbe · 1 kHz, −25 dBFS RMS, gleicher Referenzgain +9 dB');plt.grid(alpha=.2);plt.legend();save('warmth-harmonics')
plt.figure(figsize=(8,4))
for module in ['warmth2','warmth3']:
 r=[r for r in rows if r['module']==module and r['sample_rate']==48000 and r['work_gain_db']==9 and r['amount']==1 and r['second_frequency_hz']==0];plt.semilogx([v['frequency_hz'] for v in r],[v['fundamental_gain_db'] for v in r],'o-',label=module)
plt.xlabel('Sinusfrequenz / Hz');plt.ylabel('Grundtonverstärkung / dB');plt.title('Grundtonveränderung, WARMTH 100 % · keine Qualitätswertung');plt.grid(alpha=.2);plt.legend();save('warmth-fundamental')
c=np.genfromtxt(root/'compressor-curve.csv',delimiter=',',names=True);plt.figure(figsize=(8,4));plt.plot(c['detector_dbfs'],c['maximum_applied_gr_db']);plt.axhline(3,color='grey',linestyle='--');plt.xlabel('Detektorpegel / dBFS');plt.ylabel('Angewandte Gain Reduction / dB');plt.title('ENHANCE 100 % · feste Schwelle −30 dBFS · maximal 3 dB');plt.grid(alpha=.2);save('glue-budget')
d=np.genfromtxt(root/'attack-release.csv',delimiter=',',names=True);plt.figure(figsize=(8,4));plt.plot(d['seconds'],d['short_gr'],label='100-ms-Burst');plt.plot(d['seconds'],d['long_gr'],label='1,5-s-Burst');plt.xlabel('Sekunden');plt.ylabel('Tatsächliche GR / dB');plt.title('35-ms-Attack · programmabhängige Erholung');plt.legend();plt.grid(alpha=.2);save('attack-release')
summary={'nonlinear':rows,'spectral_cases':len(rows),'method':'65536 coherent samples after 65536-sample warmup; no window. Nominal reference +9 dB, +6/+12 dB overload. Modules isolated, same input and gain. Unexplained bins include aliases and numerical leakage; finite raster is not a global alias guarantee. IMD includes intended intermodulation.','first_neutral_sample':0,'first_active_sample':0,'neutral_error':0,'maximum_actual_gr_db':float(np.max(levels['max_gr'])),'listening_preference_test_performed':False}
(root/'summary.json').write_text(json.dumps(summary,indent=2)+'\n');print('SUCCESS technical analysis:',len(rows),'spectral cases; zero transport shift and GR budget checked')
