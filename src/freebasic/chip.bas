' MYSTIC INLAY -- chip voices and sound effects (FreeBASIC)
' chip arp <notes.txt> <bpm> <seconds> <out.wav> <duty 0-3>    NES-style pulse arpeggio, 60 Hz frame counter, 4-bit volume
' chip sfx <folder>                                            every small sound the desk makes
#lang "fb"
Const RATE = 48000
Const TAU = 6.283185307179586
Dim Shared As Single Ptr buf
Dim Shared As Long frames
Dim Shared As ULong seed = 1893
Dim Shared As Long lfsr = 1

Function rnd1() As Double
    seed = seed * 1664525 + 1013904223
    Return CDbl(seed) / 2147483648.0 - 1
End Function
Sub newbuf(secs As Double)
    If buf Then Deallocate(buf)
    frames = CLng(secs * RATE)
    buf = CAllocate(frames * 2, SizeOf(Single))
End Sub
Sub put2(i As Long, l As Double, r As Double)
    If i >= 0 AndAlso i < frames Then
        buf[2 * i] += l
        buf[2 * i + 1] += r
    End If
End Sub
Sub save(fname As String)
    Dim As Long f = FreeFile, n = frames * 8
    Kill fname
    Open fname For Binary As #f
    Dim As ULong u
    Dim As UShort s
    Put #f, , "RIFF" : u = 36 + n : Put #f, , u : Put #f, , "WAVEfmt " : u = 16 : Put #f, , u
    s = 3 : Put #f, , s : s = 2 : Put #f, , s : u = RATE : Put #f, , u : u = RATE * 8 : Put #f, , u : s = 8 : Put #f, , s : s = 32 : Put #f, , s
    Put #f, , "data" : u = n : Put #f, , u
    Put #f, , *Cast(UByte Ptr, buf), n
    Close #f
End Sub
Function hz(m As Double) As Double
    Return 440 * 2 ^ ((m - 69) / 12)
End Function
Sub fadeout(ms As Double)
    Dim As Long n = ms * RATE / 1000
    For i As Long = 0 To n - 1
        Dim As Double k = 0.5 - 0.5 * Cos(3.14159265 * i / n)
        If frames - 1 - i >= 0 Then buf[2 * (frames - 1 - i)] *= k : buf[2 * (frames - 1 - i) + 1] *= k
    Next
End Sub
Sub normal(peak As Double)
    Dim As Double m = 1e-9
    For i As Long = 0 To 2 * frames - 1
        If Abs(buf[i]) > m Then m = Abs(buf[i])
    Next
    For i As Long = 0 To 2 * frames - 1
        buf[i] *= peak / m
    Next
End Sub
' ------------------------------------------------------------------ the arpeggio
Sub arp(notes As String, bpm As Double, secs As Double, duty As Long)
    Dim As Double duties(0 To 3) = {0.125, 0.25, 0.5, 0.75}
    Dim As Long f = FreeFile
    Dim As Double b, d, v
    Dim As Long m, count = 0
    newbuf(secs)
    Open notes For Input As #f
    Do Until Eof(f)
        Dim As String ln
        Line Input #f, ln
        ln = Trim(ln)
        If Len(ln) = 0 Then Continue Do
        Dim As Long p1 = InStr(ln, " "), p2 = InStr(p1 + 1, ln, " "), p3 = InStr(p2 + 1, ln, " ")
        b = Val(Left(ln, p1 - 1)) : d = Val(Mid(ln, p1 + 1)) : m = ValInt(Mid(ln, p2 + 1)) : v = Val(Mid(ln, p3 + 1))
        Dim As Long at = b * 60 / bpm * RATE, hold = d * 60 / bpm * RATE, tail = 0.09 * RATE
        Dim As Double ph = 0, held = 0, pan = 0.55 * Sin(count * 2.399)
        ' 11-bit timer, exactly as the console rounds its pitches
        Dim As Double timer11 = CInt(1789773 / (16 * hz(m)) - 1)
        Dim As Double f0 = 1789773 / (16 * (timer11 + 1))
        For i As Long = 0 To hold + tail - 1
            Dim As Long frame60 = i * 60 \ RATE
            Dim As Long vol = 15 * v - frame60 * 0.55
            If i > hold Then vol = vol * (1 - (i - hold) / tail)
            If vol < 0 Then vol = 0
            Dim As Double w = IIf(ph < duties((duty + (count And 1)) Mod 4), 1.0, -1.0)
            ph += f0 / RATE : If ph >= 1 Then ph -= 1
            ' sample-and-hold at 24 kHz, then a 2 ms ramp so no step ever clicks
            If (i And 1) = 0 Then held = w * vol / 15
            Dim As Double k = 1
            If i < 96 Then k = 0.5 - 0.5 * Cos(3.14159265 * i / 96)
            If hold + tail - i < 96 Then k *= (hold + tail - i) / 96
            put2(at + i, held * k * 0.16 * (1 - pan), held * k * 0.16 * (1 + pan))
        Next
        count += 1
    Loop
    Close #f
    ' gentle one-pole low-pass: a speaker, not a wire
    Dim As Double zl, zr
    For i As Long = 0 To frames - 1
        zl += 0.42 * (buf[2 * i] - zl) : zr += 0.42 * (buf[2 * i + 1] - zr)
        buf[2 * i] = zl : buf[2 * i + 1] = zr
    Next
