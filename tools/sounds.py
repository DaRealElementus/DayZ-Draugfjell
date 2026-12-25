"""Synthesised sounds (mono ogg). Needs ffmpeg."""
import os, subprocess
def sounds(SND):
    import numpy as np, wave
    R = 44100; rng = np.random.default_rng(3)
    t = lambda s: np.arange(int(R*s))/R
    def lp(x, k): return np.convolve(x, np.ones(k)/k, 'same')
    def loop(x, n=4000):
        f = np.linspace(0, 1, n); x[:n] = x[:n]*f+x[-n:]*(1-f); return x[:-n]
    def siren():
        a = t(4); f = 520+260*np.clip(np.sin(2*np.pi*a/2)*3, -1, 1); p = 2*np.pi*np.cumsum(f)/R
        return np.tanh(2.2*(np.sin(p)+.4*np.sin(2*p)+.2*np.sin(3*p)))*.6
    def bang(s):
        a = t(.9); x = sum(np.sin(2*np.pi*f*a+s*i)*np.exp(-a*d)*g for i, (f, d, g) in enumerate(((62+s*4, 9, 1), (143+s*7, 12, .6), (371, 16, .3), (913+s*31, 22, .15))))
        return x+lp(rng.standard_normal(len(a)), 9)*np.exp(-a*45)*1.6
    def hum():
        a = t(4.1); return loop(np.sin(2*np.pi*50*a)*.4+np.sin(2*np.pi*100*a)*.3+np.sin(2*np.pi*37.5*a)*.2*np.sign(np.sin(2*np.pi*12.5*a))+lp(rng.standard_normal(len(a)), 40)*.7)
    def breakd(): a = t(2); return bang(1).tolist()+(lp(rng.standard_normal(int(R*1.1)), 5)*np.exp(-t(1.1)*3)*.6).tolist()
    def buzz(): a = t(.6); return np.sign(np.sin(2*np.pi*110*a))*.4*np.minimum(1, (0.6-a)*20)
    def click(): a = t(.35); return (np.sin(2*np.pi*180*a)+.5*rng.standard_normal(len(a)))*np.exp(-a*40)
    def ok(): a = t(.7); return np.where(a < .3, np.sin(2*np.pi*660*a), np.sin(2*np.pi*990*a))*.5*np.exp(-np.mod(a, .3)*4)
    def roar():
        a = t(2.6); f = 58+26*np.sin(a*3)+9*lp(rng.standard_normal(len(a)), 900)*30; p = 2*np.pi*np.cumsum(f)/R
        return np.tanh(3*(np.sin(p)+.6*np.sin(2.02*p)+.5*np.sin(3.1*p)+lp(rng.standard_normal(len(a)), 6)*.9))*np.sin(np.pi*a/2.6)**.5
    def drone():
        a = t(8.1); return loop(lp(rng.standard_normal(len(a)), 260)*6+np.sin(2*np.pi*41*a)*.25*(1+np.sin(2*np.pi*a/4)))
    def tram():
        a = t(6.4); x = lp(rng.standard_normal(len(a)), 90)*5+np.sin(2*np.pi*31*a)*.5+np.sin(2*np.pi*318*a+2*np.sin(2*np.pi*.8*a))*.05
        for k in range(8):
            for o in (0, .14): i = int((k*.8+o)*R); c = t(.12); y = np.sin(2*np.pi*140*c)*np.exp(-c*45)*1.6; x[i:i+len(y)] += y[:len(x)-i]
        return loop(x[:int(R*6.4)], 2000)
    def bell(): a = t(2.2); y = sum(np.sin(2*np.pi*f*a)*np.exp(-a*d)*g for f, d, g in ((880, 2.2, 1), (1767, 3.5, .5), (2640, 5, .3))); z = y.copy(); k = int(R*.32); z[k:] += y[:-k]; return z
    def verb(x, s=2.2, mix=.5):      # big concrete room
        n = int(R*s); h = lp(rng.standard_normal(n), 6)*np.exp(-np.arange(n)/R*5/s); N = len(x)+n; w = np.fft.irfft(np.fft.rfft(x, N)*np.fft.rfft(h, N), N); y = np.zeros(N); y[:len(x)] = x; return y/np.abs(y).max()*(1-mix)+w/np.abs(w).max()*mix
    def fade(x, a=.05, b=.6): n = len(x); u = np.arange(n)/R; return x*np.minimum(1, u/a)*np.minimum(1, (n/R-u)/b)
    glide = lambda f: np.sin(2*np.pi*np.cumsum(f)/R)
    def chime(): a = t(2.4); return verb(sum(np.where(a > o, np.sin(2*np.pi*f*(a-o))*np.exp(-np.maximum(0, a-o)*2.4), 0) for f, o in ((587, 0), (440, .45), (349, .9))), 2.5, .45)
    def powerup(): a = t(6); f = 28+92*(1-np.exp(-a*.6)); x = glide(f)+.5*glide(2*f)+.18*glide(9*f)*np.minimum(1, a/4)+lp(rng.standard_normal(len(a)), 60)*2*np.minimum(1, a/3); c = bang(2)*1.2; x[:len(c)] += c; return verb(fade(x, .02, 2), 2, .3)
    def powerdown(): a = t(4.5); f = 120*np.exp(-a*.75)+16; x = glide(f)+.5*glide(2*f)+.15*glide(9*f); c = bang(0)*2; x[:len(c)] += c; return verb(fade(x*np.exp(-a*.4), .01, 1), 2.4, .4)
    def alarm(): a = t(6); g = (np.mod(a, 1.2) < .75); f = np.where(np.mod(a, 1.2) < .38, 392, 311.); return verb(np.tanh(3*(glide(f)+.5*glide(2.01*f)+.3*glide(3*f)))*lp(g.astype(float), 400), 3, .5)
    def radio():
        a = t(8); n = rng.standard_normal(len(a)); x = (lp(n, 3)-lp(n, 25))*(.35+.25*lp((rng.random(len(a)) > .9995).astype(float), 3000)*300); k = 0
        for ch in '... --- ...   ... --- ...':
            d = .09 if ch == '.' else .27 if ch == '-' else .2
            if ch != ' ': i = int((1+k)*R); q = t(d); x[i:i+len(q)] += np.sin(2*np.pi*720*q)*.55
            k += d+.09
        return fade(x, .1, 1)
    def heli():
        a = t(26); up = np.minimum(1, (a/19)**2); bad = np.clip((a-18.5)/7, 0, 1); f = 10.4*(1-.35*bad)+1.6*bad*np.sin(2*np.pi*.9*a); ph = np.cumsum(f)/R; q = np.mod(ph, 1)
        blade = np.exp(-q*7)*np.sin(2*np.pi*62*q/10.4*1.0+.3)+np.exp(-q*14)*lp(rng.standard_normal(len(a)), 12)*2.2; whine = glide(1180-520*bad+60*bad*np.sin(2*np.pi*2.3*a))*.09+glide(2350-1000*bad)*.04
        x = (blade+whine+lp(rng.standard_normal(len(a)), 70)*1.3)*up; g = (np.mod(a, .5) < .25)*np.sin(2*np.pi*930*a)*.3*(bad > .05); return verb(fade(x+g*bad, .5, .05), 1.4, .25)[:len(a)]
    def voice(a, f0, seed):           # throat: buzzing pitch through two formants
        r = np.random.default_rng(seed); f = f0*(1+.05*np.sin(2*np.pi*r.uniform(3, 6)*a)+.4*np.sin(np.pi*np.clip(a/a[-1], 0, 1))); p = 2*np.pi*np.cumsum(f)/R; b = np.tanh(4*np.sin(p)+2*np.sin(.5*p)); h = lp(b, 14)-lp(b, 70); return h+.25*lp(r.standard_normal(len(a)), 5)*np.abs(h)
    def howl():
        a = t(6); x = np.zeros(len(a))
        for k in range(9): i = int(rng.uniform(0, 2.2)*R); d = t(rng.uniform(1.8, 3.6)); y = voice(d, rng.uniform(85, 240), 100+k)*np.maximum(0, np.sin(np.pi*d/d[-1]))**.7*rng.uniform(.3, 1); y = y[:len(x)-i]; x[i:i+len(y)] += y
        return verb(x, 4, .65)
    def horde():
        a = t(9); x = lp(rng.standard_normal(len(a)), 300)*7; env = np.maximum(0, np.sin(np.pi*a/9))**.6
        for k in range(330): i = int(rng.uniform(0, 8.8)*R); d = t(.13); y = (np.sin(2*np.pi*rng.uniform(48, 85)*d)+.5*lp(rng.standard_normal(len(d)), 20)*3)*np.exp(-d*30)*rng.uniform(.2, .9); y = y[:len(x)-i]; x[i:i+len(y)] += y
        for k in range(16): i = int(rng.uniform(0, 7)*R); d = t(rng.uniform(.7, 1.9)); y = voice(d, rng.uniform(70, 170), 200+k)*np.sin(np.pi*d/d[-1])*rng.uniform(.3, .9); y = y[:len(x)-i]; x[i:i+len(y)] += y
        return verb(x*env, 2.2, .35)
    def finale(): a = t(9); return verb(fade(sum(glide(f*(1+.002*np.sin(2*np.pi*(3+k*.4)*a)))*np.minimum(1, np.maximum(0, a-k*.7)/2.5) for k, f in enumerate((73.4, 110, 146.8, 220, 293.7, 370))), .5, 3), 4, .5)
    def geiger(rate):
        x = np.zeros(int(R*1.1)); c = t(.004); q = np.sin(2*np.pi*2600*c)*np.exp(-c*900)
        for i in (rng.random(rate)*(len(x)-300)).astype(int): x[i:i+len(q)] += q
        return x
    def vent(): a = t(5.2); return loop(lp(rng.standard_normal(len(a)), 18)*2.2*(1+.12*np.sin(2*np.pi*7*a))+np.sin(2*np.pi*47*a)*.4+np.sin(2*np.pi*94*a)*.2)
    # the recording supplied for the mod: rotor from .4 s, something snaps at 2.6, impact at 6.8, debris until the end
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'audio', 'helicopter_crash.ogg'), '-ac', '1', '-ar', str(R), '-f', 's16le', '-'], check=True, capture_output=True).stdout
    clip = np.frombuffer(raw, '<i2')/32768.; clip = clip/np.abs(clip).max(); HIT = 6.8; FLIGHT = 26       # FLIGHT is also in DFB_Disaster.c
    def flight():       # far rotors, heard through the rock, then the recording in one piece so that the impact has no gap
        far = lp(heli(), 40); i = int((FLIGHT-HIT)*R); x = np.zeros(i+len(clip)); a = np.arange(len(far))/R
        far = far/np.maximum(.05, np.minimum(1, a/19))**1.35      # audible from the start, still growing
        x[:len(far)] = far/np.abs(far[:i]).max()*.4*np.clip((FLIGHT-HIT+3-a)/2.6, 0, 1); x[i:] += clip; return x
    def impact(): y = clip[int((HIT-.05)*R):].copy(); y[:1500] *= np.linspace(0, 1, 1500); return y
    S = {'chime': chime(), 'powerup': powerup(), 'powerdown': powerdown(), 'alarm': alarm(), 'radio': radio(), 'heli': flight(), 'crash': impact(), 'howl': howl(), 'horde': horde(), 'finale': finale(), 'geiger1': geiger(4), 'geiger2': geiger(24), 'vent': vent(), 'tram': tram(), 'bell': bell(), 'siren': siren(), 'bang1': bang(0), 'bang2': bang(1), 'bang3': bang(2), 'hum': hum(), 'break': breakd(), 'buzz': buzz(), 'switch': click(), 'ok': ok(), 'roar': roar(), 'drone': drone()}
    for k, x in S.items():
        x = np.asarray(x, float); x = x/np.abs(x).max()*.85
        w = os.path.join(SND, k+'.wav')
        with wave.open(w, 'wb') as f: f.setnchannels(1); f.setsampwidth(2); f.setframerate(R); f.writeframes((x*32767).astype('<i2').tobytes())
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', w, '-map_metadata', '-1', '-fflags', '+bitexact', '-c:a', 'libvorbis', '-q:a', '4', os.path.join(SND, 'dfb_%s.ogg' % k)], check=True); os.remove(w)
    return list(S)


