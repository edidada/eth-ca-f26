"""Generate the required report from this run's four measured configurations."""
import json, os, pathlib
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak
from reportlab.lib.styles import getSampleStyleSheet
from reportlab.lib import colors
root=pathlib.Path('results')
sets={}
for wb in (0,1):
    for refresh in (0,1000):
        rows=json.loads((root/f'metrics-{wb}-{refresh}.json').read_text())
        assert len(rows)==95
        sets[wb,refresh]={r['input']:r for r in rows}
styles=getSampleStyleSheet()
story=[]
def para(text,style='BodyText'):
    story.append(Paragraph(text,styles[style]));story.append(Spacer(1,9))
para('CA Fall 2026 Lab 1: Writebacks and Refreshes','Title')
para('Measured simulator report; public self-study validation','Heading2')
para('Source commit: '+os.environ.get('GITHUB_SHA','unknown'))
para('Run: '+os.environ.get('GITHUB_RUN_ID','unknown')+'. All compilation and execution occurred in GitHub Actions. No private grader or course submission is claimed.')
para('Implemented mechanisms','Heading2')
para('The unified 256 KiB L2 has 512 sets, 16 ways and 32-byte blocks, true LRU, and 16 MSHRs. Hits notify the L1 after 14 cycles; misses travel five cycles in each direction between L2 and memory. Instruction requests canceled by a redirect still populate L2, but their L1 fills are suppressed, including redirects on the return cycle. MSHRs retire before same-cycle probes; L1 notifications apply after branch recovery.')
para('The memory controller reserves complete future command-bus, data-bus and bank intervals before scheduling a request. Eight open-row banks use row-hit, arrival, read-before-write, memory-before-fetch and creation-order priority. Dirty L1 victims update L2 without MSHRs; dirty L2 victims enqueue delayed DRAM writes. No write forwarding or final dirty-cache drain is modeled.')
para('A refresh is enqueued every 1000 cycles, rotates over banks and rows, has highest priority, blocks other queued requests to its bank, uses ACT/PRE commands and closes the row. MODEL_WRITEBACKS=0 and REFRESH_INTERVAL=0 disable the respective mechanisms. No extra-credit cache optimization is included.')
para('Measured cycle counts','Heading2')
inputs=['refresh/load_stream','writeback/rmw','writeback/store_stream']
table=[['Input','WB0/R0','WB0/R1000','WB1/R0','WB1/R1000']]
for name in inputs:
    key='lab1/inputs/'+name+'.x'
    table.append([name]+[str(sets[c][key]['Cycles']) for c in [(0,0),(0,1000),(1,0),(1,1000)]])
t=Table(table,colWidths=[138,80,80,80,80]);t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),colors.HexColor('#dce8f2')),('GRID',(0,0),(-1,-1),0.4,colors.grey),('FONTSIZE',(0,0),(-1,-1),8),('BOTTOMPADDING',(0,0),(-1,-1),8),('TOPPADDING',(0,0),(-1,-1),8)]));story.append(t)
story.append(PageBreak())
para('Interpretation and verification boundaries','Title')
for name in inputs:
    key='lab1/inputs/'+name+'.x'
    base=sets[0,0][key]; wb=sets[1,0][key]; both=sets[1,1000][key]
    para(name,'Heading2')
    para(f"Enabling writebacks changes cycles by {(wb['Cycles']/base['Cycles']-1)*100:.2f}%. With writebacks enabled, enabling refresh changes cycles by {(both['Cycles']/wb['Cycles']-1)*100:.2f}%. DRAM writes scheduled: {wb['DRAMWrites']}; L2 hits/misses: {wb['L2Hits']}/{wb['L2Misses']}.")
para('Across these inputs, L2 hit/miss counts are unchanged by the two switches. Read-only load_stream schedules no writes, so the writeback switch has no effect; refresh adds contention. Dirty streams incur additional writes and bus/bank occupancy. Refresh can reduce dirty-stream execution time by closing conflicting rows and changing subsequent scheduling. This is a simulator observation, not a general claim about physical hardware. Raw per-input counters are retained in the four metrics JSON files; counters describe scheduled requests and do not include all outstanding requests at program termination.')
para('Validation','Heading2')
para('All four macro configurations compare 95 original inputs against a separately built pristine starter, checking all 32 registers, PC, HI and LO. Independent assertions cover 15-cycle L2 hits, 160/260/360-cycle idle-memory stalls, shared-data-bus contention, MSHR exhaustion and same-cycle reuse, row-hit priority, read/write and memory/fetch priority, refresh blocking, and branch redirection on the instruction-fill cycle. Cache, memory and pipeline fixtures run with address and undefined-behavior sanitizers.')
para('Limits','Heading2')
para('Architectural comparison does not prove every timing interleaving. These deterministic cycle oracles cover selected specified cases, not an exhaustive state-space proof. No private timing grader, Moodle submission, extra-credit cache exploration, physical DRAM benchmarking or formal certification is claimed. Original input files and run.py are preserved.')
def footer(canvas,doc):
    canvas.setFont('Helvetica',8);canvas.drawString(36,24,'CA Lab1 | reproducible Actions artifact');canvas.drawRightString(576,24,str(doc.page))
SimpleDocTemplate(str(root/'report_writeback_refresh.pdf'),pagesize=(612,792),rightMargin=36,leftMargin=36,topMargin=36,bottomMargin=40).build(story,onFirstPage=footer,onLaterPages=footer)
