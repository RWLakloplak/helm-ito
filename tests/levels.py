# levels of the factory sounds, from tests/presets.txt's WAVs: python tests/levels.py out/shots
import glob, sys, wave, os
import numpy as np
for f in sorted(glob.glob(os.path.join(sys.argv[1], "preset*.wav"))):
    w = wave.open(f); n = w.getnframes(); b = w.getsampwidth()
    raw = np.frombuffer(w.readframes(n), np.uint8).reshape(-1, b)
    x = np.zeros(len(raw), np.int32)
    for i in range(b): x |= raw[:, i].astype(np.int32) << (8 * (4 - b + i))
    x = (x / 2**31).reshape(-1, w.getnchannels()); m = x.mean(1); fs = w.getframerate()
    p = lambda v: 20 * np.log10(np.abs(v).max() + 1e-9)
    r = lambda v: 20 * np.log10(np.sqrt((v**2).mean()) + 1e-9)
    d = np.abs(np.diff(m)).max()
    print(f"{os.path.basename(f)} {n/fs:4.1f}s peak {p(x):6.1f} rms-played {r(m[:int(1.9*fs)]):6.1f} tail {r(m[-fs//4:]):6.1f} dB  dc {m.mean():+.4f}  max step {d:.3f}  L/R {r(x[:,0])-r(x[:,1]):+.1f}")
