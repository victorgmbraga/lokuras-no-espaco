#!/usr/bin/env python3
"""Sintetiza a trilha original Frequência de Casa e sinais de bordo (CC0).
Python 3 puro. Cada camada tem um número inteiro de compassos a 120 BPM.
"""
import array
import math
from pathlib import Path
import random
import sys
import wave

ROOT = Path(__file__).resolve().parents[1] / "sfx"
RATE = 22050
TAU = math.tau
rng = random.Random(109)
sin, exp = math.sin, math.exp


def blank(seconds):
    return [0.] * round(seconds * RATE)


def write(name, samples, peak):
    scale = peak * 32767 / max(map(abs, samples))
    pcm = array.array('h', (round(s * scale) for s in samples))
    if sys.byteorder == "big":
        pcm.byteswap()
    with wave.open(str(ROOT / (name + ".wav")), "wb") as wav:
        wav.setparams((1, 2, RATE, 0, 'NONE', ''))
        wav.writeframes(pcm.tobytes())


def note(track, start, duration, pitch, gain, voice="bell", slide=0):
    hz = 440 * 2 ** ((pitch-69)/12)
    index = round(start*RATE)
    for i in range(round(duration*RATE)):
        t = i / RATE
        u = t / duration
        phase = TAU * hz * t * (1 + slide*u/2)
        env = min(1, 160*t, 24*(1-u))
        if voice == "pad":
            env *= sin(math.pi*u)**1.4
            sound = .54*sin(phase) + .32*sin(phase*1.003) + .14*sin(phase*2)
        elif voice == "bass":
            sound = (sin(phase) + .30*sin(2*phase) + .14*sin(3*phase))*exp(-2*u)
        elif voice == "kick":
            sound = sin(TAU*(49*t + 2.65*(1-exp(-45*t))))*exp(-10*t)
        elif voice == "hat":
            sound = rng.uniform(-1, 1)*exp(-8*u)
        elif voice == "snare":
            sound = (.55*rng.uniform(-1,1) + .45*sin(phase))*exp(-6*u)
        else:
            sound = sin(phase + 1.4*sin(2*phase)*exp(-10*u))*exp(-4*u)
        track[(index+i) % len(track)] += gain * env * sound


def echo(track, delay, gain):
    offset = round(RATE*delay)
    dry = track[:]
    for i, value in enumerate(dry):
        track[(i+offset) % len(track)] += gain*value


def score():
    # Dm9, Bbmaj7, Fmaj9, Cadd9. A segunda volta responde ao tema da primeira.
    space, pulse, drums = blank(32), blank(16), blank(16)
    chords = [(38,53,57,60,64), (34,50,53,57,60),
              (41,53,57,60,67), (36,52,55,62,67)]
    for bar, chord in enumerate(chords*2):
        beat = bar*4
        for p in chord[1:]:
            note(space,beat-.42,5.1,p,.19,"pad")
        for step, p in enumerate([0, 0, 12, 0, 7, 0, 12, 0]):
            note(space,beat+step*.5,.57,chord[0]+p,.21 if step%2 else .32,"bass")
        if bar < 4:
            for step, degree in enumerate([1,2,3,4,2,3,1,4,3,2,4,2,1,3,4,2]):
                if step in (3,10,14):
                    continue
                note(pulse,beat+step*.25,.32,chord[degree]+12,.38 if step%4 else .6)
    melody = [(0,69),(.75,72),(1.5,76),(2.75,74),(5.5,72),(6.25,69),(7,65),
              (9,67),(10.25,69),(11,72),(13.5,67),(14.75,64),
              (16.5,74),(17,69),(18.25,72),(20.5,65),(22,69),(23.25,72),
              (25.5,76),(26,72),(27,69),(29,67),(30.5,64)]
    for when, pitch in melody:
        note(space,when,1.65,pitch,.21)
    for n in range(8):
        for t in (0, .75, 1.5) if n%2 else (0, .5, 1.25):
            note(drums,n*2+t,.37,36,1,"kick")
        for t in (.5,1.5):
            note(drums,n*2+t,.23,50,.63,"snare")
        for i in range(8):
            note(drums,n*2+i*.25,.095,0,.22 if i%2 else .08,"hat")
    echo(space,.375,.23)
    echo(pulse,.375,.31)
    echo(pulse,.75,.1)
    write("orbit",space,.40)
    write("pursuit",pulse,.26)
    write("surge",drums,.44)


def signals():
    for name, tones in {"radio": (74,81), "install": (62,69,74,76),
                        "reserve": (69,62), "jump": (50,57,62,69,76)}.items():
        data = blank(.08*len(tones)+.27)
        for i, pitch in enumerate(tones):
            note(data,.08*i,.30,pitch,.8)
        write(name,data,.28 if name == "radio" else .36)
    dash = blank(.38)
    note(dash,0,.36,48,.75,"bass",4)
    note(dash,.03,.33,69,.29,"bell",-0.8)
    note(dash,.01,.35,28,.22,"hat")
    write("dash",dash,.33)


if __name__ == "__main__":
    score()
    signals()
