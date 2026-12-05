"""Fail closed on missing state, simulator errors, timeouts, or mismatches."""
import pathlib, re, subprocess, json
root=pathlib.Path('lab1')
def run(executable, source):
    cmd=source.with_suffix('.cmd')
    commands=(cmd.read_bytes() if cmd.exists() else b'')+b'\ngo\nrdump\nquit\n'
    p=subprocess.run([executable,str(source.relative_to(root))],cwd=root,input=commands,
                     stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=60,check=True)
    state=dict(re.findall(r'^(PC|HI|LO|R\d+):\s+(\S+)',p.stdout.decode(),re.M))
    assert len(state)==35, (source, len(state),p.stderr)
    return state
sources=sorted(root.glob('inputs/*/*.x'))
assert sources
for source in sources:
    assert run('./sim',source)==run('./basesim',source),source
print(json.dumps({'architectural_inputs_passed':len(sources)}))
