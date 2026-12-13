"""감자밭 효과음 편집. Python 3, numpy, scipy, soundfile. 출처는 docs/farm-audio.md에 기록한다."""
import json
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfilt, resample_poly

SR = 32000
SOURCE = Path(__file__).parent / "Samples"
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[2] / "Saved/Audio/Foley"
OUT.mkdir(exist_ok=True, parents=True)
TAU = 2 * np.pi
EFFECTS = set()


def trim(x, duration):
    x = x[:round(duration * SR)].copy()
    x *= np.minimum(1, np.arange(len(x)) / (SR * .0015))
    x *= np.minimum(1, np.arange(len(x))[::-1] / (SR * .028))
    return x / max(np.abs(x).max(), 1e-6)


def sample(name, rate=1, length=.32, top=7900, start=0):
    """녹음의 앞 무음을 제거하고 필요한 동작만 골라 속도와 대역을 맞춘다."""
    raw, hz = sf.read(SOURCE / (name + ".ogg"), always_2d=True)
    count = round(hz * rate)
    raw = raw[round(start * hz):].mean(axis=1)
    raw = raw[max(0, np.flatnonzero(abs(raw) > .055 * max(abs(raw)))[0] - int(hz * .004)):]
    x = resample_poly(raw, SR, count)
    x = sosfilt(butter(2, [55, top], fs=SR, btype="band", output="sos"), x)
    return trim(x, length)


def mallet(hz, length=.21, bright=.2):
    """나무 건반처럼 짧게 울리는 음. 긴 경보와 획득음의 음 높이를 구별한다."""
    t = np.arange(round(length * SR)) / SR
    phase = TAU * hz * t
    v = np.sin(phase) + bright * np.sin(2.01 * phase) * np.exp(-30 * t)
    v += .13 * np.sin(3.93 * phase) * np.exp(-60 * t)
    return trim(v * np.exp(-4.7 * t / length), length)


def thud(hz, length=.17):
    t = np.arange(round(length * SR)) / SR
    phase = TAU * hz * (t + .018 * (1 - np.exp(-92 * t)))
    return trim((np.sin(phase) + .26 * np.sin(2 * phase)) * np.exp(-5.8 * t / length), length)


def layer(sound, gain=1., delay=0):
    return np.pad(sound * gain, (round(delay * SR), 0))


def mix(*sounds):
    x = np.zeros(max(map(len, sounds)))
    for sound in sounds:
        x[:len(sound)] += sound
    return x


def cue(name, peak, *sounds):
    # 서로 다른 녹음의 큰 순간 피크를 완만하게 누르고 짧은 꼬리를 남긴다.
    x = np.tanh(mix(*sounds) * 1.15)
    x *= peak / max(.001, abs(x).max())
    EFFECTS.add(name)
    sf.write(OUT / f"S_{name}.wav", x, SR, subtype="PCM_16")


def notes(hz, step=.057, duration=.21):
    return mix(*(layer(mallet(f, duration), .74**i, step*i) for i, f in enumerate(hz)))


# 발이 땅에 닿는 순간, 잎이 밀리는 순간, 호미가 박히고 흙이 흘러내리는 순간을 분리한다.
for i, (foot, leaf, rate) in enumerate([("00", "01", .97), ("05", "02", 1.02),
                                        ("03", "02", .95), ("01", "01", 1.04)]):
    cue(["Step", "StepB", "StepC", "StepD"][i], .71,
        sample("footstep" + foot, rate, .145, 3700),
        layer(sample("leaves" + leaf, rate * 1.25, .123, 4600), .23, .015),
        layer(sample("gravel", 1.2, .120, 3400, i * .079), .19, .042))

cue("Rustle", .66, sample("leaves01", .97, .24, 6500),
    layer(sample("bookFlip1", .94, .19, 4400), .45, .057))
