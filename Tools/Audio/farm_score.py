"""감자밭을 지켜라 전용 악보와 합성기. Python 3과 NumPy로 PCM WAV를 만든다."""
from pathlib import Path
import sys
import wave
import numpy as np

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "Saved/Audio/Score"
out.mkdir(exist_ok=True, parents=True)
sr = 32000
rng = np.random.default_rng(71)
tau = np.pi * 2


def note(hz, duration, voice="pluck", end=None):
    t = np.arange(round(sr * duration)) / sr
    p = tau * (hz * t + ((end or hz) - hz) * t ** 2 / (2 * duration))
    hit = np.sin(p)
    env = np.minimum(1, t / .006) * np.clip((duration - t) / .042, 0, 1)
    if voice == "wood":
        hit = np.sin(p + 1.55 * np.exp(-36*t)*np.sin(p*3.02)) + .3*np.sin(2*p)
        env *= np.exp(-9*t)
    elif voice == "pipe":
        hit = np.sin(p + .08*np.sin(31*t)) + .22*np.sin(2*p) + .06*np.sin(3*p)
        env *= np.minimum(1, t/.045)*np.exp(-1.9*t)
    elif voice == "bass":
        hit += .33*np.sin(2*p) + .13*np.sin(3*p)
        env *= np.exp(-4*t)
    elif voice == "brush":
        noise = rng.standard_normal(len(t))
        hit = (noise - np.roll(noise, 1)) * .34
        env *= np.exp(-4*t/duration)
    elif voice == "bump":
        hit = np.sin(tau*hz*t + 11*(1-np.exp(-42*t))) + .2*rng.standard_normal(len(t))
        env *= np.exp(-6*t/duration)
    elif voice == "bell":
        hit += .36*np.sin(2.01*p) + .18*np.sin(4.06*p)
        env *= np.exp(-5*t)
    else:
        hit += np.exp(-7*t)*(.48*np.sin(p*2)+.27*np.sin(p*3)+.14*np.sin(p*4))
        env *= np.exp(-5*t)
    return hit * env


def save(name, data, peak):
    data = np.tanh(data)
    data *= peak / max(.001, np.max(np.abs(data)))
    with wave.open(str(out / ("S_" + name + ".wav")), "wb") as wav:
        wav.setparams((1 if data.ndim == 1 else 2, 2, sr, 0, 'NONE', ''))
        wav.writeframes(np.round(data * 32765).astype("<i2").tobytes())


def score(name, bpm, battle):
    beat = 60 / bpm
    n = round(beat * sr * 64)
    mix = np.zeros((n, 2))
    def play(at, pitch, dur, voice, vol, pan=0):
        if pitch is None:
            return
        sound = vol * note(440 * 2 ** ((pitch-69)/12), beat*dur, voice)
        idx = (round(sr*at*beat) + np.arange(len(sound))) % n
        mix[idx] += sound[:, None]*np.sqrt([1-pan, 1+pan])
    chords = [(48,52,55,62),(43,50,55,59),(45,52,55,60),(41,48,52,57),
              (50,53,57,60),(43,50,53,59),(48,52,55,60),(43,50,55,57)]
    if battle:
        chords = [chords[i] for i in (2,3,0,1,2,4,3,1)]
    # 8분음표 단위로 쉼표와 엇박을 둔다.
    tune = [
        [76,79,81,79,76,72],[74,71,67,71,74],[72,76,79,81,84,81],[79,76,72,69],
        [74,77,81,84,81,77],[79,74,71,74,79],[76,72,67,72,76,79],[74,71,67,71],
        [84,83,81,79,76,72],[79,74,76,74,71],[76,81,84,83,81,79],[77,76,72,69],
        [74,77,81,77,74,72],[71,74,79,81,83],[84,79,76,72],[71,74,67,71]]
    for bar in range(16):
        root, third, fifth, top = chords[bar%8]
        base = bar*4
        for i in range(4):
            at = base+i
            play(at, (root-12 if i==0 else fifth-12) if i%2==0 else None, 1.4, "bass", .42)
            for k, pitch in enumerate([third,fifth,top]):
                play(at+.5+k*.032, pitch+12, .55, "pluck", .098, -.38)
            play(at+.5, 66, .23, "brush", .085 if battle else .048, .51)
            if battle or i%2 == 0:
                play(at, 35, .6, "bump", .27 if battle else .14)
            if i%2:
                play(at, 52, .31, "wood", .17, .45)
            if battle:
                play(at+.25, [root,third,fifth,third][i], .48,"bass", .19, .2)
                play(at+.75, 55, .3, "brush", .098, -.55)
        line = tune[bar] if not battle else [top+12,fifth+12,third+12,top+12,third+12,fifth+12]
        times = {4:[0,1,1.5,2.5],5:[0,.5,1.5,2,3],6:[0,.5,1,1.5,2.5,3]}[len(line)]
        for j,(at,pitch) in enumerate(zip(times,line)):
            dur = (times+[4])[j+1]-at
            play(base+at,pitch,dur+.09, "wood" if battle or bar%8<4 else "pipe",.31,.15)
            if j == 0 or (bar%4 == 3 and j==3):
                play(base+at,pitch+12,1.12,"bell",.082,-.12)
    mix += .122*np.roll(mix[:,::-1],int(.31*beat*sr),axis=0)+.067*np.roll(mix,int(.56*beat*sr),axis=0)
    save(name,mix,.75)


