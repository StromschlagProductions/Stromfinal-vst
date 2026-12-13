"""DEV packages only. Never installs plugins or publishes a release."""
import argparse,hashlib,json,pathlib,subprocess,zipfile,platform,datetime,re
p=argparse.ArgumentParser();p.add_argument('--build',required=True);p.add_argument('--platform',required=True);p.add_argument('--out',required=True);p.add_argument('--tests');a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1];build=pathlib.Path(a.build).resolve();out=pathlib.Path(a.out).resolve();out.mkdir(parents=True,exist_ok=True)
bundle=build/'Stromfinal_artefacts'/'Release'/'VST3'/'Stromfinal.vst3'
if not bundle.is_dir():raise SystemExit('Missing VST3 bundle')
juce=next((x for x in [root/'third_party/JUCE',build/'_deps/juce-src'] if (x/'LICENSE.md').exists()),None)
if juce is None:raise SystemExit('Complete JUCE source missing')
commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
metadata=json.loads(re.sub(r',([\s]*[}\]])',r'\1',(bundle/'Contents/Resources/moduleinfo.json').read_text()))
if metadata['Name']!='Stromfinal' or metadata['Version']!='0.1.0':raise SystemExit('Unexpected plugin identity')
info={'version':'0.1 DEV','numeric_version':'0.1.0','source_commit':commit,'build_platform':platform.platform(),'created_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'juce_commit':'f72bad64d29715216226685810c5196bd0d79d77','stromclip_initial_base':'512f9ade9d00251dc5214506bee32f968ddf3e37','stromclip_final_reference_tag':'v1.0','stromclip_final_reference_commit':'1dbd5a908664a2178f76e49331c991c08dc03e85','official_release':False}
font_hash=hashlib.sha256((root/'Assets/fonts/selawkb.ttf').read_bytes()).hexdigest()
if font_hash!='f0db5e174a90e0956ad7d2844bdca1d5e6da92ec65b2c04e57ba9b180668c904':raise SystemExit('Unexpected product font resource')
info['product_font_sha256']=font_hash
(root/'docs/BUILDINFO.json').write_text(json.dumps(info,indent=2)+'\n')
def tree(z,source,target,excluded=()):
 for f in sorted(source.rglob('*')):
  if f.is_file() and not any(x in f.relative_to(source).parts for x in excluded):z.write(f,str(pathlib.PurePosixPath(target)/f.relative_to(source).as_posix()))
def docs(z):
 for name in ['README.md','LICENSE','THIRD_PARTY.md']:
  z.write(root/name,name)
 tree(z,root/'docs','docs');tree(z,root/'Assets','Assets');z.write(juce/'LICENSE.md','JUCE-LICENSE.md')
 if a.tests:z.write(a.tests,'validation/'+pathlib.Path(a.tests).name)
binary=out/f'Stromfinal-0.1-DEV-{a.platform}-VST3.zip'
with zipfile.ZipFile(binary,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:tree(z,bundle,'Stromfinal.vst3');docs(z)
source=out/'Stromfinal-0.1-DEV-Source.zip'
tracked=subprocess.check_output(['git','ls-files','-z'],cwd=root).decode().split('\0')
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
 for name in tracked:
  if name and (root/name).is_file() and not name.startswith(('docs/','Assets/')):z.write(root/name,name)
 tree(z,root/'docs','docs');tree(z,root/'Assets','Assets');tree(z,juce,'third_party/JUCE',('.git',))
 if a.tests:z.write(a.tests,'validation/'+pathlib.Path(a.tests).name)
checks=''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+f.name+'\n' for f in [binary,source]);(out/'SHA256SUMS.txt').write_text(checks,encoding='ascii');print(checks)
