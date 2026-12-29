"""The manual's pictures and sounds, filmed in the simulator.
   In the container:  python3 manual/make.py film OUT      runs manual/clips/*.txt (called by docker/build.sh manual)
   On your computer:  python manual/make.py pack           out/manual -> manual/img, manual/snd (needs Pillow and numpy)
                      python manual/make.py page           manual/page.html -> manual/index.html, the page reference read from the source
A clip is a simulator script with one word more: `film N` takes N pictures, 12 a second."""
import glob, os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
def film(out):
    host = os.path.abspath(sys.argv[3]); jobs = []
    for f in sorted(glob.glob(here + "/clips/*.txt")):
        n = os.path.basename(f)[:-4]; d = f"{out}/{n}"; os.makedirs(d, exist_ok=True); k = 0; s = []
        for l in open(f):
            if l.startswith("film "):
                for _ in range(int(l.split()[1])): s += ["wait 80\n", f"shot f{k:03d}.png\n"]; k += 1
            else: s.append(l)
        open(f"{d}/script", "w").writelines(s)
        jobs.append((n, subprocess.Popen([host, "script", "."], cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)))
    bad = 0
    for n, p in jobs:
        o = p.communicate()[0].decode(); print(n, o.strip().splitlines()[-1]); bad |= p.returncode
    sys.exit(bad)
