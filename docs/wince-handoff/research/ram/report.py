from pathlib import Path as P
import json,csv,math
root=P(__file__).resolve().parent
data=json.loads((root/'data.json').read_text())
def shot(key,it):
 return next(a for a in data[key]['shots'] if a['it']==it)
def fmt(x): return f'{x:,}'
def row(*args):return '<tr>'+''.join(f'<td>{s}</td>'for s in args)+'</tr>'
def table(keys,rows):return '<div class="scroll"><table><thead><tr>'+''.join(f'<th>{s}</th>' for s in keys)+'</tr></thead><tbody>'+''.join(rows)+'</tbody></table></div>'
def values(a):
 game=a['game_mapped_pages']*4
 other=a['used_or_held_KiB']-game
 outside=16384-a['total_pages']*4
 free=a['free_KiB']
 assert game+other+outside+free==16384 and a['zero_ref_less_free']==10 and a['game_mapped_unref']==0
 return [game,other,outside,free]
def bar(title,a,s):
 v=values(a)
 return f'<div class="card"><div class="row"><b>{title}</b><strong>{fmt(v[3])} KiB free</strong></div><div class="bar">'+ ''.join(f'<span style="width:{j/163.84}%" class="c{i}"></span>' for i,j in enumerate(v))+'</div><div class="legend">'+''.join(f'<div><i class="c{i}"></i>{k} <b>{fmt(v[i])}</b></div>'for i,k in enumerate(['Game mappings','Other CE pages','Outside CE pool','Available'],0))+'</div><small>'+s+'</small></div>'
e=shot('evo-stock',5520)
t=shot('taxi-stock',3600)
cards=bar('4x4 Evo · USA',e,'Salvage Wasteland · Quick Race · Lap 1, 4.57 seconds elapsed')+bar('Taxi 2 · France',t,'Mission 1 · La femme enceinte · Steering under throttle')
for k in ['evo-stock','taxi-stock','evo-512','evo-512-plain','taxi-1024','taxi-512b']:
 assert data[k]['done'],k
for it in [5280,5520,5760,6000]:
 a=shot('evo-stock',it);print('Evo',it,values(a))
for k in ['evo-512','evo-512b','evo-512-plain','evo-640']:
 assert shot(k,1200)['ddhal_buffer']=='null_malloc' and not data[k]['shots'][-1]['game_present']
for k in ['taxi-stock','taxi-1024','taxi-512b']:
 r=data[k]
 print(k,r.get('audio'),r['min'])
