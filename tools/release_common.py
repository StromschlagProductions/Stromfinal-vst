"""Release gates and evidence for the existing native build/package workflows."""
import copy,hashlib,json,os,pathlib,re,struct,subprocess,sys,zipfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
CFG=json.loads((ROOT/'tools/release_config.json').read_text(encoding='utf-8'))
PRODUCT=CFG['product'];PREFIX=PRODUCT+'-v1.1'
def sha(raw):return hashlib.sha256(raw).hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT,text=True).strip()
def api(path):return json.loads(subprocess.check_output(['gh','api',path],text=True))
def normalized(path,raw):
    return raw if pathlib.Path(path).suffix.lower() in {'.png','.ttf','.bin','.f32','.f64','.wav','.flac','.zip'} else raw.replace(b'\r\n',b'\n')
def json_relaxed(raw):return json.loads(re.sub(r',(\s*[}\]])',r'\1',raw.decode('utf-8-sig')))
def check():
    for name,digest in CFG['release_inputs'].items():
        assert sha(normalized(name,(ROOT/name).read_bytes()))==digest,'Release input changed: '+name
    assert (ROOT/'VERSION').read_text().strip()=='1.1.0'
    cmake=(ROOT/'CMakeLists.txt').read_text()
    for literal in CFG['identities']:assert literal in cmake,literal
    assert '"v1.1"' in (ROOT/'Source/PluginEditor.cpp').read_text()
    for name,digest in CFG['accepted_frozen_sources'].items():
        assert sha(normalized(name,(ROOT/name).read_bytes()))==digest,'Accepted implementation changed: '+name
    ids=re.findall(r'ParameterID\{"(sf_[a-z]+)"',(ROOT/'Source/PluginProcessor.cpp').read_text())
    assert ids==CFG['parameter_ids'],'Existing parameter order/IDs changed'
    print('PASS unchanged shared foundation and resources; parameters only appended, stable identity, v1.1 footer and exact release inputs')
def module_info(folder):
    m=json_relaxed((folder/'Contents/Resources/moduleinfo.json').read_bytes())
    assert m['Name']==PRODUCT and m['Version']=='1.1.0' and m['Factory Info']['Vendor']=='Stromschlag Audio'
    assert [c['CID'].upper() for c in m['Classes']]==CFG['cids'],'VST3 CIDs changed'
    dll=(folder/('Contents/x86_64-win/'+PRODUCT+'.vst3')).read_bytes()
    pe=struct.unpack_from('<I',dll,0x3c)[0]
    assert dll[:2]==b'MZ' and dll[pe:pe+4]==b'PE\x00\x00' and struct.unpack_from('<H',dll,pe+4)[0]==0x8664
    assert b'v1.1' in dll,'Compiled stable GUI version missing'
    return m,sha(dll)
def passed_tests(path):
    text=path.read_text(encoding='utf-8-sig',errors='replace')
    assert '100% tests passed' in text,'Incomplete or unsuccessful tests: '+str(path)
    return text
def passed_pluginval(folder):
    text='\n'.join(p.read_text(encoding='utf-8-sig',errors='replace') for p in folder.rglob('*.txt'))
    assert re.search(r'^SUCCESS\s*$',text,re.M),'No completed pluginval SUCCESS: '+str(folder)
    assert not re.search(r'FAILED!!|^\s*\*{3} FAILED|^\s*FAILURE\s*$|!!! Test \d+ failed',text,re.M),'pluginval failure'
    return text
def windows_info():
    check();head=git('rev-parse','HEAD')
    bundle=ROOT/f'build/{PRODUCT}_artefacts/Release/VST3/{PRODUCT}.vst3'
    m,digest=module_info(bundle)
    passed_tests(ROOT/CFG['windows_tests']);passed_pluginval(ROOT/CFG['windows_pluginval'])
    info={'product':PRODUCT,'version':'1.1.0','public_version':'1.1','channel':'stable','release_tag':'v1.1',
        'build_commit':head,'tested_code_commit':head,'source_commit':head,'release_commit':head,
        'windows_plugin_sha256':digest,'windows_binary_sha256':digest,'accepted_commit':CFG['accepted_commit'],
        'accepted_branch':CFG['accepted_branch'],'accepted_frozen_sources':CFG['accepted_frozen_sources'],
        'vst3_cids':CFG['cids'],'juce_commit':'f72bad64d29715216226685810c5196bd0d79d77',
        'product_font':{'family':'Selawik','style':'Bold','embedded':True,'sha256':sha((ROOT/'Assets/fonts/selawkb.ttf').read_bytes())},
        'validation_run':'https://github.com/'+os.environ['GITHUB_REPOSITORY']+'/actions/runs/'+os.environ['GITHUB_RUN_ID'],
        'windows_tests':'passed','windows_pluginval_strictness':8,'official_release':True,
        'windows_zip_layout':'bundle-only with legal notices inside Resources/Licenses',
        'manual_acceptance':'The owner approved the new sound in a listening comparison rendered from his own orchestral recording and authorized the release; no Studio One session is asserted.'}
    (ROOT/'docs/BUILDINFO.json').write_text(json.dumps(info,indent=2)+'\n',encoding='utf-8')
    print('PASS measured Windows build record',head,digest)
