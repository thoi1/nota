import math, random, struct, sys, wave
random.seed(1129)
with wave.open(sys.argv[1], "wb") as out:
    out.setparams((2, 2, 48000, 0, "NONE", "not compressed"))
    pcm = bytearray()
    for i in range(48000 * 8):
        t = i / 48000
        pulse = sum((0.62 if k % 4 == 0 else 0.35) * max(0, 1 - abs(t-a)/.09) for k,a in enumerate([.3,.88,1.52,2.03,2.54,3.19,3.75,4.20,4.70,5.27,5.79,6.30,6.93,7.50]))
        s = int(32767 * (pulse * (.65 * math.sin(2*math.pi*180*t)+.35*random.uniform(-1,1))))
        pcm.extend(struct.pack("<hh", s, s))
    out.writeframes(pcm)
