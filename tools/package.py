"""DEV packages only. Never installs plugins or publishes a release."""
import argparse,hashlib,json,pathlib,subprocess,zipfile,platform,datetime,re
p=argparse.ArgumentParser();p.add_argument('--build',required=True);p.add_argument('--platform',required=True);p.add_argument('--out',required=True);p.add_argument('--tests');p.add_argument('--juce');a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1];build=pathlib.Path(a.build).resolve();out=pathlib.Path(a.out).resolve();out.mkdir(parents=True,exist_ok=True)
version=(root/'VERSION').read_text().strip();short='.'.join(version.split('.')[:2]);label='v'+short;prefix='Stromfinal-v'+short
bundle=build/'Stromfinal_artefacts'/'Release'/'VST3'/'Stromfinal.vst3'
if not bundle.is_dir():raise SystemExit('Missing VST3 bundle')
juce=next((x for x in ([pathlib.Path(a.juce)] if a.juce else [])+[root/'third_party/JUCE',build/'_deps/juce-src'] if (x/'LICENSE.md').exists()),None)
if juce is None:raise SystemExit('Complete JUCE source missing')
commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
metadata=json.loads(re.sub(r',([\s]*[}\]])',r'\1',(bundle/'Contents/Resources/moduleinfo.json').read_text()))
if metadata['Name']!='Stromfinal' or metadata['Version']!=version:raise SystemExit('Unexpected plugin identity')
info={**json.loads((root/'docs/BUILDINFO.json').read_text()),'version':version,'gui_version':label,'numeric_version':version,'source_commit':commit,'build_platform':platform.platform(),'created_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'juce_commit':'f72bad64d29715216226685810c5196bd0d79d77','stromclip_final_reference_tag':'v1.0','stromclip_final_reference_commit':'1dbd5a908664a2178f76e49331c991c08dc03e85','calibration_architecture':5,'windows_zip_layout':'bundle-only with legal notices inside Resources/Licenses','official_release':True}
font_hash=hashlib.sha256((root/'Assets/fonts/selawkb.ttf').read_bytes()).hexdigest()
if font_hash!='f0db5e174a90e0956ad7d2844bdca1d5e6da92ec65b2c04e57ba9b180668c904':raise SystemExit('Unexpected product font resource')
info['product_font_sha256']=font_hash
(root/'docs/BUILDINFO.json').write_text(json.dumps(info,indent=2)+'\n')
def tree(z,source,target,excluded=(),skip_raw=False):
 for f in sorted(source.rglob('*')):
  if f.is_file() and not any(x in f.relative_to(source).parts for x in excluded) and not(skip_raw and f.suffix in ('.f32','.f64')):z.write(f,str(pathlib.PurePosixPath(target)/f.relative_to(source).as_posix()))
binary=out/f'{prefix}-{a.platform}-VST3.zip'
legal='Stromfinal.vst3/Contents/Resources/Licenses/'
with zipfile.ZipFile(binary,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
 # Only the complete plug-in folder; licences and the source reference live inside it.
 tree(z,bundle,'Stromfinal.vst3')
 for target,file in [('Stromfinal-LICENSE.txt','LICENSE'),('THIRD_PARTY.md','THIRD_PARTY.md'),('Selawik-OFL.txt','Assets/fonts/OFL.txt'),('Lucide-ISC.txt','Assets/LUCIDE-LICENSE')]:z.write(root/file,legal+target)
 for f in sorted(juce.rglob('*')):
  if f.is_file() and f.name.upper().startswith(('LICENSE','COPYING','NOTICE')):z.write(f,legal+'JUCE/'+f.relative_to(juce).as_posix())
 z.writestr(legal+'Source-Reference.txt',f'Complete corresponding source, JUCE and licenses: https://github.com/StromschlagProductions/Stromfinal-vst/releases/download/{label}/{prefix}-Source.zip\nSource repository/tag: https://github.com/StromschlagProductions/Stromfinal-vst/tree/{label}\n')
source=out/f'{prefix}-Source.zip'
tracked=subprocess.check_output(['git','ls-files','-z'],cwd=root).decode().split('\0')
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
 for name in tracked:
  # Never recursively embed old delivery archives or .git data. 0.1 remains separately available.
  if name and (root/name).is_file() and not name.startswith(('docs/','Assets/','downloads/','third_party/')):z.write(root/name,name)
 tree(z,root/'docs','docs',('history',),True);tree(z,root/'Assets','Assets');tree(z,juce,'third_party/JUCE',('.git',))
 if a.tests:z.write(a.tests,'validation/'+pathlib.Path(a.tests).name)
checks=''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+f.name+'\n' for f in [binary,source]);(out/'SHA256SUMS.txt').write_text(checks,encoding='ascii');print(checks)