def pack():
    import wave, numpy as np
    from PIL import Image
    os.makedirs(here + "/img", exist_ok=True); os.makedirs(here + "/snd", exist_ok=True)
    for d in sorted(glob.glob(here + "/../out/manual/*/")):
        n = os.path.basename(d.rstrip("/\\")); fr = [Image.open(f).convert("RGB") for f in sorted(glob.glob(d + "f[0-9][0-9][0-9].png"))]
        for f in glob.glob(d + "*.png"):
            b = os.path.basename(f)
            if not (b[0] == "f" and b[1:4].isdigit()): Image.open(f).convert("RGB").quantize(128, dither=0).save(f"{here}/img/{b}", optimize=True)
        if fr:
            if n == "hero": fr = [x.crop((0, 46, 240, 186)).resize((120, 70), Image.NEAREST) for x in fr]
            tile = Image.new("RGB", (fr[0].width * 8, fr[0].height * ((len(fr) + 7) // 8)))      # one palette for the whole clip: nothing flickers
            for i, x in enumerate(fr): tile.paste(x, (i % 8 * x.width, i // 8 * x.height))
            pal = tile.quantize(200, dither=0); q = [x.quantize(palette=pal, dither=0) for x in fr]
            q[0].save(f"{here}/img/{n}.gif", save_all=True, append_images=q[1:], duration=80, loop=0, optimize=False, disposal=1)
            fr[len(fr) * 2 // 3].quantize(128, dither=0).save(f"{here}/img/{n}-still.png", optimize=True)
        for f in glob.glob(d + "*.wav"):
            w = wave.open(f); b = w.getsampwidth(); r = w.getframerate(); raw = np.frombuffer(w.readframes(w.getnframes()), np.uint8).reshape(-1, b)
            x = np.zeros(len(raw), np.int32)
            for i in range(b): x |= raw[:, i].astype(np.int32) << (8 * (4 - b + i))
            m = (x / 2**31).reshape(-1, w.getnchannels()).mean(1); to = 32000; k = int(len(m) * to / r)
            S = np.fft.rfft(m)[:k // 2 + 1]; m = np.fft.irfft(S, k) * k / len(m); e = min(4000, k); m[-e:] *= np.linspace(1, 0, e)
            h = 640; loud = np.array([abs(m[i:i + h]).max() for i in range(0, len(m), h)]) > 0.004 * abs(m).max(); run = 0; keep = []      # long silences out
            for i, v in enumerate(loud):
                run = 0 if v else run + 1
                if run < 9: keep.append(m[i * h:i * h + h])
            m = np.concatenate(keep)
            m *= 0.89 / max(abs(m).max(), 1e-6)
            o = wave.open(f"{here}/snd/{os.path.basename(f)}", "wb"); o.setnchannels(1); o.setsampwidth(2); o.setframerate(to); o.writeframes((m * 32767).astype("<i2").tobytes()); o.close()
def page():
    """page.html with every page of the firmware put in, read from its source: index.html"""
    import re, html
    a = open(here + "/../app.c", encoding="utf-8").read(); h = open(here + "/../screen.inc", encoding="utf-8").read()
    lab = {}
    for k, v in re.findall(r'\[(P_\w+)(?: \.\.\. P_\w+)?\] = \{"([^"]+)"', a[a.index("PD[P_N]"):a.index("N_SHAPE")]): lab[k] = v
    hlp = {}
    for k, v in re.findall(r'\[(P_\w+)(?: \.\.\. P_\w+)?\] = "([^"]+)"', h): hlp[k] = v
    for k, l, b, t in [("V_DEC12", "DECAY", 0, "How long both strings ring"), ("V_DMP12", "DAMP", 0, "How soon they lose their light"), ("V_SLOT", "SLOT", 0, "Which of the four vines"),
                       ("V_SRC", "SOURCE", "P_MSRC0", 0), ("V_AMT", "AMOUNT", "P_MAMT0", 0), ("V_DST", "TARGET", "P_MDST0", 0), ("V_RES", "BLOSSOM", 0, "Which of the eight blossoms"), ("V_RF", "TUNE", "P_RF0", 0),
                       ("V_RG", "FB", "P_RG0", 0), ("V_RL", "SWAY", "P_RL0", 0), ("V_RLALL", "BLOSSOMS", 0, "The wave on all eight blossoms"), ("V_STEP", "BEAD", 0, "Which step of the phrase"),
                       ("V_LOCK", "LOCK", 0, "A locked step never drifts"), ("V_SRATE", "STEP IS", 0, "How long one step is"),
                       ("V_PADS", "PADS", 0, "How the pads answer your touch"), ("V_XCURVE", "MIDI KEYS", 0, "How your MIDI keys answer"),
                       ("V_XRANGE", "RANGE", 0, "From the softest key to the hardest"), ("V_XLEAN", "LEAN BY", 0, "What bows a string from MIDI")]:
        lab[k] = l; hlp[k] = hlp[b] if b else t
    P = re.findall(r'\{"([^"]+)", B_(\w+), G_\w+, \{([^}]+)\}, (0|"[^"]*")\}', a[a.index("static const page_t PAGE[]"):a.index("#define NPAGE")])
    say = {"PLAY": "The four gestures", "HANDS": "Your keys, played by two hands", "OSTINATO": "Your phrase, going its own way"}; out = []; was = None
    for i, (n, b, k, t) in enumerate(P):
        if b != was:
            out.append(("</div></section>" if was else "") + f'<section class="btn" id="b-{b.lower()}"><h3>{b}</h3><div class="pages">'); was = b
        dl = "".join(f"<dt>{lab[x]}</dt><dd>{html.escape(hlp[x])}</dd>" for x in k.replace(" ", "").split(",") if x != "V_NONE")
        out.append(f'<article><img src="img/page{i:02d}.png" width="240" height="240" loading="lazy" alt="The {n} page"><div><h4>{n}</h4><p>{html.escape(t.strip(chr(34)) if t != "0" else say[n])}</p><dl>{dl}</dl></div></article>')
    s = open(here + "/page.html", encoding="utf-8").read().replace("<!--PAGES-->", "\n".join(out) + "</div></section>")
    open(here + "/index.html", "w", encoding="utf-8", newline="\n").write(s); print(len(P), "pages")
{"film": lambda: film(sys.argv[2]), "pack": pack, "page": page}[sys.argv[1]]()
