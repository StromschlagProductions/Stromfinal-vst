import pathlib,re,sys
text='\n'.join(p.read_text(errors='replace') for root in sys.argv[1:] for p in ([pathlib.Path(root)] if pathlib.Path(root).is_file() else pathlib.Path(root).glob('*.txt')))
if re.search(r'(?m)(FAILED!!|^\s*\*{3} FAILED|^\s*FAILURE\s*$|!!! Test \d+ failed)',text):raise SystemExit('pluginval reported failure')
if not re.search(r'(?m)^SUCCESS\s*$',text):raise SystemExit('pluginval did not confirm SUCCESS')
print('Confirmed pluginval SUCCESS')
