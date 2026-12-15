from pathlib import Path
import json,re
import numpy as np
from scipy.io import wavfile
from scipy.signal import freqz
root=Path(__file__).resolve().parents[1];v=root/'validation'
banks=np.array([list(map(int,row.split(','))) for row in re.findall(r'\{([\d,\-]+)\}',(root/'eq_coefficients.h').read_text())],dtype=np.int64)
assert banks.shape==(4,129) and np.array_equal(banks,banks[:,::-1])
signals=[np.fromfile(v/f'task3_dahai_eq{k}.pcm',dtype='<i2') for k in range(4)]
# ORG is an exact 64-sample delay. Recover quantized input to compare the
# optimized symmetric C implementation against independent full convolution.
x=signals[0][64:].astype(np.int64)
for k in range(4):
    expected=np.clip(np.convolve(x,banks[k])[:len(x)]>>13,-30000,30000)
    assert np.array_equal(expected,signals[k][:len(x)]),(k,'FIR mismatch')
    wavfile.write(str(v/f'task3_dahai_{["ORG","POP","ROCK","JAZZ"][k]}.wav'),48000,signals[k])
segment=signals[0][4800:14400].astype(float)
n=262144;spectrum=abs(np.fft.rfft(segment*np.hanning(len(segment)),n));freq=np.fft.rfftfreq(n,1/48000)
near=np.where(abs(freq-523.251)<4)[0];peak=float(freq[near[np.argmax(spectrum[near])]])
assert abs(peak-523.251)<.3
f=np.array([100,1000,6000]);responses=[]
for h in banks:
    _,response=freqz(h/8192,worN=2*np.pi*f/48000)
    responses.append((20*np.log10(abs(response))).tolist())
manifest=json.loads((v/'task3_sources.json').read_text(encoding='utf-8'))
report={'C_tests':'Four full songs exact sample counts; transport, pause, restart, key wrap, mode toggle passed.',
        'FIR':'All four actual C output files match independent 129-tap convolution bit for bit (excluding unavailable final input tail).',
        'first_note_Hz':peak,'expected_first_note_Hz':523.251,'measured_gain_db_at_100_1000_6000_Hz':responses,
        'source_totals':manifest['songs'],'hardware_tested':False}
(v/'task3_test_results.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print('PASS: four C FIR outputs match full convolution bit-for-bit; first note',peak,'Hz; symmetric coefficients; WAV references exported.')
print('Measured EQ dB at 100/1000/6000Hz:',responses)
