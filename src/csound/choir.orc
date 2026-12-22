; MYSTIC INLAY -- choir (FOF), viol (waveguide bow) and the screaming parts (Csound 6)
sr = 48000
ksmps = 16
nchnls = 2
0dbfs = 1
giSine ftgen 0, 0, 16384, 10, 1
giRise ftgen 0, 0, 1024, 19, .5, .5, 270, .5
seed 1893
; p4 midi, p5 velocity, p6 vowel mix 0 = "oo", 1 = "ah", p7 sourness (cents of disagreement)
instr Choir
 iv = p5
 iW = p6
 kenv linsegr 0, min(.9, p3*.4), 1, max(.01, p3-min(.9, p3*.4)), .85, 1.6, 0
 aL init 0
 aR init 0
 kv1 vibr .11, 4.7+rnd(.5), giSine
 kj1 jspline p7, .2, .8
 kj2 jspline p7, .3, .9
 kj3 jspline p7, .15, .7
 ib = cpsmidinn(p4)
 kwarm linseg iW*.4, p3*.5, iW, p3*.5, iW*.6
 kF1 = 330+kwarm*440
 kF2 = 700+kwarm*480
 kF3 = 2450+kwarm*350
 kf1 = ib*cent(kv1*100+kj1)
 kf2 = ib*cent(kv1*70+kj2-6)
 kf3 = ib*cent(kj3+7)
 a1 fof .30, kf1, kF1, 0, 60, .003, .022, .007, 60, giSine, giRise, 3600
 a2 fof .14, kf1, kF2, 0, 70, .003, .020, .007, 60, giSine, giRise, 3600
 a3 fof .05, kf1, kF3, 0, 110, .003, .017, .007, 60, giSine, giRise, 3600
 ab1x fof .30, kf2, kF1*.95, 0, 60, .003, .022, .007, 60, giSine, giRise, 3600
 ab2x fof .14, kf2, kF2*1.05, 0, 70, .003, .020, .007, 60, giSine, giRise, 3600
 ab3x fof .05, kf3, kF3, 0, 110, .003, .017, .007, 60, giSine, giRise, 3600
 ab4x fof .20, kf3, kF1*1.1, 0, 80, .003, .022, .007, 60, giSine, giRise, 3600
 abr pinker
 abr butterbp abr*.02, kF2, 400
 aL = (a1+a2+a3+ab4x*.6+abr)*kenv*iv*.55
 aR = (ab1x+ab2x+ab3x+ab4x*.6+abr)*kenv*iv*.55
 outs aL, aR
endin
instr Bow
 kenv linsegr 0, .18, 1, .3, 0
 kvamp linseg 0, .5, 0, .8, .008, 60, .01
 kbow linseg .06, p3*.4, .05+.05*p5, p3*.6, .07
 kj jspline .004, .5, 2
 ab wgbow p5*.5, cpsmidinn(p4)*(1+kj), 3.6, .127+kbow*.2, 5.2, kvamp, giSine, 30
 af butterlp ab, 3400
 ab1 butterbp ab, 290, 90
 ab2 butterbp ab, 560, 160
 ao = (af*.6+ab1*.7+ab2*.4)*kenv
 ao dcblock2 ao
 ip = .5+.28*sin(p4*2.4)
 outs ao*(1-ip), ao*ip
endin
; ---- effects ----
; a throat that has never been used: three screaming FOF voices whose larynxes disagree, amplitude-roughened at 30-150 Hz
instr Scream
 kup linseg 1, .06, 2.1, .5, 2.45, 1.0, 1.7, p3-1.56, .55
 krough linseg 38, .4, 92, 1.2, 60, p3-1.6, 31
 kenv linseg 0, .004, 1, p3*.45, .9, p3*.55-.004, 0
 kjx jspline .10, 9, 31
 ksub randh .5, 47
 kf = 430*kup*(1+kjx)*(ksub > .28 ? .5 : 1)
 a1 fof .5, kf, 1050+300*kjx, 0, 160, .001, .009, .003, 90, giSine, giRise, 60
 a2 fof .4, kf*1.013, 1720, 0, 220, .001, .008, .003, 90, giSine, giRise, 60
 a3 fof .35, kf*.747, 3150, 0, 380, .001, .007, .003, 90, giSine, giRise, 60
 a4 fof .4, kf*.5*1.06, 760, 0, 120, .001, .012, .004, 90, giSine, giRise, 60
 amod oscili .5, krough, giSine
 as = (a1+a2+a3+a4)*(.5+amod)
 an rand .7
 an reson an*(.4+amod), 2600*kup*.6, 900, 1
 abow wgbow .5, 173*(1+kjx*.3), 4.6, .08, 6, .01, giSine, 30
 aa = as*1.5+an*.5+abow*.9
 aa = tanh(aa*2.2)
 al vdelay3 aa, a(11+6*kjx), 40
 al butterhp al, 130
 aa butterhp aa, 130
 outs aa*kenv*.8, al*kenv*.8
endin
instr Inhale
 kenv expseg .002, p3*.93, 1, p3*.07, .0005
 kf expseg 300, p3, 2300
 a1 rand 1
 a2 rand 1, .7
 ab1x reson a1, kf, kf*.18, 1
 ab2x reson a2, kf*1.07, kf*.18, 1
 ac1x reson a1, kf*2.6, kf*.3, 1
 kg oscili .3, 11+9*kenv, giSine
 outs (ab1x+ac1x*.4)*kenv*(.8+kg)*.4, (ab2x+ac1x*.4)*kenv*(.8+kg)*.4
endin