def matching_run(run_id,require_complete=True):
    repo=os.environ.get('GITHUB_REPOSITORY','StromschlagProductions/'+PRODUCT+'-vst')
    run=api(f'repos/{repo}/actions/runs/{int(run_id)}')
    assert run['head_sha']==git('rev-parse','HEAD'),'Validation is for another commit'
    if require_complete:assert run['status']=='completed' and run['conclusion']=='success'
    jobs=api(f'repos/{repo}/actions/runs/{int(run_id)}/jobs?per_page=100')['jobs']
    required=['windows','linux','sanitizers']+(['candidate'] if require_complete else [])
    for name in required:
        matches=[j for j in jobs if j['name']==name]
        assert len(matches)==1 and matches[0]['conclusion']=='success',(name,[(j['name'],j['conclusion']) for j in jobs])
    return run
def find_run():
    repo=os.environ['GITHUB_REPOSITORY'];head=git('rev-parse','HEAD')
    runs=api(f'repos/{repo}/actions/runs?head_sha={head}&event=push&status=success&per_page=100')['workflow_runs']
    for run in runs:
        try:matching_run(run['id'])
        except AssertionError:continue
        with open(os.environ['GITHUB_ENV'],'a') as f:f.write('VALIDATED_RUN='+str(run['id'])+'\n')
        print('PASS exact completed release validation',run['id'],head);return
    raise RuntimeError('No fully successful native/sanitizer/candidate validation of this exact commit')
def unique(folder,name):
    paths=list(folder.rglob(name));assert len(paths)==1,(name,[str(p) for p in paths]);return paths[0]