for i, (name, rate, offset, leaf) in enumerate([("Dig", .83, .02, "01"), ("DigB", .97, .1, "02"),
                                               ("DigC", .76, .18, "02"), ("DigD", .92, .035, "01")]):
    cue(name, .81, layer(sample("shovel", rate, .205, 5200), .80, .014),
        layer(sample("mud02", rate, .18, 2700), .76),
        layer(sample("gravel", rate * .92, .31, 4600, offset), .77, .055),
        layer(sample("leaves" + leaf, rate, .165, 5200, .035), .24, .098),
        layer(thud(128 + i * 5, .14), .29, .018))
for name, pop, leaf in [("Harvest", "pop2", "02"), ("HarvestB", "pop1", "01")]:
    cue(name, .75, layer(sample("leaves" + leaf, 1.25, .175, 6200), .47),
        layer(sample(pop, 1.09, .275, 7200), 1., .047),
        layer(sample("gravel", 1.42, .188, 4800, .18), .27, .086),
        layer(mallet(659, .16), .18, .12))
cue("Coin", .58, layer(sample("pop1", 1.72, .116), .41),
    layer(mallet(784, .166), .8, .01), layer(mallet(1175, .13), .32, .029))
cue("Drop", .59, layer(sample("handleCoins2", 1.1, .18), .6), layer(notes([659, 988]), .6, .021))
cue("Tick", .38, sample("click_002", .91, .057, 3900), layer(mallet(590, .075), .36))

# 제작소는 종이와 나무. 버튼보다 비용 지불과 강화 성공 소리가 오래 남는다.
cue("Click", .44, sample("click_003", .86, .064, 4600), layer(mallet(457, .086), .34))
cue("Open", .48, sample("bookOpen", 1.13, .22, 5500), layer(mallet(587), .32, .039))
cue("Close", .42, sample("bookClose", .95, .195, 4900), layer(sample("cloth3", 1.33, .14), .24))
cue("Buy", .56, sample("handleCoins", .92, .38), layer(notes([587, 784, 988], .066), .54, .053))
cue("Upgrade", .56, sample("wood_05", .87, .21), layer(sample("handleCoins2", 1.2), .53, .059),
    layer(notes([659, 784, 988, 1318], .079, .36), .58, .023))
cue("Select", .52, sample("bookFlip3", 1.19, .16), layer(notes([659, 988], .069, .25), .48, .04))
cue("Invalid", .44, notes([285, 207], .079, .13), layer(sample("chop", .88, .18), .44))
cue("Place", .72, sample("wood_03", .81, .34, 3900), layer(thud(87, .26), .54, .01),
    layer(sample("gravel", .9, .35, 5300), .44, .039), layer(sample("wood_05", .79), .36, .13))

# 피격은 짧고 무르게, 밭 파괴와 처치는 여운이 다른 두 소리로 나눈다.
for n, i, speed in [("Hurt", 2, 1.13), ("HurtB", 3, 1.28), ("HurtC", 2, 1.42)]:
    cue(n, .71, sample(f"creature_slime_0{i}", speed, .115, 4100),
        layer(thud(158 * speed, .125), .81), layer(sample("pop3", speed*.67, .09), .42, .013))
for n, i, speed in [("Burst", 1, 1.2), ("BurstB", 4, 1.37)]:
    cue(n, .78, thud(91, .215), layer(sample("pop2", .68, .215), .91),
        layer(sample(f"creature_slime_0{i}", speed, .285, 5400), .88, .017),
        layer(sample("stones_04", speed, .21, 5000), .42, .096),
        layer(sample("pop1", 1.48, .15), .31, .121))
for n, i in [("Impact", "01"), ("ImpactB", "02")]:
    cue(n, .73, sample("chop", .79 if i == "01" else .87, .156, 4800),
        layer(sample("leaves"+i, 1.28, .18), .75, .013), layer(thud(141), .49))
cue("Wilt", .71, layer(sample("item_wood_03", .84), .94),
    layer(sample("leaves01", .81, .38), .78, .023), layer(sample("gravel", .74, .45), .59, .09),
    layer(sample("mud02", .94), .42, .18))
cue("Thorns", .74, sample("item_wood_02", .72), layer(sample("wood_01", .65), .67, .09),
    layer(sample("leaves02", .7, .47), .66, .12), layer(sample("stones_01", 1.09), .44, .24))
