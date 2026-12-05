"""Fail closed on missing state, simulator errors, timeouts, or mismatches."""
import pathlib, re, subprocess, json, os
metrics=[]
root=pathlib.Path('lab1')
def run(executable, source):
    cmd=source.with_suffix('.cmd')
    commands=(cmd.read_bytes() if cmd.exists() else b'')+b'\ngo\nrdump\nquit\n'
    p=subprocess.run([executable,str(source.relative_to(root))],cwd=root,input=commands,
                     stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=60,check=True)
    state=dict(re.findall(r'^(PC|HI|LO|R\d+):\s+(\S+)',p.stdout.decode(),re.M))
    assert len(state)==35, (source, len(state),p.stderr)
    if executable=='./sim':
        values=dict(re.findall(r'^(Cycles|L2Hits|L2Misses|DRAMReads|DRAMWrites|Refreshes):\s+(\d+)',p.stdout.decode(),re.M))
        assert len(values)==6, source
        metrics.append({'input':str(source),**{k:int(v) for k,v in values.items()}})
    return state
sources=sorted(root.glob('inputs/*/*.x'))
assert sources
for source in sources:
    assert run('./sim',source)==run('./basesim',source),source
print(json.dumps({'architectural_inputs_passed':len(sources)}))

pathlib.Path(os.environ.get('METRICS','results/metrics.json')).write_text(json.dumps(metrics,indent=2))
