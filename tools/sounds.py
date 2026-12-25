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
    S = {'tram': tram(), 'bell': bell(), 'siren': siren(), 'bang1': bang(0), 'bang2': bang(1), 'bang3': bang(2), 'hum': hum(), 'break': breakd(), 'buzz': buzz(), 'switch': click(), 'ok': ok(), 'roar': roar(), 'drone': drone()}
    for k, x in S.items():
        x = np.asarray(x, float); x = x/np.abs(x).max()*.85
        w = os.path.join(SND, k+'.wav')
        with wave.open(w, 'wb') as f: f.setnchannels(1); f.setsampwidth(2); f.setframerate(R); f.writeframes((x*32767).astype('<i2').tobytes())
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', w, '-map_metadata', '-1', '-fflags', '+bitexact', '-c:a', 'libvorbis', '-q:a', '4', os.path.join(SND, 'dfb_%s.ogg' % k)], check=True); os.remove(w)
    return list(S)