cue("Slam", .81, sample("wood_03", .58, .32, 3200), layer(thud(69, .43), .74),
    layer(sample("stones_02", .7, .61), .58, .057), layer(sample("gravel", .87, .44), .39, .14))
cue("Alert", .53, notes([392, 587], .151, .31), layer(sample("metalPot2", .8, .26, 4500), .51, .03))

# 농부 장비. 감자칩과 새총은 연사해도 다음 소리까지 꼬리가 겹치지 않게 한다.
for n, rate in [("Sling", 1.0), ("SlingB", 1.13), ("SlingC", .94)]:
    cue(n, .64, layer(sample("pluck_002", rate * .81, .122, 3500), .37),
        layer(sample("cloth2", rate * 2.3, .149, 5500), .68, .01),
        layer(sample("pop3", rate * 1.22, .14), .81, .022))
cue("Masher", .71, layer(sample("pop2", .77), .74),
    sample("creature_slime_04", 1.2, .259, 4900), layer(thud(140), .5))
cue("Gratin", .78, thud(74, .37), layer(sample("metalPot1", .6, .28, 3150), .59),
    layer(sample("spell_fire_02", 1.05, .51, 5200), .65, .051), layer(sample("pop1", .81), .58, .101))
cue("Tornado", .69, sample("cloth2", .94, .36, 6700), layer(sample("cloth3", 1.21, .38), .72, .119),
    layer(sample("bookFlip1", .77, .4), .68, .21))
cue("Pop", .76, thud(91, .295), layer(sample("pop3", .64), .92, .025),
    layer(sample("cloth3", 1.23, .22), .75, .038))
cue("Corn", .64, *(layer(sample("stones_04", speed, .101, 5400), .8, t)
                   for speed, t in [(1.4, 0), (1.1, .031), (1.7, .064)]),
    layer(sample("pop1", 1.17), .51, .012))
cue("Skewer", .66, sample("wood_05", 1.38, .147), layer(sample("cloth2", 2.11, .182), .89, .014),
    layer(sample("beltHandle1", 1.42, .15), .44))
cue("Tater", .67, sample("pop3", 1.06), layer(sample("pop1", 1.38), .51, .095),
    layer(sample("wood_05", 1.18), .37))
cue("Crisp", .57, sample("stones_03", 1.68, .113, 6100), layer(sample("pop1", 1.55, .112), .62))
cue("Roast", .71, sample("spell_fire_05", 1.27, .36, 5800), layer(thud(96, .19), .83),
    layer(sample("stones_04", 1.38), .46, .077))
cue("Moon", .67, sample("cloth2", 1.54, .265), layer(sample("metal_01", 1.24, .26), .51, .016),
    layer(mallet(880, .22), .29, .019))
cue("Petal", .58, sample("bookFlip3", 1.27, .162), layer(notes([784, 1175], .053), .44),
    layer(sample("leaves01", 1.44, .195), .46, .032))

# 포탑은 같은 시간에 여러 기가 울린다. 금속, 유리, 공기, 씨앗의 질감으로 역할을 구별한다.
cue("Seed", .62, sample("pop1", 1.2), layer(sample("chop", 1.45, .127), .65))
cue("Bloom", .75, sample("pop3", .82), layer(sample("stones_02", 1.76, .217), .79, .043),
    layer(sample("pop1", 1.64), .69, .107), layer(thud(109), .64))
cue("Frost", .64, sample("glass_002", .86), layer(sample("handleCoins2", 1.65, .18), .65),
    layer(notes([1175, 1568], .036, .29), .36, .017))
cue("Zap", .7, sample("stones_04", 1.47, .135), layer(sample("creature_misc_06", 1.71, .18), .76),
    layer(sample("metal_01", 1.52, .19), .43, .042))
cue("Cactus", .69, sample("wood_04", 1.15, .16), layer(sample("leaves02", 2.04, .185), .84, .017),
    layer(sample("stones_03", 1.6, .13), .47, .025))