score("Orchard",100,False)
score("Dash",128,True)
score("Royal",148,True)

# 단계와 결과에 쓰는 짧은 선율. 동작별 효과음은 farm_foley.py에서 만든다.
for name, melody, gap, voice in [
    ("Ready",[67,72,76,79],.117,"pluck"),("Wave",[52,55,59,64],.11,"wood"),
    ("Boss",[45,45,40,33],.215,"bass"),("Lost",[76,72,69,67,60],.27,"pipe"),
    ("Start",[60,67,72,76,79,84],.09,"pluck")]:
    y=np.zeros(round(sr*(len(melody)*gap+.68)))
    for i,key in enumerate(melody):
        a=round(i*gap*sr)
        b=note(440*2**((key-69)/12),.66,voice)
        y[a:a+len(b)]+=b
    save(name,y,.72)

# 효과음 합성기를 분리하기 전과 같은 최종전 타악기 파형을 재현한다.
rng.standard_normal(150_528)

# 덩굴 대왕은 6/8박자 단조, 엔딩은 3/4박자 장조로 악기와 가락을 바꾼다.
def finale(roots):
    beat = 60 / (174 if roots else 93)
    steps = 6 if roots else 3
    bars = 16
    n = round(beat * steps * bars * sr)
    mix = np.zeros((n,2))
    def play(at, key, dur, tone, strength, pan=0):
        clip = note(440*2**((key-69)/12), beat*dur, tone)
        loc = (round(at*beat*sr) + np.arange(len(clip))) % n
        mix[loc] += (clip*strength)[:,None]*np.sqrt([1-pan,1+pan])
    bass = [45,45,41,43,45,41,38,40,45,48,41,43,38,41,40,40] if roots else [
        48,43,45,41,50,43,48,43,48,52,41,48,50,43,48,48]
    melody = [[69,72,76],[69,71,72],[77,76,72],[71,74,67],
              [76,72,69],[77,76,72],[74,69,65],[68,71,76],
              [81,76,72],[79,76,72],[77,81,84],[83,79,74],
              [77,74,69],[72,69,65],[68,71,74],[80,76,71]] if roots else [
              [72,76,79],[83,79,74],[81,76,72],[77,76,72],
              [74,77,81],[79,74,71],[72,76,79],[83,79,74],
              [84,79,76],[83,79,76],[81,77,72],[79,76,72],
              [74,77,81],[83,81,79],[84,79,76],[72,76,79]]
    for bar,k in enumerate(bass):
        t=bar*steps
        play(t,k-12,steps*.76,'bass',.45)
        if roots:
            for j in [0,1,2,3,4,5]:
                play(t+j,k+(0,12,7,0,7,12)[j],.8,'wood',.25,-.36)
                if j in (0,3):play(t+j,35,.7,'bump',.36)
                if j in (2,5):play(t+j,48,.6,'brush',.14,.5)
        else:
            for j in (1,2):
                play(t+j,k+7,.82,'pluck',.18,-.45)
                play(t+j+.06,k+12,.89,'pluck',.17,-.26)
        for j,q in enumerate(melody[bar]):
            moment=t+([0,2.5,4] if roots else [0,1.5,2])[j]
            play(moment,q,1.8 if roots else 1.16,'wood' if roots else 'pipe',.34,.22)
            if j==0:play(moment,q+12,1.85,'bell',.105,-.25)
            if j==1 and roots:play(moment+.5,q-12,1.42,'bass',.3)
    mix+=.14*np.roll(mix[:,::-1],round(sr*.65*beat),axis=0)
    save('Roots' if roots else 'Victory',mix,.78)


finale(True)
finale(False)


for name,line in [('Gifts',[72,76,79,84,91]),
                   ('Fanfare',[60,64,67,72,72,76,79,84,88,91,96])]:
    clip = np.zeros(sr*3)
    for i,key in enumerate(line):
        t = round(.115*i*sr)
        data = note(440*2**((key-69)/12), .65, 'bell' if i%2 else 'pluck')
        clip[t:t+len(data)] += data
    save(name,clip[:t+len(data)],.68)

print("AUDIO_OK",len(list(out.glob("S_*.wav"))))