print('evo stock',data['evo-stock']['min'])
assert len(data)==15 and all(a['done'] for a in data.values())
assert values(t)==[9944,776,2056,3608]
assert all(f==902 for ms,f in data['taxi-stock']['curve'] if 52975<=ms<=62000)
assert data['evo-0']['min']==[8825,107]
out=P('KUI-WinCE-Gameplay-RAM-31DEC2026.html').resolve()
title='How much RAM is left during a race?'
html="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>WinCE gameplay RAM | K-UI NeXT</title>
<style>
*{box-sizing:border-box}body{background:#f4f6f6;color:#142e3b;font:16px/1.52 system-ui,sans-serif;margin:0}main{max-width:990px;padding:4vw 24px 56px;margin:auto}.eyebrow{font-size:12px;font-weight:750;color:#146863;text-transform:uppercase;letter-spacing:1.6px}h1,h2,h3{line-height:1.18;letter-spacing:-.03em}h1{font-size:clamp(32px,5vw,49px);margin:16px 0 12px}h2{margin:34px 0 12px;font-size:25px}p{max-width:80ch}header p{font-size:18px;margin:0 0 24px}small,.note,footer{display:block;color:#465e68;font-size:14px;margin-top:11px}.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}.card,.scroll,details{border-radius:12px;border:1px solid #d1dddf;background:white}.card,details{padding:18px 20px}.row,.legend div{display:flex;align-items:center;gap:8px;justify-content:space-between;flex-wrap:wrap}.bar{border-radius:5px;overflow:hidden;display:flex;height:22px;margin:15px 0}.c0{background:#194766}.c1{background:#72a1c3}.c2{background:#d4dce1}.c3{background:#108070}i{width:12px;height:12px;border-radius:2px;display:inline-block}.legend{font-size:14px}.legend div{justify-content:flex-start;line-height:1.8}.legend b{margin-left:auto}.row strong,.good{color:#08705d}.bad{color:#a4371a}.scroll{overflow:auto}table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums;font-size:15px}th,td{text-align:left;padding:9px 16px;border-bottom:1px solid #e0e6e8}th{font-size:13px;background:#e7edef}td:first-child,th:first-child{white-space:nowrap}tr:last-child td{border:0}strong,output,.legend b{font-variant-numeric:tabular-nums}.call{padding:14px 18px;border-left:4px solid #b65228;background:#fcf0e9}.call b{color:#8a3312}summary{cursor:pointer;font-weight:700}details{margin-top:17px}button,select{max-width:100%;padding:8px 12px;border:1px solid #a2b6bd;border-radius:6px;background:white;color:inherit;font:inherit;cursor:pointer}button{background:#154662;color:white;border:none}label{display:flex;align-items:center;gap:8px;flex-wrap:wrap}output{display:block;font-size:28px;font-weight:700;color:#0d6859}code{font-size:.88em}footer{border-top:1px solid #cad7da;padding-top:13px;margin-top:22px} @media(max-width:740px){main{padding:24px 14px}.grid{grid-template-columns:1fr}.card,details{padding:14px}th,td{padding:8px 9px;font-size:14px}td:first-child,th:first-child{white-space:normal}} @media print{body{background:white;font-size:11pt}main{padding:0}button{display:none}*{print-color-adjust:exact}table,.card,h2{break-inside:avoid}h2{break-after:avoid}details{break-before:page}}
</style>
<main><header><div class="eyebrow">K-UI NeXT &nbsp; / &nbsp; Dreamcast WinCE &nbsp; / &nbsp; 31 Dec 2026</div>
<h1>How much RAM is left during a race?</h1>
<p>On the original discs, 4x4 Evo had about 1 MiB free and Taxi 2 had 3.52 MiB. Evo’s tightest point came during the handoff from the intro movie to the game.</p></header>
<div class="grid">"""+cards+"""</div>
<p class="note">Each bar covers 16,384 KiB of Dreamcast main RAM. Game mappings include shared pages, counted once. Other CE pages include the rest of the operating system’s managed allocations and reserves. The portion outside the managed pool is unavailable to the CE allocator. Graphics RAM and sound RAM are separate.</p>
<h2>What changed when I reserved RAM?</h2>
<p>Flycast booted the CHDs with its own CD audio. For the tests below I reduced the WinCE memory limit before boot and applied the matching Quartz edits to disc reads. The 512 KiB case models the fixed reservation in build <code>a54fbd886e72</code>. The SCI reader, its worker and the DirectSound music buffer were absent.</p>
<h3>4x4 Evo · startup</h3>"""
evorows=[]
for k,note in zip([0,64,320,384,448,512,640,1024],['Original disc, separate startup pass','Generic reader budget','Reached profile setup','Reached profile setup','Startup check only','Exited before the race','Exited before the race','Process gone by step 1,200']):
 r=data['evo-'+str(k)];a=shot(r['name'],1200);s=a.get('ddhal_buffer')
 name={'mapped':'<b class="good">Allocated</b>','null_malloc':'<b class="bad">Failed</b>',None:'No process'}[s]
 evorows.append(row(fmt(k),fmt(r['min'][1]*4),name,note))
html+=table(['Withheld (KiB)','Low free (KiB)','256 KiB graphics buffer','Observed outcome'],evorows)
html+="""<p class="note">The low occurred at 8.825 seconds on the CE clock, or 8.600 seconds for the 1,024 KiB test. The higher free count at 448 KiB reflects a missing allocation. Each 64–448 KiB trial ended during startup or setup, before a full race. No safe maximum is implied.</p>
<p class="call"><b>The graphics driver returned a null buffer at 448 KiB and above where observable.</b> At 512 KiB, two Quartz trials and one unmodified-code control with just the RAM cap all lost the game process around 40.3 seconds. The failed request preceded the exits. The exact cause of termination remains open.</p>
<p>On stock, the movie player and kernel together mapped 369 distinct pages outside the other processes at step 600. By step 720 the player had closed and the count had dropped to 66. Other allocations grew at the same time. The net increase in free RAM was 536 KiB.</p>
<h3>Taxi 2 · first mission</h3>"""
rows=[]
for key,it,obs in [('taxi-stock',3600,'Stock, including a retry'),('taxi-512b',4200,'Track 10 playing'),('taxi-1024',3600,'Track 11 playing')]:
 r=data[key];a=shot(key,it);v=values(a)
 if r.get('audio'):assert r['audio']['min']==r['audio']['max']==a['free_pages']
 rows.append(row(fmt(r['amt']),fmt(r['min'][1]*4),fmt(v[0]),fmt(v[3]),obs))
html+=table(['Withheld (KiB)','Low free (KiB)','Game mappings (KiB)','Driving free (KiB)','Run'],rows)
html+="""<p class="note">All three lows were during movie playback or its transition. The stock retry included another movie start. A separate 512 KiB attempt never advanced to gameplay in its test window and was excluded. The successful repeat used one controller port and adjusted Start presses. The 1 MiB trial tests boot pressure only.</p>
<h2>Budget for a virtual VMU</h2>
<div class="card"><div class="row"><label for="extra">Additional memory <select id="extra"><option value="0">None</option><option selected value="80">80 KiB target</option><option value="128">128 KiB padded</option></select></label><div>Taxi 2 · estimated driving margin<output id="margin" for="extra">2,624 KiB</output></div></div>
<p>Start with 3,056 KiB measured after withholding 512 KiB. Allow 348 KiB for a 352,768-byte playback buffer rounded to 4 KiB pages, plus 4 KiB for worker startup. Then subtract the selected VMU budget. Thread stacks, sound objects, fragmentation and later stages could reduce the margin further.</p>
<b>4x4 Evo has no validated margin at the 512 KiB setting.</b> Its stock driving result cannot predict whether the game will get past startup. First investigate reducing the fixed replay cache independently of the live playback buffer. The experiment did not change the reader or implement a VMU.</div>"""
shots={(k,a['it']):a for k,r in data.items() for a in r['shots']}
assert len(shots)==112 and all(a['zero_ref_less_free']==10 and not a.get('game_mapped_unref') for a in shots.values())
assert [a['free_pages'] for a in [shot('evo-stock',600),shot('evo-stock',720)]]==[275,409]
assert [(shot('evo-stock',i)['movie_nk_only_pages'])for i in (600,720)]==[369,66]
assert all(shot('evo-'+str(k),1200).get('ddhal_buffer')=='mapped' for k in [0,64,320,384])
assert shot('evo-448',1200)['ddhal_buffer']=='null_malloc'
assert [data[k]['audio']['start'] for k in ['taxi-512b','taxi-1024']]==[371076,389652]
html+="""
<details open><summary>Measurement notes and CSV exports</summary>
<p>Flycast <code>fca27f0</code> ran both CHDs locally with the Windows CE MMU enabled. The original-disc drives were 4x4 Evo USA on Salvage Wasteland with the Xterra XE against three opponents and Taxi 2 France in its first mission. The controls skipped movie sequences. The measurements cover a short drive per game, with no full race or long-session test.</p>
<p>In Evo, four driving snapshots at steps 5,280 to 6,000 agreed over 12.025 CE seconds. Stereo correlation with track 6 was consistent across 15 one-second windows including the starting grid. Taxi had 541 consecutive readings over 9.025 CE seconds, from step 3,300 through 3,840. The two reduced-memory Taxi drives had active Flycast CD audio for 10.175 and 10.525 CE seconds, respectively, confirmed by disc addresses. Neither run can establish the console’s music performance.</p>
<p>For each 4 KiB page, WinCE reports available and total counts through KData offsets <code>0x310</code> and <code>0x32c</code>. A separate walk of 112 distinct test checkpoints found ten more unreferenced pages than available at every checkpoint. WinCE already excludes those ten pages. Distinct managed physical pages in the game’s process slot include shared libraries and any unused space inside allocated heaps. Evo’s executable mapping accounts for 10.875 MiB and Taxi’s 8 MiB arena is already counted.</p>
<p>Game and OS together used or held 13,396 of 14,408 KiB on stock Evo and 10,720 of 14,328 KiB on stock Taxi. The denser Evo startup control is separate from the drive. The ordinary stock driving run sampled a low of 884 KiB at setup, missing the shorter startup dip. Reduced-memory and dense startup traces retain the lowest observed value at each 25 ms CE clock tick. A low is specific to the time observed.</p>
<p>In the exports, <code>evo-0</code> is the dense original startup pass. Numeric suffixes give the KiB withheld at boot. The suffix <code>b</code> denotes a repeat, <code>plain</code> means a header-only test without Quartz, and <code>stock</code> marks the original gameplay runs. Each row’s free count is meaningful only for the phase reached. A large jump after an exit is unusable for gameplay.</p>
<div class="row"><button id="snaps">Save 112 checkpoints as CSV</button><button id="samples">Save free RAM samples as CSV</button></div>
</details>
<footer>K-UI NeXT · Memory study for CD music build a54fbd886e72 · Offline report with derived measurements only</footer>
</main>"""
def makecsv(rs):
 import io
 f=io.StringIO();csv.writer(f).writerows(rs);return f.getvalue()
cols=['tick','ram_end','total_pages','free_pages','free_KiB','used_or_held_KiB','game_present','game_mapped_pages','game_shared_pages','game_mapped_unref','referenced_pages','zero_ref_pages','ddhal_buffer','ddhal_pages','image_pages','taxi_arena_pages','movie_nk_only_pages']
snapcsv=makecsv([['run','step']+cols]+[[k,i]+[a.get(c,'')for c in cols] for (k,i),a in shots.items()])
tcsv=makecsv([['run','method','ce_ms','free_KiB']]+[[k,r['method'],t,v*4]for k,r in data.items()for t,v in r['curve']])
html+='''<script>
const $=id=>document.getElementById(id);
function recalc(){$('margin').value=(3056-348-4-Number($('extra').value)).toLocaleString('en-US')+' KiB'}
$('extra').onchange=recalc;recalc();
function download(id,name,content){$(id).onclick=()=>{const a=document.createElement('a');a.download=name+'.csv';a.href=URL.createObjectURL(new Blob([content],{type:'text/csv;charset=utf-8'}));document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),5000)}}
download('snaps','KUI-WinCE-Checkpoints',%s);
download('samples','KUI-WinCE-Free-RAM',%s);
</script></html>'''%(json.dumps(snapcsv),json.dumps(tcsv))
out.write_text(html)

print(out,out.stat().st_size,len(tcsv.splitlines())-1)