cue("Honey", .64, sample("pop2", .85), layer(sample("creature_slime_03", .83, .22, 3800), .7),
    layer(sample("pop1", 1.23), .65, .093))
cue("Chime", .65, layer(sample("metalPot2", 1.1, .22), .56),
    layer(mallet(523, .65), .82), layer(mallet(784, .44), .45, .044))
cue("Pepper", .69, sample("spell_fire_01", .96, .38, 5700), layer(thud(142), .64),
    layer(sample("stones_04", 1.6, .15), .6, .064))
cue("Drum", .77, sample("wood_03", .92, .24), layer(thud(118, .31), .95),
    layer(thud(165, .236), .62, .139))
cue("Lantern", .69, sample("glass_005", .76), layer(sample("cloth2", 1.9, .16), .68),
    layer(mallet(988, .275), .45, .027))
cue("Clover", .65, sample("leaves02", 1.12, .24), layer(notes([587, 880], .06), .49, .05))
cue("Soup", .76, sample("metalPot3", .67, .38, 3250), layer(thud(87, .285), .71),
    layer(sample("pop1", .85), .86, .083), layer(sample("pop2", 1.35), .57, .132))

# 같은 구간에 여러 마리가 들어와도 긴 등장음은 보스에게만 남긴다.
cue("Growl", .68, sample("creature_roar_01", 1.66, .43, 4200),
    layer(sample("leaves01", 1.1, .207), .41, .12))
cue("Quickstep", .69, sample("footstep01", 1.22, .147), layer(sample("footstep03", 1.37, .125), .82, .095),
    layer(sample("cloth2", 1.66, .187), .72, .126))
cue("IronBoots", .75, sample("metal_03", .77), layer(thud(87), .92),
    layer(thud(98), .73, .203), layer(sample("wood_03", .67), .74, .20))
cue("Shell", .65, sample("wood_01", .82, .166), layer(sample("metalPot1", .93, .24), .65, .055),
    layer(sample("creature_monster_01", 1.29, .16), .51, .128))
cue("Milk", .53, sample("glass_003", 1.13, .176), layer(notes([523, 659], .101, .243), .59),
    layer(sample("pop2", 1.67, .18), .55, .062))
cue("Slide", .68, sample("cloth3", 1.05, .32), layer(sample("gravel", 1.1, .23), .58, .08))
cue("Spore", .69, sample("leaves02", 1.13, .198), layer(sample("pop3", 1.68), .79, .053),
    layer(sample("pop2", 1.21), .51, .14))
cue("Flute", .45, notes([587, 784, 698], .11, .36), layer(sample("cloth2", .92, .3, 3400), .18))
cue("Brute", .78, sample("creature_roar_02", 1.25, .52), layer(thud(78, .36), .74, .12),
    layer(sample("wood_03", .62), .54, .18))
cue("Hex", .67, sample("creature_monster_04", 1.8, .427), layer(notes([587, 415, 294], .085), .39))
cue("Chef", .77, sample("metalPot2", .91, .32), layer(sample("metalPot3", 1.1), .8, .227),
    layer(sample("creature_roar_01", 1.13, .77), .89, .305), layer(thud(91, .34), .75, .32))
cue("Sage", .68, sample("creature_monster_03", .84, 1.32), layer(notes([440, 659, 880], .149, .61), .53, .12),
    layer(sample("glass_002", .75), .41, .457))
cue("King", .79, sample("wood_03", .58), layer(thud(78, .44), .82),
    layer(sample("creature_roar_02", .85, 1.05), .84, .159), layer(sample("metal_03", .63), .52, .18),
    layer(thud(71, .51), .79, .615))
cue("Awaken", .81, sample("stones_01", .56, .67), layer(sample("item_wood_02", .74), .82, .148),
    layer(sample("leaves01", .55, .59), .69, .278), layer(sample("creature_roar_01", .69, 1.28), .86, .382),
    layer(sample("creature_monster_04", .79, 1.12), .59, .53), layer(thud(65, .61), .85, .473))

(OUT / "effects.json").write_text(json.dumps(sorted(EFFECTS), indent=2), encoding="utf8")