End Sub
' ------------------------------------------------------------------ building blocks for the effects
Sub tone(at As Double, f0 As Double, f1 As Double, secs As Double, dec As Double, amp As Double, ratio As Double = 0, index As Double = 0, pan As Double = 0)
    Dim As Double ph, pm
    For i As Long = 0 To secs * RATE - 1
        Dim As Double t = i / RATE, f = f0 * (f1 / f0) ^ (t / secs)
        ph += TAU * f / RATE : pm += TAU * f * ratio / RATE
        Dim As Double e = Exp(-t / dec) * IIf(t < 0.002, t / 0.002, 1.0) * IIf(secs - t < 0.01, (secs - t) / 0.01, 1.0)
        Dim As Double s = Sin(ph + index * Exp(-t / (dec * 0.5)) * Sin(pm)) * e * amp
        put2(CLng(at * RATE) + i, s * (1 - pan), s * (1 + pan))
    Next
End Sub
Sub hiss(at As Double, secs As Double, dec As Double, amp As Double, fc0 As Double, fc1 As Double, q As Double, atk As Double = 0.001, pan As Double = 0)
    Dim As Double lo, bd
    For i As Long = 0 To secs * RATE - 1
        Dim As Double t = i / RATE, fc = fc0 * (fc1 / fc0) ^ (t / secs), g = 2 * Sin(3.14159265 * IIf(fc < 7000, fc, 7000) / RATE)
        Dim As Double hi = rnd1() - lo - bd / q
        bd += g * hi : lo += g * bd
        Dim As Double e = Exp(-t / dec) * IIf(t < atk, t / atk, 1.0) * IIf(secs - t < 0.01, (secs - t) / 0.01, 1.0)
        put2(CLng(at * RATE) + i, bd * e * amp * (1 - pan), bd * e * amp * (1 + pan))
    Next
End Sub
Sub noisechip(at As Double, secs As Double, period As Long, amp As Double, dec As Double)
    Dim As Long c = 0
    Dim As Double held
    For i As Long = 0 To secs * RATE - 1
        c += 1
        If c >= period Then
            c = 0
            Dim As Long fb = (lfsr And 1) Xor ((lfsr Shr 1) And 1)
            lfsr = (lfsr Shr 1) Or (fb Shl 14)
            held = IIf(lfsr And 1, 1.0, -1.0)
        End If
        Dim As Double t = i / RATE
        put2(CLng(at * RATE) + i, held * amp * Exp(-t / dec), held * amp * Exp(-t / dec))
    Next
End Sub
Sub done(folder As String, id As Long, peak As Double, fade As Double = 8)
    fadeout(fade)
    normal(peak)
    save(folder + "/sfx_" + Right("0" + Str(id), 2) + ".wav")
