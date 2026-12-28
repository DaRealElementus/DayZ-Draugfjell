"""Synthesised sounds (mono ogg). Needs ffmpeg."""
import os, subprocess
def sounds(SND, only=None):
    import numpy as np, wave
    R = 44100; rng = np.random.default_rng(3)
    t = lambda s: np.arange(int(R*s))/R
    def lp(x, k): return np.convolve(x, np.ones(k)/k, 'same')
    def loop(x, n=4000):
        f = np.linspace(0, 1, n); x[:n] = x[:n]*f+x[-n:]*(1-f); return x[:-n]
    def bang(s):
        a = t(.9); x = sum(np.sin(2*np.pi*f*a+s*i)*np.exp(-a*d)*g for i, (f, d, g) in enumerate(((62+s*4, 9, 1), (143+s*7, 12, .6), (371, 16, .3), (913+s*31, 22, .15))))
        return x+lp(rng.standard_normal(len(a)), 9)*np.exp(-a*45)*1.6
    def hum():
        a = t(4.1); return loop(np.sin(2*np.pi*50*a)*.4+np.sin(2*np.pi*100*a)*.3+np.sin(2*np.pi*37.5*a)*.2*np.sign(np.sin(2*np.pi*12.5*a))+lp(rng.standard_normal(len(a)), 40)*.7)
    def buzz(): a = t(.6); return np.sign(np.sin(2*np.pi*110*a))*.4*np.minimum(1, (0.6-a)*20)
    def click(): a = t(.35); return (np.sin(2*np.pi*180*a)+.5*rng.standard_normal(len(a)))*np.exp(-a*40)
    def ok(): a = t(.7); return np.where(a < .3, np.sin(2*np.pi*660*a), np.sin(2*np.pi*990*a))*.5*np.exp(-np.mod(a, .3)*4)
    def drone():
        a = t(8.1); return loop(lp(rng.standard_normal(len(a)), 260)*6+np.sin(2*np.pi*41*a)*.25*(1+np.sin(2*np.pi*a/4)))
    def bell(): a = t(2.2); y = sum(np.sin(2*np.pi*f*a)*np.exp(-a*d)*g for f, d, g in ((880, 2.2, 1), (1767, 3.5, .5), (2640, 5, .3))); z = y.copy(); k = int(R*.32); z[k:] += y[:-k]; return z
    def verb(x, s=2.2, mix=.5):      # big concrete room
        n = int(R*s); h = lp(rng.standard_normal(n), 6)*np.exp(-np.arange(n)/R*5/s); N = len(x)+n; w = np.fft.irfft(np.fft.rfft(x, N)*np.fft.rfft(h, N), N); y = np.zeros(N); y[:len(x)] = x; return y/np.abs(y).max()*(1-mix)+w/np.abs(w).max()*mix
    def fade(x, a=.05, b=.6): n = len(x); u = np.arange(n)/R; return x*np.minimum(1, u/a)*np.minimum(1, (n/R-u)/b)
    glide = lambda f: np.sin(2*np.pi*np.cumsum(f)/R)
    def chime(): a = t(2.4); return verb(sum(np.where(a > o, np.sin(2*np.pi*f*(a-o))*np.exp(-np.maximum(0, a-o)*2.4), 0) for f, o in ((587, 0), (440, .45), (349, .9))), 2.5, .45)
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
    def finale(): a = t(9); return verb(fade(sum(glide(f*(1+.002*np.sin(2*np.pi*(3+k*.4)*a)))*np.minimum(1, np.maximum(0, a-k*.7)/2.5) for k, f in enumerate((73.4, 110, 146.8, 220, 293.7, 370))), .5, 3), 4, .5)
    def geiger(rate):
        x = np.zeros(int(R*1.1)); c = t(.004); q = np.sin(2*np.pi*2600*c)*np.exp(-c*900)
        for i in (rng.random(rate)*(len(x)-300)).astype(int): x[i:i+len(q)] += q
        return x
    # the recording supplied for the mod: rotor from .4 s, something snaps at 2.6, impact at 6.8, debris until the end
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'audio', 'helicopter_crash.ogg'), '-ac', '1', '-ar', str(R), '-f', 's16le', '-'], check=True, capture_output=True).stdout
    clip = np.frombuffer(raw, '<i2')/32768.; clip = clip/np.abs(clip).max(); HIT = 6.8; FLIGHT = 26       # FLIGHT is also in DFB_Disaster.c
    def flight():       # far rotors, heard through the rock, then the recording in one piece so that the impact has no gap
        far = lp(heli(), 40); i = int((FLIGHT-HIT)*R); x = np.zeros(i+len(clip)); a = np.arange(len(far))/R
        far = far/np.maximum(.05, np.minimum(1, a/19))**1.35      # audible from the start, still growing
        x[:len(far)] = far/np.abs(far[:i]).max()*.4*np.clip((FLIGHT-HIT+3-a)/2.6, 0, 1); x[i:] += clip; return x
    def impact(): y = clip[int((HIT-.05)*R):].copy(); y[:1500] *= np.linspace(0, 1, 1500); return y
    def voices(d):          # the Static. In the first recording: 0.25-1.6 s, 2.36-5.3 s and 6.35-12.2 s
        def cut(name, a, b, fi, fo, room):
            f = [q for q in os.listdir(d) if name in q]; assert len(f) == 1, (name, f)
            y = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-ss', str(a), '-t', str(b-a), '-i', os.path.join(d, f[0]), '-ac', '1', '-ar', str(R), '-f', 's16le', '-'], check=True, capture_output=True).stdout, '<i2')/32768.
            return verb(fade(y, fi, fo), 1.8, room)
        return {'come': cut('come-here', .22, 1.75, .02, .25, .45), 'found': cut('come-here', 6.33, 11.2, .01, 1.4, .25),
                'shriek1': cut('glitchy-screams', .03, 3.4, .01, .7, .3), 'shriek2': cut('glitchy-screams', 5.9, 8.8, .01, .7, .3)}
    def mixes(d):           # everything made from the downloaded recordings (names in README, Credits); they are not in the repository
        cache = {}
        def rec(name, a=0., b=None, pitch=1., fi=.01, fo=.05):      # part of a recording, pitch < 1 = deeper and slower
            if name not in cache:
                f = [q for q in os.listdir(d) if name in q]; assert len(f) == 1, (name, f)
                y = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', os.path.join(d, f[0]), '-ac', '1', '-ar', str(R), '-f', 's16le', '-'], check=True, capture_output=True).stdout, '<i2')/32768.; cache[name] = y/np.abs(y).max()
            y = cache[name][int(a*R):int(b*R) if b else None]; y = np.interp(np.arange(0, len(y)-1, pitch), np.arange(len(y)), y)
            n = lambda q: max(2, int(q*R)); y = y.copy(); y[:n(fi)] *= np.linspace(0, 1, n(fi)); y[-n(fo):] *= np.linspace(1, 0, n(fo)); return y/np.abs(y).max()
        def mix(sec, *parts):       # (when, gain, sound)
            x = np.zeros(int(sec*R))
            for at, g, y in parts: i = int(at*R); y = y[:len(x)-i]; x[i:i+len(y)] += g*y
            return x
        F, Z, G, H = 'female-zombie-screams', 'zombie-scream-3', 'zombie-sound', 'zombie-horde'
        W = ((.1, 5.6), (8.1, 13.), (16.2, 20.7), (24.4, 29.))
        o = {}
        # ---- the pilot. Times are positions in the voice recording
        def band(x, lo=280, hi=3700): X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1/R); return np.fft.irfft(X/(1+(lo/np.maximum(f, 1))**6)/(1+(f/hi)**8), len(x))
        def static(n): q = rng.standard_normal(n); return band(q, 600, 4200)
        def radio_voice(a, b, hiss=.022, drop=0, drive=1.5):      # even out the level, overdrive, narrow band, hiss, key clicks
            y = band(rec('pilot-voice', a, b, 1., .02, .03)); env = np.sqrt(np.maximum(lp(y*y, 13000), 0)); y = y/(env+.3*env.max()); y = np.tanh(drive*y/np.abs(y).max()); n = int(.22*R)
            y = np.concatenate([np.zeros(n), y, np.zeros(n)]); h = static(len(y))*hiss
            if drop:        # the signal fades in and out
                k = np.interp(np.arange(len(y)), np.linspace(0, len(y), 26), rng.uniform(0, 1, 26)); g = np.clip(.45+1.5*k, 0, 1)**(1+drop); y = y*g; h = h+static(len(y))*(1-g)*.32
            y = band(y+h, 260, 3900); c = static(int(.05*R))*np.exp(-t(.05)*60)*.8; y[:len(c)] += c; e = static(int(.13*R))*np.linspace(1, .2, int(.13*R))*.4; y[-len(e):] += e; return y/np.abs(y).max()
        morse = radio(); one = radio_voice(3.5, 9.75, .03, .3)
        o['radio'] = verb(fade(mix(10.5, (0, .55, morse[:int(3.6*R)]), (3.2, 1, one), (0, .09, static(int(10.5*R)))), .1, .8), 1.4, .16)
        o['answer'] = verb(mix(10.2, (0, .5, static(int(.5*R))*.4), (.35, 1, radio_voice(11.1, 20.25, .02))), 1.4, .16)
        o['pilot'] = fade(radio_voice(40.75, 47.5, .03, .4, 1.3), .05, .6)
        fly = flight(); fly = fly/np.abs(fly).max()
        for at, a, b, g in ((3., 21.7, 24.85, .5), (9.5, 27., 30.95, .55), (17., 32.6, 36., .75), (23.1, 37.15, 39.75, 1.1)):      # the last one ends with the impact at 26
            v = radio_voice(a, b, .02)[:int((FLIGHT+.05-at)*R)].copy(); v[-300:] *= np.linspace(1, 0, 300); i = int(at*R); duck = np.ones(len(fly)); duck[i:i+len(v)] = .42; duck = lp(duck, 4000); duck[int(FLIGHT*R)-400:] = 1; fly = fly*duck; fly[i:i+len(v)] += v*g
        o['heli'] = np.tanh(1.1*fly)
        # fists on steel: single hits out of three recordings on top of the steel door
        for k, (n, a, b, p) in enumerate((('pounding-on-door', .32, .53, .8), ('pounding-on-door', .75, .96, .7), ('pounding-on-door', 1.62, 1.95, .85), ('intense-door', .39, .69, .75), ('intense-door', 1.01, 1.31, .85), ('door-knock-1', .02, .27, .6))):
            o['bang%d' % (k+1)] = verb(mix(.9, (0, 1, rec(n, a, b, p, .002, .08)), (.004, .55, bang(k % 3)/1.6)), .9, .22)
        o['break'] = verb(mix(2.6, (0, .9, rec('metal-shatter', pitch=.8)), (0, .9, rec('clank-car', pitch=.75)), (.1, .4, rec('clank-car', pitch=.5)), (0, .5, bang(1)/1.6)), 1.4, .25)
        # one scream for every occasion: deeper ones read as bigger bodies
        for k, (n, a, b, p) in enumerate(((F, *W[0], .92), (F, *W[1], .8), (F, *W[2], 1.06), (Z, 0, 6.2, .9), (Z, 0, 4., 1.1), (F, W[3][0], W[3][1], .68))): o['scream%d' % (k+1)] = verb(fade(rec(n, a, min(b, a+3.6), p, .02, .7), .02, .5), 1.6, .3)
        # behind a rupture: moans that never quite stop
        g = [rec(G, a, b, p, .05, .15) for a, b, p in ((.2, 1.1, .8), (1.75, 2.7, .7), (4.4, 7.05, .75), (3.1, 3.9, .9), (4.4, 7.05, 1.))]
        o['moans'] = loop(lp(verb(mix(13, (.3, .8, g[0]), (1.6, .9, g[2]), (4., .6, g[3]), (5., .8, g[1]), (6.6, .7, g[4]), (8.4, .8, g[0]), (9.4, .9, g[2])), 2.5, .5), 4)[:int(13*R)], 9000)
        # far off in the tunnels: slow, muffled, all voices at once
        far = mix(6.5, (0, .6, rec(F, *W[1], .78)), (.5, .5, rec(Z, 0, 6.2, .72)), (.9, .55, rec(F, *W[0], .9)), (1.6, .5, rec(F, *W[2], .7)), (1.2, .5, rec('dragon-roar-364478', 0, 5, .8)), (2., .5, rec(H, pitch=.7)))
        o['howl'] = verb(fade(lp(far, 5), .3, 1.2), 4.5, .6)
        def feet(sec, n):
            x = np.zeros(int(sec*R)); q = t(.13)
            for k in range(n): i = int(rng.uniform(0, sec-.2)*R); x[i:i+len(q)] += (np.sin(2*np.pi*rng.uniform(48, 85)*q)+1.5*lp(rng.standard_normal(len(q)), 20))*np.exp(-q*30)*rng.uniform(.2, .9)
            return x/np.abs(x).max()
        pack = mix(9, (0, .8, rec(H, 0, 5.6, .9, .4, .8)), (2.6, .8, rec(H, 0, 5.6, 1.05, .8, .6)), (1.2, .5, rec(H, 0, 5.6, .7, .8, 1.)), (0, .75, feet(9, 420)), (.8, .4, rec(F, *W[2], 1.)), (3.4, .4, rec(Z, 0, 4, .85)), (5.4, .4, rec(F, *W[0], .84)))
        o['horde'] = verb(fade(pack, .6, 1.2), 1.8, .28)
        # the Growth: monster on top, dragons an octave down below, wet gurgle in the throat
        for k, (n, a, b, p, u, q) in enumerate((('monster-roar', .1, 4.2, .78, 'dragon-roar-364478', .6), ('dragon-roar-2', 0, 6.6, .75, 'monster-roar', .55), ('epic-dragon', 0, 3.3, .7, 'dragon-roar-2', .5))):
            o['roar%d' % (k+1)] = verb(np.tanh(1.5*mix(5.5, (0, 1, rec(n, a, b, p, .02, .5)), (.1, .7, rec(u, 0, 4., q, .1, 1.)), (.2, .5, rec(G, 4.4, 7.05, .45, .1, .6)))), 2.4, .3)
        # the two giants: breath, effort, feet, and the fist
        for k, (a, b, p, u) in enumerate(((.2, 1.1, .42, .5), (4.4, 7.05, .5, .42), (1.75, 2.7, .38, .55))): o['growl%d' % (k+1)] = verb(np.tanh(1.3*mix(3.4, (0, 1, rec(G, a, b, p, .08, .3)), (.1, .55, rec('monster-roar', 1.2, 2.8, u, .3, .5)))), 1.6, .25)
        for k, (n, a, b, p) in enumerate((('monster-roar', .1, 1.7, .82), ('dragon-roar-2', .1, 1.9, .9))): o['heave%d' % (k+1)] = verb(np.tanh(1.6*mix(2.1, (0, 1, rec(n, a, b, p, .02, .5)), (0, .4, rec(G, 4.4, 5.6, .5, .05, .3)))), 1.5, .25)
        for k in range(3): a = t(.8); o['stomp%d' % (k+1)] = verb(mix(1.1, (0, 1, np.sin(2*np.pi*np.cumsum(34+(46-5*k)*np.exp(-a*16))/R)*np.exp(-a*7.5)), (0, .9, lp(rng.standard_normal(len(a)), 26)*4*np.exp(-a*20)), (.03, .16, lp(rng.standard_normal(len(a)), 3)*np.exp(-a*11)*(rng.random(len(a)) > .6))), 1.1, .22)
        a = t(1.6); o['slam'] = verb(np.tanh(1.8*mix(2.2, (0, 1, np.sin(2*np.pi*np.cumsum(29+60*np.exp(-a*13))/R)*np.exp(-a*3.4)), (0, 1, lp(rng.standard_normal(len(a)), 14)*3*np.exp(-a*11)), (0, .4, rec('clank-car', pitch=.6)), (0, .5, bang(0)/1.6))), 1.8, .28)
        o['alarm'] = verb(rec('type-01', 0, 6, .9, .01, .3), 3, .35)
        o['siren'] = loop(verb(rec('air-raid', .35, 13.6, .94, .1, .4), 2, .3)[:int(13.8*R)], 6000)
        o['powerup'] = verb(fade(mix(9, (0, .7, bang(2)/1.6), (0, 1, rec('turbine', 0, 9.5, 1.06)), (0, .35, rec('turbine', 0, 9., .53))), .02, 2.5), 2, .2)
        o['turbine'] = loop(mix(8.4, (0, 1, rec('turbine', 8.5, 17.5, 1., .001, .001)), (0, .4, rec('turbine', 9, 16., .55, .001, .001))), 22000)
        o['powerdown'] = verb(fade(mix(6, (0, .8, bang(0)/1.6), (0, 1, rec('power-down', 0, 4.1, .72, .01, 1.6))), .01, .5), 2.6, .4)
        r = mix(12, (0, 1, rec('rattley', 2, 14.4, 1., .001, .001)), (0, .5, rec('rattley', 14, 22, .62, .001, .001))); a = t(12); o['tram'] = loop(r+np.sin(2*np.pi*31*a)*.35+lp(rng.standard_normal(len(a)), 90)*2.5, 22000)
        o['brakes'] = verb(rec('squeaking-tram', 7.4, 14.4, .95, 1.5, 1.8), 1.5, .2)
        o['vent'] = loop(mix(11, (0, 1, rec('air-vent', 3, 14.2, 1., .001, .001)), (0, .8, rec('air-vent', 20, 28, .7, .001, .001)))+np.sin(2*np.pi*47*t(11))*.15, 22000)
        return o
    LOUD = dict(aim=.6, whizz1=.6, whizz2=.6, leashup=.6, eyeon=.4, eyeoff=.4, paper=.4, come=.3, ping=.4, static1=.4, static2=.4, static3=.4, sonar=.45, moans=.55, turbine=.6, tram=.7, vent=.55, under=.7, regin=.5, regout=.75, heart=.8, siren=.75, alarm=.7, brakes=.7)       # the rest .85
    def under():        # the weight of the water: pressure, a slow swell, rock and steel far away. The diver's breath is on its own, see DFB_Under.c
        g = np.random.default_rng(11); a = t(17); n = g.standard_normal(len(a)); swell = .7+.3*np.sin(2*np.pi*a/8.5)
        x = lp(lp(n, 260), 120)*9*swell+np.sin(2*np.pi*38*a)*.16+np.sin(2*np.pi*57.3*a+np.sin(2*np.pi*a*.11))*.09+lp(g.standard_normal(len(a)), 45)*.5*(1.3-swell)
        for at, f0, d in ((3.2, 74, 2.6), (10.4, 58, 3.4)):      # something big gives way
            i = int(at*R); q = t(d); y = np.sin(2*np.pi*np.cumsum(f0*(1+.18*np.sin(2*np.pi*.7*q)+.05*np.sin(2*np.pi*5*q)))/R)*np.sin(np.pi*q/d)**2*.35; x[i:i+len(y)] += y+lp(y, 60)
        return loop(lp(x, 10), 44100)
    def regin():        # a valve opens, air under pressure
        g = np.random.default_rng(21); a = t(1.5); n = g.standard_normal(len(a)); e = np.minimum(1, a/.08)*np.clip((1.5-a)/.35, 0, 1)
        x = (lp(n, 5)-lp(n, 34))*(1+.25*np.sin(2*np.pi*31*a))*e+.35*np.sin(2*np.pi*410*a+3*np.sin(2*np.pi*23*a))*e*.25; k = click()[:int(.08*R)]; x[:len(k)] += k*.5; return x
    def regout():       # out through the mask, and up past the ears
        g = np.random.default_rng(22); a = t(2.3); x = lp(g.standard_normal(len(a)), 26)*np.sin(np.pi*np.minimum(1, a/1.9))**.7*2.2*(1+.5*np.sin(2*np.pi*(13+5*np.sin(a*3))*a))
        for _ in range(95):
            i = int(g.random()**.8*1.95*R); q = t(.04+.1*g.random()); f0 = 120+430*g.random()**2; y = np.sin(2*np.pi*np.cumsum(f0*(1+q*7))/R)*np.exp(-q*30)*(.25+.55*g.random()); y = y[:len(x)-i]; x[i:i+len(y)] += y
        return fade(lp(x, 5), .05, .5)
    def heart():
        x = np.zeros(int(.7*R)); q = t(.24)
        for at, g, f in ((.01, 1, 52), (.24, .7, 62)): i = int(at*R); y = np.sin(2*np.pi*np.cumsum(f*(1+.8*np.exp(-q*40)))/R)*np.exp(-q*17)*np.minimum(1, q/.006)*g; x[i:i+len(y)] += y
        return x
    def splash():
        g = np.random.default_rng(12); a = t(1.8); n = g.standard_normal(len(a)); x = lp(n, 8)*np.exp(-a*5)*2.5+lp(n, 60)*np.exp(-a*3)*4
        for _ in range(60): i = int((.15+g.random()*1.4)*R); q = t(.05); y = np.sin(2*np.pi*np.cumsum((250+700*g.random())*(1+q*8))/R)*np.exp(-q*50)*.35; y = y[:len(x)-i]; x[i:i+len(y)] += y
        return fade(x, .005, .4)
    def ping(): a = t(.45); return np.sin(2*np.pi*1180*a)*np.exp(-a*16)+.6*np.where(a > .09, np.sin(2*np.pi*1770*(a-.09))*np.exp(-np.maximum(0, a-.09)*14), 0)
    def sonar(): a = t(1.6); return verb(np.sin(2*np.pi*np.cumsum(620+500*np.exp(-a*9))/R)*np.exp(-a*5)*np.minimum(1, a/.004), 2.2, .5)
    S = {'ping': ping(), 'sonar': sonar(), 'chime': chime(), 'under': under(), 'regin': regin(), 'regout': regout(), 'heart': heart(), 'splash': splash(), 'crash': impact(), 'finale': finale(), 'geiger1': geiger(4), 'geiger2': geiger(24), 'bell': bell(), 'hum': hum(), 'buzz': buzz(), 'switch': click(), 'ok': ok(), 'drone': drone()}
    raw_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'audio', 'raw')
    if only in ('static', 'shriek', 'come', 'found'): S.update(voices(raw_dir) if os.path.isdir(raw_dir) else {})       # quick: none of the big mixes
    elif os.path.isdir(raw_dir): S.update(mixes(raw_dir)); S.update(voices(raw_dir))
    else: print('no tools/audio/raw: the sounds mixed from recordings stay as they are')
    rb = np.random.default_rng(11)
    def rattle():       # dry bones knocking together
        x = np.zeros(int(R*.75)); at = .02
        while at < .55:
            a = t(.05); f = rb.uniform(700, 2300); q = (np.sin(2*np.pi*f*a)+.6*np.sin(2*np.pi*f*2.63*a)+.4*rb.standard_normal(len(a)))*np.exp(-a*rb.uniform(90, 200))*rb.uniform(.3, 1); i = int(at*R); x[i:i+len(q)] += q; at += rb.exponential(.045)+.012
        return verb(x, .9, .18)
    def chitter():      # wet clicks, faster and faster, and a breath under them
        x = np.zeros(int(R*1.3)); at = .05; gap = rb.uniform(.07, .1)
        while at < 1.05:
            a = t(.02); q = np.sin(2*np.pi*(rb.uniform(1500, 2100)*a-9000*a*a))*np.exp(-a*260)*(.4+.6*np.sin(np.pi*at/1.1)); i = int(at*R); x[i:i+len(q)] += q; at += gap; gap = max(.02, gap*.93)
        a = np.arange(len(x))/R; return verb(x+lp(rb.standard_normal(len(x)), 14)*.25*np.sin(np.pi*a/1.3)**2, 1.1, .25)
    for k in (1, 2, 3): S['rattle%d' % k] = rattle(); S['chitter%d' % k] = chitter()
    rs = np.random.default_rng(23)
    def static():       # a radio that finds no station
        a = t(.55); n = rs.standard_normal(len(a)); gate = lp((rs.random(len(a)//900+1) > .45).repeat(900)[:len(a)].astype(float), 60)
        return fade((n-lp(n, 9))*gate*.8+np.sin(2*np.pi*rs.uniform(900, 1700)*a)*gate*.18, .01, .2)
    for k in (1, 2, 3): S['static%d' % k] = static()
    rd = np.random.default_rng(31)
    def rifle():        # a shot in a concrete room
        a = t(.5); n = rd.standard_normal(len(a)); x = n*np.exp(-a*75)*1.6+lp(n, 9)*np.exp(-a*28)*2.4+np.sin(2*np.pi*np.cumsum(70+190*np.exp(-a*40))/R)*np.exp(-a*20)*1.5; return fade(verb(np.tanh(2.2*x), 1.7, .3), .0005, .5)
    for k in (1, 2, 3): S['rifle%d' % k] = rifle()
    def aim():          # the bolt, and the sling against the stock: somebody takes aim
        x = np.zeros(int(.7*R))
        for at, f, g in ((.0, 2300, .7), (.07, 1500, 1), (.3, 1900, .8), (.36, 1100, 1)): q = t(.09); i = int(at*R); x[i:i+len(q)] += (np.sin(2*np.pi*f*q)*.5+rd.standard_normal(len(q)))*np.exp(-q*70)*g
        return verb(x, .9, .2)
    def whizz(): a = t(.3); n = rd.standard_normal(len(a)); return fade((n-lp(n, 6))*np.exp(-((a-.05)/.02)**2)+np.sin(2*np.pi*np.cumsum(3200-6000*a)/R)*np.exp(-a*16)*.35, .001, .1)
    def hitbody(): a = t(.3); return np.tanh(3*(lp(rd.standard_normal(len(a)), 30)*5*np.exp(-a*32)+np.sin(2*np.pi*78*a)*np.exp(-a*26)))
    def leashup():      # coils take charge, 1.6 s like DFB_Colonel.LEASH_WARN
        a = t(1.7); u = a/1.6; return fade(np.sin(2*np.pi*np.cumsum(180+1500*u**2.2)/R)*(.2+.8*u)*(1+.5*np.sin(2*np.pi*(9+34*u)*a))+np.sin(2*np.pi*50*a)*.5*np.sign(np.sin(2*np.pi*100*a)), .05, .06)
    def leash():        # a crack, and a chord bending down that stays in the head
        a = t(2.2); f = 1+.55*np.exp(-a*3.2); x = sum(np.sin(2*np.pi*np.cumsum(b*f)/R+np.sin(2*np.pi*31*a)*1.4)*g for b, g in ((98, 1), (147, .7), (233, .5), (466, .25)))*np.exp(-a*1.7); k = rd.standard_normal(len(a))*np.exp(-a*60)*1.6; return verb(np.tanh(1.6*(x+k)), 2.4, .35)
    def eye(up): a = t(.8); f = np.cumsum(300+(520 if up else -190)*np.minimum(1, a/.5))/R; return verb(np.sin(2*np.pi*f)*np.exp(-a*4)*np.minimum(1, a/.03)+lp(rd.standard_normal(len(a)), 40)*np.exp(-a*7), 1, .3)
    def paper(): a = t(.5); n = rd.standard_normal(len(a)); return fade((n-lp(n, 12))*lp((rd.random(len(a)//400+1) > .5).repeat(400)[:len(a)].astype(float), 500)*np.exp(-a*5), .02, .15)
    S.update(aim=aim(), whizz1=whizz(), whizz2=whizz(), hitbody=hitbody(), leashup=leashup(), leash=leash(), eyeon=eye(1), eyeoff=eye(0), paper=paper())
    if only: S = {k: x for k, x in S.items() if k.startswith(only)}
    for k, x in S.items():
        x = np.asarray(x, float); x = x/np.abs(x).max()*LOUD.get(k, .85)
        w = os.path.join(SND, k+'.wav')
        with wave.open(w, 'wb') as f: f.setnchannels(1); f.setsampwidth(2); f.setframerate(R); f.writeframes((x*32767).astype('<i2').tobytes())
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', w, '-map_metadata', '-1', '-fflags', '+bitexact', '-c:a', 'libvorbis', '-q:a', '4', os.path.join(SND, 'dfb_%s.ogg' % k)], check=True); os.remove(w)
    return list(S)