def assemble(artifacts,run_id,complete=False):
    check();run=matching_run(run_id,complete);head=git('rev-parse','HEAD');artifacts=pathlib.Path(artifacts)
    win=artifacts/(PREFIX+'-Windows-x64');linux=artifacts/(PREFIX+'-Linux-validation');san=artifacts/(PREFIX+'-Sanitizers')
    passed_tests(win/CFG['windows_tests']);passed_tests(linux/CFG['linux_tests']);passed_tests(san/'sanitizers.txt')
    passed_pluginval(win/CFG['windows_pluginval']);passed_pluginval(linux/CFG['linux_pluginval'])
    archive_names=[PREFIX+'-Windows-x64-VST3.zip',PREFIX+'-Source.zip']
    inputs=[unique(win,n) for n in archive_names]
    checks=unique(win,'SHA256SUMS.txt').read_text(encoding='utf-8-sig').splitlines()
    for archive in inputs:
        lines=[l for l in checks if l.split()[-1]==archive.name];assert len(lines)==1 and sha(archive.read_bytes())==lines[0].split()[0]
    out=ROOT/'release-assets';out.mkdir(exist_ok=True)
    with zipfile.ZipFile(inputs[0]) as binary,zipfile.ZipFile(inputs[1]) as source:
        assert binary.testzip() is None and source.testzip() is None
        info=json.loads(source.read('docs/BUILDINFO.json'))
        assert info['build_commit']==head and info['version']=='1.1.0' and info['channel']=='stable'
        dll=binary.read(f'{PRODUCT}.vst3/Contents/x86_64-win/{PRODUCT}.vst3')
        assert sha(dll)==info['windows_plugin_sha256']
        pe=struct.unpack_from('<I',dll,0x3c)[0];assert dll[:2]==b'MZ' and dll[pe:pe+4]==b'PE\x00\x00' and struct.unpack_from('<H',dll,pe+4)[0]==0x8664
        m=json_relaxed(binary.read(f'{PRODUCT}.vst3/Contents/Resources/moduleinfo.json'))
        assert m['Name']==PRODUCT and m['Version']=='1.1.0' and m['Factory Info']['Vendor']=='Stromschlag Audio'
        assert [c['CID'].upper() for c in m['Classes']]==CFG['cids']
        for name,digest in CFG['release_inputs'].items():assert sha(normalized(name,source.read(name)))==digest,'Source archive differs: '+name
        for name in ['third_party/JUCE/LICENSE.md','third_party/JUCE/CMakeLists.txt','third_party/JUCE/modules/juce_graphics/juce_graphics.cpp','third_party/JUCE/modules/juce_audio_processors/juce_audio_processors.cpp']:
            assert name in source.namelist(),name
        assert {pathlib.PurePosixPath(n).parts[0] for n in binary.namelist()}=={PRODUCT+'.vst3'},'Windows ZIP must contain only the complete plugin folder'
        legal=PRODUCT+'.vst3/Contents/Resources/Licenses/'
        for name in [PRODUCT+'-LICENSE.txt','THIRD_PARTY.md','Selawik-OFL.txt','Lucide-ISC.txt','JUCE/LICENSE.md','Source-Reference.txt']:
            assert legal+name in binary.namelist(),name
        assert normalized('LICENSE',binary.read(legal+PRODUCT+'-LICENSE.txt'))==normalized('LICENSE',source.read('LICENSE'))
        images={}
        for percent in [75,100,125,150,200]:
            name=f'{PREFIX}-{percent}.png';raw=unique(win,name).read_bytes();w,h=CFG['gui_dimensions'][str(percent)]
            assert raw[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack_from('>II',raw,16)==(w,h),(name,struct.unpack_from('>II',raw,16),(w,h))
            images[name]=raw
        name=PREFIX+'-100-HiDPI.png';images[name]=unique(win,name).read_bytes()
        assert struct.unpack_from('>II',images[name],16)==tuple(CFG['gui_dimensions']['HiDPI'])
        screenshots={'product':PRODUCT,'version':'1.1.0','source_commit':head,'capture':'actual native Windows x64 JUCE editor',
            'images':[{'file':n,'sha256':sha(raw),'width':struct.unpack_from('>II',raw,16)[0],'height':struct.unpack_from('>II',raw,16)[1]} for n,raw in images.items()]}
        info['validated_jobs']=['windows','linux','sanitizers'];info['archives_verified']='ZIP CRC, input SHA256, AMD64 PE, unchanged DLL, module identity/CIDs, full corresponding source, JUCE and licenses'
        protocol=f'''# {PRODUCT} v1.1 · tatsächliches Release-Testprotokoll

Getesteter Produkt-Commit: `{head}`. Abgenommene Grundlage: `{CFG['accepted_branch']}` / `{CFG['accepted_commit']}`.

[Abgeschlossener nativer Validierungslauf]({info['validation_run']}). Windows-, Linux- und Sanitizer-Jobs sind vollständig erfolgreich. Paket-/Screenshot-Erstellung und Veröffentlichung verwenden exakt diesen Produkt-Commit.

| Prüfung | Tatsächliches Ergebnis |
|---|---|
| Windows x64 | Nativer Release-Build, alle bestehenden CTest-Prüfungen bestanden |
| Linux | Nativer Build und alle bestehenden Prozessor-/Zustands-/GUI-Prüfungen bestanden |
| pluginval | Strictness 8 unter Windows und Linux, vollständig abgeschlossenes SUCCESS ohne Fehlermarker |
| ASan/UBSan | Vorhandene instrumentierte Prüfungen bestanden; Umfang siehe vollständige Logs |
| Audio/Kompatibilität | Profile aus v1.0 klingen unterhalb des Spitzenschutzes samplegleich zu eingefrorenem v1.0; IDs erhalten, STYLE und LOUDNESS angehängt, Schema 6 lädt alle früheren Zustände; ENHANCE, DYNAMICS mit Make-up und LOUDNESS an echter Musik geprüft; Samplespitzen unter −0,5 dBFS, alles auf 0 bitgenau, 0 Samples Zusatzlatenz |
| GUI | v1.1, sechs echte Windows-Aufnahmen (75–200 % und 2× Pixeldichte); vorhandene Skalierungs-, Recall- und Bypass-Prüfungen bestanden |
| Pakete | CRC, SHA256, AMD64-PE, VST3-Name/Version/CIDs, Binärhash, vollständiger passender Quellcode, JUCE und Lizenzen geprüft |

Rohprotokolle und tatsächlichen Diagnosedaten liegen im vollständigen Source-Paket unter `docs/releases/v1.1/validation/`. Der genaue Stand und die eingefrorenen Quelldateihashes stehen in `docs/BUILDINFO.json`. Die Quellen im Source-Archiv wurden gegen sämtliche aufgezeichneten Release-Build-Eingaben geprüft. Die veröffentlichte DLL bleibt bytegleich mit dem validierten Windows-Build.

Der Auftraggeber hat den neuen Klang anhand einer Hörprobe aus einer eigenen Orchesteraufnahme freigegeben. Eine Studio-One-Sitzung wird nicht behauptet. Screenshots stammen aus dem tatsächlichen Editor mit den vorhandenen dokumentierten Testsignalen. Der Spitzenschutz begrenzt Samplespitzen ohne Lookahead und ist kein True-Peak-Limiter. Einzelheiten und Grenzen in docs/TECHNIK.md.
'''
        updates={'docs/BUILDINFO.json':(json.dumps(info,indent=2)+'\n').encode(),
            'docs/TESTPROTOKOLL.md':protocol.encode(),'docs/screenshots.json':(json.dumps(screenshots,indent=2)+'\n').encode()}
        for n,raw in images.items():updates['docs/releases/v1.1/'+n]=raw
        for platform,folder in [('windows',win),('linux',linux),('sanitizers',san)]:
            for path in folder.rglob('*'):
                if path.is_file() and path.suffix.lower() in {'.txt','.json','.xml','.png','.csv'} and path.name!='SHA256SUMS.txt':
                    updates['docs/releases/v1.1/validation/'+platform+'/'+path.relative_to(folder).as_posix()]=path.read_bytes()
        for name,original in zip(archive_names,[binary,source]):
            if 'Windows-x64' in name:
                (out/name).write_bytes(inputs[0].read_bytes())
                continue
            with zipfile.ZipFile(out/name,'w',zipfile.ZIP_DEFLATED,compresslevel=7) as z:
                for entry in original.infolist():
                    if entry.filename not in updates:z.writestr(copy.copy(entry),original.read(entry.filename))
                for n,raw in updates.items():
                    entry=zipfile.ZipInfo(n,date_time=(2026,1,1,0,0,0));entry.compress_type=zipfile.ZIP_DEFLATED;z.writestr(entry,raw)
            with zipfile.ZipFile(out/name) as z:assert z.testzip() is None
        for n,raw in images.items():(out/n).write_bytes(raw)
        (out/'screenshots.json').write_text(json.dumps(screenshots,indent=2)+'\n',encoding='utf-8')
        (out/(PREFIX+'-BUILDINFO.json')).write_text(json.dumps(info,indent=2)+'\n',encoding='utf-8')
        (out/(PREFIX+'-Testprotokoll.md')).write_text(protocol,encoding='utf-8')
        for n,raw in updates.items():p=ROOT/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
    (out/'SHA256SUMS.txt').write_text(''.join(sha(p.read_bytes())+'  '+p.name+'\n' for p in sorted(out.iterdir()) if p.is_file() and p.name!='SHA256SUMS.txt'),encoding='ascii')
    print('PASS native release archives, complete cross-platform validation, frozen audio/identity, source correspondence and six real Windows screenshots:',head)
def publish():
    check();repo=os.environ['GITHUB_REPOSITORY'];head=git('rev-parse','HEAD');assets=ROOT/'release-assets'
    old=subprocess.run(['gh','release','view','v1.1','--repo',repo],capture_output=True)
    assert old.returncode!=0,'Release already exists; refusing to overwrite'
    assert not subprocess.check_output(['git','ls-remote','--tags','origin','refs/tags/v1.1'],cwd=ROOT).strip(),'Tag already exists; refusing to overwrite'
    subprocess.run(['gh','release','create','v1.1',*[str(p) for p in sorted(assets.iterdir())],'--repo',repo,'--target',head,'--title',PRODUCT+' 1.1','--notes-file',str(ROOT/'docs/releases/1.1.md'),'--draft'],check=True)
    remote=ROOT/'release-download-verification';remote.mkdir(exist_ok=True)
    subprocess.run(['gh','release','download','v1.1','--repo',repo,'--dir',str(remote)],check=True)
    for p in assets.iterdir():assert (remote/p.name).read_bytes()==p.read_bytes(),'Uploaded release asset mismatch: '+p.name
    subprocess.run(['gh','release','edit','v1.1','--repo',repo,'--draft=false','--latest'],check=True)
    result=api(f'repos/{repo}/releases/tags/v1.1');assert not result['draft'] and not result['prerelease'] and result['name']==PRODUCT+' 1.1'
    tag=api(f'repos/{repo}/git/ref/tags/v1.1');assert tag['object']['sha']==head
    print('PASS verified official release',result['html_url'],head)
if __name__=='__main__':
    mode=sys.argv[1]
    if mode=='check':check()
    elif mode=='windows-info':windows_info()
    elif mode=='find-run':find_run()
    elif mode=='assemble':assemble(sys.argv[2],sys.argv[3],'--complete' in sys.argv)
    elif mode=='publish':publish()
    else:raise SystemExit('Unknown release operation')
