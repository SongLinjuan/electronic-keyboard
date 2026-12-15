"""Export current CSV notes + metadata and MATLAB-equivalent EQ into C tables.
Run from any directory: python tools/export_task3.py [--source MATLAB_ROOT]
Only writes generated headers and provenance in this DSP project, never CSVs.
"""
from pathlib import Path
import argparse,csv,json,hashlib,math
from fractions import Fraction
import numpy as np
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--source',type=Path,default=Path(r'C:\Users\Rose\WPSDrive\1521470148\WPS云盘\！大四上课程\DSP课程设计\综合设计\1144_corrected1\1144_corrected1'))
args=parser.parse_args();source=args.source/'score_transcriptions'
meta=json.loads((source/'metadata.json').read_text(encoding='utf-8-sig'))
tags=['dahai','qianqian','qingzang','tongzhuo'];scale=[0,2,4,5,7,9,11]
keys='CDEFGAB';records=[];text=['/* Generated from CSV; 96 ticks = one quarter-note beat. */']
for tag in tags:
    path=source/(tag+'_notes.csv');rows=list(csv.DictReader(path.open(encoding='utf-8-sig',newline='')))
    data=[]
    for row in rows:
        degree=int(row['degree']);octave=int(row['octave_shift']);beat=Fraction(row['beats']).limit_denominator(96);ticks=beat*96;tie=int(row['tie_next'])
        assert abs(float(beat)-float(row['beats']))<1e-10, 'Unsupported beat quantization'
        assert 0<=degree<=7 and ticks.denominator==1 and 0<ticks<=65535 and tie in (0,1)
        semitone=-128 if degree==0 else scale[degree-1]+12*octave
        if degree:assert 0<=60+semitone and 71+semitone<128
        data.append((semitone,int(ticks),tie))
    for i,(pitch,ticks,tie) in enumerate(data):
        if tie:assert i+1<len(data) and pitch!=-128 and pitch==data[i+1][0],(tag,i)
    assert 'repeat' not in meta[tag], 'Explicit repeat expansion required if metadata changes'
    text.append('static const SongEvent Score_'+tag+'[]={\n'+',\n'.join('    {%d,%d,%d}'%x for x in data)+'\n};')
    beats=sum(Fraction(r['beats']).limit_denominator(96) for r in rows);bpm=int(meta[tag]['bpm'])
    records.append({'tag':tag,'title':meta[tag]['title'],'source':str(path),'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
                    'events':len(data),'beats':float(beats),'bpm':bpm,'key':meta[tag]['key'],'samples':round(beats*48000*60/bpm),
                    'seconds':float(beats*60/bpm),'ticks':sum(x[1] for x in data),'ties':sum(x[2] for x in data)})
text.append('const SongDefinition Songs[4]={\n'+',\n'.join('    {Score_%s,%d,%d,%d,"%s"}'%(r['tag'],r['events'],r['bpm'],keys.index(r['key']),r['tag'].upper()) for r in records)+'\n};')
phase=[int(math.floor(440*2**((m-69)/12)*2**32/48000+.5)) for m in range(128)]
text.append('static const Uint32 MidiPhaseInc[128]={\n'+',\n'.join('    '+','.join(str(v)+'UL' for v in phase[i:i+8]) for i in range(0,128,8))+'\n};')
(root/'song_data.h').write_text('\n'.join(text)+'\n',encoding='utf-8')
n=np.arange(129);m=n-64
def lp(fc):
    h=2*fc/48000*np.sinc(2*fc/48000*m)*(0.54-0.46*np.cos(2*np.pi*n/128))
    return h/h.sum()
low=lp(500);upper=lp(2000);delta=np.zeros(129);delta[64]=1
gains=[[0,0,0],[-2,4,1],[6,-4,5],[3,1,-4]];banks=[]
for db in gains:
    g=10**(np.array(db)/20);h=g[0]*low+g[1]*(upper-low)+g[2]*(delta-upper)
    q=np.rint(h*8192).astype(int);assert np.array_equal(q,q[::-1])
    assert 24000*int(abs(q).sum())<2**31
    banks.append(q)
(root/'eq_coefficients.h').write_text('/* fs=48000, order128, Hamming, 500/2000Hz, Q13 symmetric. */\nstatic const int16 EqCoefficients[4][129]={\n'+',\n'.join('    {'+','.join(map(str,q))+'}' for q in banks)+'\n};\n',encoding='utf-8')
(root/'validation').mkdir(exist_ok=True)
(root/'validation'/'task3_sources.json').write_text(json.dumps({'songs':records,'fir':{'fs':48000,'order':128,'cutoffs':[500,2000],'gain_db':gains,'Q':13},'metadata_sha256':hashlib.sha256((source/'metadata.json').read_bytes()).hexdigest()},ensure_ascii=False,indent=2),encoding='utf-8')
for r in records:print(r['tag'],r['events'],r['beats'],r['seconds'],r['samples'])
print('FIR banks symmetric; worst-case int32 accumulator bound verified.')
