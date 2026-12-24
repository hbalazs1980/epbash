#!/usr/bin/env python3
"""Sound for the play command of EPBASH: makes an .epa file from an MP3 (or from anything that ffmpeg can read: .ogg, .flac, .m4a, .wav, a video ...)
  tools/hang.py SONG.MP3 [OUT.EPA] [-r RATE] [-s START] [-t SECONDS] [-n TITLE] [-m KB] [-w OUT.WAV]
  -r  samples in a second, 4000-14000 (11025). A second is RATE / 2 bytes: a song of 4 minutes is 1.3 MB with 11025, 0.95 MB with 8000
  -s  where to start, -t how much of it (seconds)
  -n  the title that is shown (the name of the file)
  -m  the free memory of the Enterprise in KB (the command free tells it): the rate is chosen so that the song fits, at most RATE
  -w  the result as a .wav, to listen to it on the PC
Needs python3 and ffmpeg (Manjaro: sudo pacman -S ffmpeg). The file has 4 bits for a sample (ADPCM), src/wav.c plays it."""
import sys, os, subprocess, struct, argparse
STEPS = [2, 3, 4, 6, 8, 11, 15, 20, 27, 36, 48, 64, 85, 113, 150, 200]        # the same as in src/wav.c
ADJ = [-1, -1, 0, 0, 1, 2, 3, 4]
LOW, HIGH = 2, 253                      # the last sample stays between them: the Z80 does not check it
def tables():
    d = [[0] * 16 for _ in STEPS]; n = [[0] * 16 for _ in STEPS]
    for i, s in enumerate(STEPS):
        for j in range(16):
            v = min((s * (2 * (j & 7) + 1) + 4) >> 3, 255); v = -v if j & 8 else v
            d[i][j] = v; n[i][j] = max(0, min(15, i + ADJ[j & 7]))
    # the best code for a step and a wanted change
    best = [[min(range(16), key=lambda j: abs(row[j] - e)) for e in range(-256, 257)] for row in d]
    return d, n, best
def encode(pcm):                        # bytes, 8 bits without sign -> the codes, and what is heard
    D, N, B = tables(); p, s = 128, 0; out = bytearray(len(pcm)); heard = bytearray(len(pcm))
    for i, x in enumerate(pcm):
        j = B[s][x - p + 256]; q = p + D[s][j]
        if q < LOW or q > HIGH:
            j = min((k for k in range(16) if LOW <= p + D[s][k] <= HIGH), key=lambda k: abs(p + D[s][k] - x)); q = p + D[s][j]
        p = q; s = N[s][j]; out[i] = j; heard[i] = p
    return out, heard
def sound(f, rate, start, length):
    cut = min(rate * 0.47, 7000)
    c = ['ffmpeg', '-v', 'error', '-nostdin'] + (['-ss', str(start)] if start else []) + ['-i', f] + (['-t', str(length)] if length else [])
    c += ['-vn', '-ac', '1', '-af', 'highpass=f=60,lowpass=f=%d,dynaudnorm=f=250:g=15:p=0.95:m=8,alimiter=limit=0.97' % cut, '-ar', str(rate), '-f', 's16le', '-']
    try: r = subprocess.run(c, stdout=subprocess.PIPE)
    except FileNotFoundError: sys.exit('hang.py: ffmpeg is needed')
    if r.returncode or len(r.stdout) < 2: sys.exit('hang.py: ffmpeg cannot read ' + f)
    v = memoryview(r.stdout[:len(r.stdout) & ~1]).cast('h')
    return bytes(max(LOW, min(HIGH, (x >> 8) + 128)) for x in v)
def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('song'); a.add_argument('out', nargs='?'); a.add_argument('-r', type=int, default=11025); a.add_argument('-s', type=float, default=0)
    a.add_argument('-t', type=float, default=0); a.add_argument('-n'); a.add_argument('-m', type=int, default=0); a.add_argument('-w')
    o = a.parse_args(); rate = max(4000, min(14000, o.r)); name = os.path.splitext(os.path.basename(o.song))[0]
    out = o.out or ''.join(c for c in name.upper() if c.isalnum() and c.isascii())[:8] + '.EPA'
    if not o.song or not os.path.exists(o.song): sys.exit('hang.py: no such file: ' + o.song)
    pcm = sound(o.song, rate, o.s, o.t)
    if o.m and len(pcm) / 2 > o.m * 1024:
        rate = int(rate * o.m * 1024 * 2 / len(pcm)) - 1
        if rate < 4000: print('It does not fit into the memory: it will be played in parts, with a pause between them.'); rate = 4000
        pcm = sound(o.song, rate, o.s, o.t)
    pcm += bytes([128]) * (-(len(pcm) + 128) % 512)     # whole pages with the header
    codes, heard = encode(pcm)
    title = ''.join(c if 32 <= ord(c) < 127 else {'á': 'a', 'é': 'e', 'í': 'i', 'ó': 'o', 'ö': 'o', 'ő': 'o', 'ú': 'u', 'ü': 'u', 'ű': 'u'}.get(c.lower(), '?') for c in (o.n or name))[:47]
    head = b'EPA1' + struct.pack('<HI', rate, len(pcm)) + bytes(6) + title.encode().ljust(48, b'\0')
    with open(out, 'wb') as f: f.write(head + bytes(codes[i] << 4 | codes[i + 1] for i in range(0, len(codes), 2)))
    if o.w:
        import wave
        with wave.open(o.w, 'wb') as w: w.setnchannels(1); w.setsampwidth(1); w.setframerate(rate); w.writeframes(bytes(heard))
    e = sum((x - y) ** 2 for x, y in zip(pcm, heard)) / len(pcm); s = sum((x - 128) ** 2 for x in pcm) / len(pcm)
    from math import log10
    print('%s: %d:%02d, %d samples in a second, %d KB, signal to noise %.1f dB' % (out, len(pcm) // rate // 60, len(pcm) // rate % 60, rate, os.path.getsize(out) // 1024, 10 * log10((s + 1e-9) / (e + 1e-9))))
if __name__ == '__main__': main()
