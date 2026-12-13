"""감자밭을 지켜라 전용 악보와 합성기. Python 3과 NumPy로 PCM WAV를 만든다."""
from pathlib import Path
import wave
import numpy as np

out = Path(__file__).resolve().parents[2] / "Saved/Codex/HarvestRun/Audio"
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
# 이름, 음색, 시작·끝 주파수, 길이. 겹치는 짧은 소리는 한 파일로 내보낸다.
for name,voice,start,end,length in [
    ("Step","bump",83,55,.124),("Dig","brush",150,50,.32),("Harvest","wood",330,900,.28),
    ("Click","wood",630,850,.16),("Open","pluck",380,720,.24),("Close","wood",535,294,.20),
    ("Place","bump",104,60,.35),("Invalid","bass",211,83,.24),("Sling","pluck",640,165,.19),
    ("Pop","bump",85,60,.40),("Seed","wood",450,192,.175),("Frost","bell",1340,700,.32),
    ("Impact","wood",211,78,.20),("Hurt","bass",196,54,.34),("Wilt","brush",120,60,.48),
    ("Burst","bump",143,76,.45),("Growl","bass",95,48,.59),("Tick","bell",988,960,.20)]:
    y = note(start,length,voice,end)
    if name in ("Wilt","Dig","Burst","Hurt","Place","Pop"):
        y += .67*note(128,length,"wood",90)+.24*note(110,length,"brush")
    if name in ("Harvest","Frost","Seed","Sling"):
        y += .24*note(start*1.5,length,"bell",end*1.5)
    save(name,y,.77)
for name, melody, gap, voice in [
    ("Buy",[72,79,84],.072,"bell"),("Upgrade",[72,76,79,84,88],.075,"bell"),
    ("Ready",[67,72,76,79],.117,"pluck"),("Wave",[52,55,59,64],.11,"wood"),
    ("Boss",[45,45,40,33],.215,"bass"),("Lost",[76,72,69,67,60],.27,"pipe"),
    ("Start",[60,67,72,76,79,84],.09,"pluck"),("Coin",[86,91],.051,"bell")]:
    y=np.zeros(round(sr*(len(melody)*gap+.68)))
    for i,key in enumerate(melody):
        a=round(i*gap*sr)
        b=note(440*2**((key-69)/12),.66,voice)
        y[a:a+len(b)]+=b
    save(name,y,.72)
# 연쇄 번개는 짧은 전기 잡음과 벨을, 요술봉은 옥수수가 터지는 세 음을 겹친다.
save("Zap",note(1820,.24,"bass",180)+.65*note(415,.24,"brush")+.32*note(1670,.24,"bell",820),.69)
corn=np.zeros(round(.34*sr))
for i,hz in enumerate((620,780,990)):
    a=round(.043*i*sr)
    b=note(hz,.21,"pluck",hz*.46)
    corn[a:a+len(b)]+=b
save("Corn",corn,.72)
print("AUDIO_OK",len(list(out.glob("S_*.wav"))))