End Sub
' ------------------------------------------------------------------ the desk
Sub sfx(d As String)
    newbuf(0.22) : hiss(0, 0.05, 0.006, 0.8, 2400, 1500, 3) : tone(0, 510, 470, 0.2, 0.030, 0.6, 2.76, 0.8) : tone(0, 1290, 1280, 0.12, 0.018, 0.25) : done(d, 1, 0.8)              ' stone set
    newbuf(0.16) : tone(0, 900, 1250, 0.14, 0.03, 0.5, 3.1, 0.6) : hiss(0, 0.03, 0.005, 0.4, 4200, 4200, 4) : done(d, 2, 0.6)                                                    ' picked up
    newbuf(0.10) : hiss(0, 0.05, 0.008, 0.6, 1900, 3000, 5) : tone(0, 720, 800, 0.07, 0.012, 0.35) : done(d, 3, 0.6)                                                             ' turned
    newbuf(0.24) : tone(0, 160, 120, 0.22, 0.06, 0.8, 1.41, 2) : tone(0, 171, 127, 0.22, 0.06, 0.6) : done(d, 4, 0.6)                                                             ' refused
    newbuf(0.9)  : For i As Long = 0 To 6 : hiss(i * i * 0.012 + i * 0.05, 0.08, 0.02, 0.7 - i * 0.08, 900 - i * 90, 500, 4, 0.001, 0.3 * Sin(i * 2)) : tone(i * i * 0.012 + i * 0.05, 300 - 22 * i, 240 - 20 * i, 0.12, 0.03, 0.5 - i * 0.06, 2.3, 1) : Next : done(d, 5, 0.7, 60)   ' down the chute
    newbuf(0.55) : hiss(0, 0.05, 0.005, 1.2, 3000, 1200, 1.5) : tone(0, 320, 150, 0.3, 0.05, 0.9, 1.9, 2.5) : For i As Long = 0 To 9 : tone(0.02 + 0.03 * i + 0.01 * rnd1(), 2600 + 1500 * rnd1(), 2500, 0.09, 0.02, 0.28 - 0.02 * i, 1.4, 0.5, 0.7 * rnd1()) : Next : done(d, 6, 0.9, 40)   ' hammer
    newbuf(0.7)  : tone(0, 2100, 3150, 0.12, 0.05, 0.4) : tone(0.09, 3150, 3140, 0.6, 0.14, 0.5, 2.01, 0.4) : tone(0.09, 4725, 4715, 0.5, 0.10, 0.2) : done(d, 7, 0.6, 60)           ' needle
    newbuf(1.6)  : For i As Long = 1 To 5 : tone(0, 830 * i * (1 + 0.013 * i * i), 830 * i * (1 + 0.013 * i * i), 1.55, 0.5 / i, 0.5 / i, 0, 0, 0.3 * Sin(i)) : Next : done(d, 8, 0.7, 200)     ' bell jar
    newbuf(1.5)  : hiss(0, 1.45, 0.9, 0.4, 5200, 2600, 1.2, 0.2) : tone(0, 220, 196, 0.4, 0.1, 0.5, 2.7, 1.5) : done(d, 9, 0.5, 300)                                                ' egg timer
    newbuf(1.1)  : Dim As Double sw(0 To 5) = {74, 78, 81, 85, 88, 93} : For i As Long = 0 To 5 : tone(i * 0.055, hz(sw(i)), hz(sw(i)) * 1.002, 0.6, 0.14, 0.4, 3.5, 1.2, 0.5 * Sin(i * 1.7)) : Next : done(d, 10, 0.7, 100)   ' marked stone pays
    newbuf(1.6)  : For i As Long = 0 To 7 : tone(i * 0.035, 440 * (1 + i * 0.5), 440 * (1 + i * 0.5), 1.2, 0.34, 0.35, 0, 0, 0.6 * Sin(i * 1.3)) : Next : done(d, 11, 0.6, 200)       ' vein
    newbuf(1.8)  : Dim As Double rl(0 To 4) = {62, 69, 74, 78, 86} : For i As Long = 0 To 4 : tone(i * 0.07, hz(rl(i)), hz(rl(i)), 1.4, 0.4, 0.4, 1.4, 2.2, 0.3 * Sin(i * 2.1)) : Next : done(d, 12, 0.7, 200)   ' relic
    newbuf(4.2)  : Dim As Double cp(0 To 8) = {50, 57, 62, 65, 69, 74, 77, 81, 86} : For i As Long = 0 To 8 : tone(i * 0.11, hz(cp(i)), hz(cp(i)) * 0.999, 3.1, 0.9, 0.35, 3.5, 1.6, 0.6 * Sin(i * 1.9)) : Next : tone(1.0, hz(38), hz(38), 3.1, 1.1, 0.6) : done(d, 13, 0.8, 600)          ' panel complete
    newbuf(2.2)  : hiss(0, 2.1, 0.5, 0.8, 700, 90, 0.8) : For i As Long = 0 To 13 : tone(0.05 * i, 380 - 18 * i, 160 - 6 * i, 0.25, 0.05, 0.45, 2.1, 1.4, 0.7 * rnd1()) : Next : tone(0, 74, 36, 2, 0.6, 1.0) : done(d, 14, 0.95, 300)       ' the belt spills
    newbuf(0.09) : tone(0, 640, 560, 0.08, 0.012, 0.6, 1.5, 1) : done(d, 15, 0.5)                                                                                               ' click
    newbuf(0.6)  : For i As Long = 0 To 4 : hiss(i * 0.07 + 0.02 * rnd1(), 0.16, 0.05, 0.5, 2600 + 900 * rnd1(), 3800, 0.9, 0.03, 0.4 * rnd1()) : Next : done(d, 16, 0.5, 80)   ' paper
    newbuf(2.6)  : For i As Long = 0 To 3 : tone(0, 92 * (1 + i * 1.0594 * 0.5), 87 * (1 + i * 0.53), 2.5, 1.3, 0.4, 1.0595, 3, 0.4 * Sin(i)) : Next : hiss(0, 2.4, 2, 0.12, 400, 900, 6, 0.8) : done(d, 17, 0.7, 500)   ' something leans in
    newbuf(1.4)  : tone(0, 130, 48, 1.2, 0.22, 1.0, 1.5, 3) : hiss(0, 0.5, 0.08, 1.0, 900, 200, 1) : tone(0.02, 466, 440, 1.2, 0.3, 0.3, 1.06, 5) : done(d, 18, 0.9, 200)                 ' warden's reach
    newbuf(1.4)  : hiss(0, 0.62, 5, 0.8, 700, 1500, 2.2, 0.35) : hiss(0.66, 0.7, 0.35, 0.8, 1300, 500, 2.0, 0.10) : done(d, 19, 0.5, 200)                                            ' a breath
    newbuf(1.5)  : For i As Long = 0 To 2 : tone(i * 0.31, 104, 66, 0.3, 0.05, 1.0, 1.7, 1.5) : hiss(i * 0.31, 0.06, 0.012, 0.6, 420, 260, 2) : Next : done(d, 20, 0.9, 100)            ' knock, politely
    newbuf(0.10) : noisechip(0, 0.03, 2, 0.12, 0.01) : tone(0, 1900, 700, 0.09, 0.025, 0.5, 0.5, 1) : done(d, 22, 0.5)                                                              ' needle fire
    newbuf(0.5)  : noisechip(0, 0.45, 9, 0.5, 0.09) : tone(0, 420, 60, 0.4, 0.09, 0.8, 0.5, 4) : done(d, 23, 0.8, 60)                                                               ' burst
    newbuf(0.3)  : tone(0, 980, 180, 0.28, 0.09, 0.7, 2, 2) : hiss(0, 0.2, 0.05, 0.4, 5000, 900, 1) : done(d, 24, 0.7, 30)                                                         ' stone away
    newbuf(3.4)  : Dim As Double rg(0 To 5) = {41, 53, 60, 65, 68, 77} : For i As Long = 0 To 5 : tone(0, hz(rg(i)) * 0.5, hz(rg(i)), 0.18, 0.4, 0.2) : tone(0.17, hz(rg(i)), hz(rg(i)), 3.1, 0.8, 0.45, 2.76, 2.4, 0.5 * Sin(i * 1.7)) : Next : hiss(0, 0.9, 0.3, 0.5, 300, 6000, 0.8, 0.12) : done(d, 25, 0.95, 500)     ' ring sealed
    newbuf(1.8)  : tone(0, 760, 55, 1.6, 0.45, 0.9, 1.03, 6) : noisechip(0, 0.8, 21, 0.4, 0.25) : tone(0, 58, 34, 1.7, 0.6, 1.0) : done(d, 26, 0.95, 200)                               ' it has hold of you
    newbuf(1.1)  : For i As Long = 0 To 9 : tone(i * 0.045, hz(65 + i * 3.5), hz(65 + i * 3.5) * 1.01, 0.35, 0.09, 0.4, 0.5, 1.2, 0.5 * Sin(i)) : Next : done(d, 27, 0.7, 80)              ' power
    newbuf(3.2)  : For i As Long = 1 To 9 : tone(0, 311 * i * (1 + 0.021 * i), 311 * i * (1 + 0.021 * i) * 0.985, 3.1, 1.4 / i, 0.6 / Sqr(i), 0, 0, 0.6 * Sin(i * 2.2)) : Next : hiss(0, 1.2, 0.25, 1.2, 7000, 200, 0.7) : done(d, 28, 0.95, 600)       ' the bell
End Sub
' ------------------------------------------------------------------
Select Case Command(1)
Case "arp"
    arp(Command(2), Val(Command(3)), Val(Command(4)), ValInt(Command(6)))
    save(Command(5))
Case "sfx"
    sfx(Command(2))
Case Else
    Print "chip arp|sfx ..."
End Select
