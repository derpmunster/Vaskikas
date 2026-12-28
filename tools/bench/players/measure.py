# Takes a recorded or a rendered part apart, note by note: every overtone, the pitch and the noise, 200 times a second.
#
# analyse(sound, rate, notes) gives a dictionary for every (start, end, midi pitch):
#   t      seconds from the start of the note, from -0.1 to 0.15 after its end
#   amp    overtones x times, amplitude (1 is full scale)
#   cents  the pitch against equal temperament at 440 Hz
#   noise  bands x times: what is left when the overtones are taken away, amplitude
#   band   bands x times: everything together, quicker (the starts and the joins are read here)
import os; os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")      # (before numpy: the work is shared out by tracks)
import numpy as np

HOP, WIDE, MOST = 0.005, 0.030, 32                               # seconds between looks, the least window, the most overtones
EDGES = np.array([0, 250, 500, 1000, 2000, 3000, 4500, 6500, 9000, 13000])      # of the bands, Hz
BEFORE, AFTER = 0.10, 0.15

def window(n):
    w = np.hanning(n + 2)[1:-1]
    return w / w.sum()

def bands(x, sr, centres, width):
    """Amplitude in every band around every centre (samples)."""
    n = int(width * sr) | 1; w = window(n); size = 1 << int(np.ceil(np.log2(n)))
    X = np.pad(x, n)
    F = np.fft.rfft(X[(centres[:, None] + n - n // 2) + np.arange(n)] * w, size, axis=1)
    P = 2 * np.abs(F) ** 2 / size / (w ** 2).sum()                                # mean square of the sound, spread over the bins
    f = np.fft.rfftfreq(size, 1 / sr)
    return np.sqrt(np.array([P[:, (f >= a) & (f < b)].sum(1) for a, b in zip(EDGES, EDGES[1:])]) + 1e-16)

def analyse_note(x, sr, start, end, pitch):
    f = 440 * 2 ** ((pitch - 69) / 12)
    a, b = int((start - BEFORE) * sr), int((end + AFTER) * sr)
    pad = int(0.1 * sr); at = np.arange(a - pad, b + pad)
    seg = np.where((at >= 0) & (at < len(x)), x[np.clip(at, 0, len(x) - 1)], 0.0).astype(np.float32)
    hop = int(round(HOP * sr)); centres = np.arange(pad, pad + b - a, hop)
    n = int(max(WIDE, 4.5 / f) * sr) | 1; w = window(n).astype(np.float32); off = np.arange(n) - n // 2
    S = seg[centres[:, None] + off] * w
    count = int(min(MOST, 14000 // f, 0.46 * sr // f))
    inside = (centres - pad) / sr - BEFORE
    held = (inside > 0) & (inside < end - start)
    def overtones(cents, K, rest=False):                                            # looks whose pitch is within two cents of each other share their waves
        C = np.empty((len(centres), K), np.complex64); left = np.empty_like(S) if rest else None
        for c in np.unique(cents):
            rows = cents == c; turn = 2 * np.pi * f * 2 ** (c / 1200) / sr * off[:, None] * np.arange(1, K + 1)
            co, si = np.cos(turn).astype(np.float32), np.sin(turn).astype(np.float32); s = S[rows]
            re, im = 2 * s @ co, -2 * s @ si; C[rows] = re + 1j * im
            if rest: left[rows] = s - (re @ co.T - im @ si.T) * w
        return C.T, left
    cents = np.zeros(len(centres))
    for _ in range(3):                                                             # the pitch, from how fast the first overtones turn
        K = min(count, 8); C, _none = overtones(np.round(cents / 2) * 2, K); k = np.arange(1, K + 1)[:, None]
        used = f * 2 ** (np.round(cents / 2) * 2 / 1200); mean = (used[1:] + used[:-1]) / 2
        step = np.angle(C[:, 1:] * np.conj(C[:, :-1]) * np.exp(-2j * np.pi * k * mean * hop / sr)) / (2 * np.pi * hop / sr) / k
        weight = np.abs(C[:, 1:] * C[:, :-1]) * k + 1e-15
        d = mean + (step * weight).sum(0) / weight.sum(0); d = np.r_[d[0], (d[1:] + d[:-1]) / 2, d[-1]]
        d = np.convolve(np.pad(d, 2, "edge"), np.ones(5) / 5, "valid")
        cents = np.clip(1200 * np.log2(np.maximum(d, 1) / f), -120, 120)
        if held.sum() > 3:                                                          # before and after the note there is no pitch of its own to follow
            first, last = np.flatnonzero(held)[[0, -1]]; cents[:first] = cents[first]; cents[last + 1:] = cents[last]
    C, left = overtones(np.round(cents / 2) * 2, count, True)
    size = 1 << int(np.ceil(np.log2(n))); P = 2 * np.abs(np.fft.rfft(left, size, axis=1)) ** 2 / size / float((w ** 2).sum()); fr = np.fft.rfftfreq(size, 1 / sr)
    noise = np.sqrt(np.array([P[:, (fr >= lo) & (fr < hi)].sum(1) for lo, hi in zip(EDGES, EDGES[1:])]) + 1e-16)
    return dict(t=inside, amp=np.abs(C).astype(np.float32), cents=cents.astype(np.float32), noise=noise.astype(np.float32),
                band=bands(seg, sr, centres, max(0.012, 1.5 / f)).astype(np.float32), f=f, pitch=pitch, start=start, end=end)

def analyse(x, sr, notes):
    x = np.asarray(x, float); x = x if x.ndim == 1 else x.mean(1)
    return [analyse_note(x, sr, *n[:3]) for n in notes]
