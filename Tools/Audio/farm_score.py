"""감자밭을 지켜라 전용 악보와 합성기. Python 3과 NumPy로 PCM WAV를 만든다."""
from pathlib import Path
import sys
import wave
import numpy as np

out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "Saved/Codex/HarvestRun/Audio"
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
# 연쇄 번개는 짧은 전기 잡음과 벨을, 튀김 한 컵은 경쾌한 세 음을 겹친다.
save("Zap",note(1820,.24,"bass",180)+.65*note(415,.24,"brush")+.32*note(1670,.24,"bell",820),.69)
corn=np.zeros(round(.34*sr))
for i,hz in enumerate((620,780,990)):
    a=round(.043*i*sr)
    b=note(hz,.21,"pluck",hz*.46)
    corn[a:a+len(b)]+=b
save("Corn",corn,.72)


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


# 짧은 발사 소리끼리도 공격의 모양을 구별할 수 있게 음색과 타점을 다르게 겹친다.
gestures = {
    'Masher': [('pipe',234,113,.32,0),('wood',415,202,.16,.03),('brush',80,80,.19,.11)],
    'Gratin': [('bump',88,31,.43,0),('brush',92,92,.68,.1),('bell',710,405,.26,.08)],
    'Tornado': [('pipe',280,970,.43,0),('brush',230,400,.4,.02),('pipe',428,163,.25,.18)],
    'Skewer': [('wood',1220,295,.12,0),('brush',250,160,.31,.01),('wood',560,84,.14,.05)],
    'Tater': [('pluck',695,315,.14,0),('wood',592,1360,.16,.11)],
    'Crisp': [('brush',80,110,.11,0),('wood',1430,340,.1,.035)],
    'Roast': [('bass',175,76,.28,0),('brush',450,225,.55,.09),('bump',65,41,.2,.17)],
    'Moon': [('bell',614,285,.46,0),('pipe',1200,166,.34,.05),('brush',366,170,.33,0)],
    'Petal': [('bell',785,1185,.35,0),('pluck',1047,1397,.24,.05)],
    'Bloom': [('wood',540,127,.23,0),('bump',112,57,.32,.07),('bell',1094,1590,.37,.13)],
    'Cactus': [('wood',249,721,.18,0),('brush',123,161,.12,.035),('wood',478,210,.22,.066)],
    'Honey': [('pipe',317,254,.35,0),('pluck',167,462,.22,.03),('wood',930,1080,.17,.18)],
    'Chime': [('bell',598,598,.77,0),('bell',898,892,.68,.041),('pipe',1200,1184,.42,.084)],
    'Pepper': [('brush',80,70,.39,0),('bump',168,85,.19,.09),('wood',876,265,.17,.14)],
    'Drum': [('bump',133,80,.21,0),('bass',195,96,.24,.048),('bump',180,64,.17,.21)],
    'Lantern': [('pipe',530,1280,.33,0),('bell',1396,698,.61,.028),('pluck',280,760,.35,.19)],
    'Clover': [('wood',524,660,.26,0),('bell',1048,1048,.32,.12)],
    'Soup': [('bump',157,76,.35,0),('pipe',274,589,.29,.07),('wood',487,164,.28,.27)],
    'Drop': [('bell',936,1324,.31,0),('wood',1650,1760,.25,.042)],
    'Slam': [('bump',69,48,.58,0),('bass',134,40,.49,.02),('brush',143,89,.34,.04)],
    'Alert': [('pipe',416,622,.35,0),('pipe',466,698,.33,.19)],
    # 등장 소리는 역할마다 다른 길이와 음정을 쓴다. 보스의 선율은 일반 등장음보다 길다.
    'Quickstep': [('wood',415,688,.14,0),('wood',523,944,.17,.09),('pipe',626,277,.22,.19)],
    'IronBoots': [('bump',64,47,.42,0),('bass',122,41,.5,.02),('bump',72,42,.32,.30)],
    'Shell': [('bell',298,219,.41,0),('wood',605,194,.16,.13),('bell',292,286,.39,.20)],
    'Milk': [('bell',822,889,.33,.0),('pipe',659,698,.33,.09),('bell',984,1070,.35,.17)],
    'Slide': [('brush',197,966,.48,0),('pipe',863,203,.35,.035),('pluck',412,220,.2,.31)],
    'Spore': [('pipe',142,288,.38,0),('wood',260,105,.18,.13),('wood',406,160,.23,.29)],
    'Flute': [('pipe',592,588,.22,.0),('pipe',777,784,.21,.13),('pipe',694,653,.42,.27)],
    'Brute': [('bump',91,32,.47,0),('wood',132,67,.36,.09),('bump',57,38,.45,.22)],
    'Hex': [('bell',526,178,.47,0),('pipe',420,125,.36,.05),('bell',400,636,.44,.27)],
    'Chef': [('bump',114,62,.31,0),('bell',441,352,.43,.12),('bell',660,532,.47,.32),('bass',111,56,.68,.42)],
    'Sage': [('pipe',491,390,.49,.0),('pipe',693,584,.43,.19),('bell',1015,779,.7,.38),('pipe',264,138,.82,.4)],
    'King': [('bass',220,145,.76,.0),('bump',78,52,.68,.02),('wood',157,152,.3,.28),('bass',159,58,1.04,.33)],
    'Thorns': [('brush',120,220,.31,0),('bump',106,77,.43,.12),('wood',74,171,.38,.04),('wood',113,66,.47,.25)],
    'Awaken': [('bass',116,58,1.08,0),('brush',103,184,.86,.05),('wood',74,258,.6,.4),('bass',62,39,1.35,.85)]
}
for name, voices in gestures.items():
    length = max(start+duration for _,_,_,duration,start in voices)
    clip = np.zeros(round(sr*(length+.03)))
    for tone,low,high,duration,start in voices:
        samples = note(low,duration,tone,high)
        a = round(sr*start)
        clip[a:a+len(samples)] += samples * (.59 if tone == 'brush' else .8)
    save(name,clip,.69)

for name,line in [('Select',[76,79,88]),('Gifts',[72,76,79,84,91]),
                   ('Fanfare',[60,64,67,72,72,76,79,84,88,91,96])]:
    clip = np.zeros(sr*3)
    for i,key in enumerate(line):
        t = round(.115*i*sr)
        data = note(440*2**((key-69)/12), .65, 'bell' if i%2 else 'pluck')
        clip[t:t+len(data)] += data
    save(name,clip[:t+len(data)],.68)

print("AUDIO_OK",len(list(out.glob("S_*.wav"))))
