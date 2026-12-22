! MYSTIC INLAY -- plucked strings, music box and the staircase that does not arrive (Fortran 2008).
! strings pluck|box <notes.txt> <bpm> <seconds> <out.wav> <patch>      strings stairs <root midi> <x> <seconds> <out.wav> <dir>
! The Shepard-Risset glissando follows the method of ForSynth's example (each partial keeps its own proper time).
program strings
  use iso_fortran_env, only: int32, int16, real32, real64
  implicit none
  integer, parameter :: wp = real64, rate = 48000
  real(wp), parameter :: tau = 6.283185307179586_wp
  character(len=256) :: what, notes, fout, a
  real(wp) :: bpm, secs
  integer :: patch, n, k0
  integer, allocatable :: seed0(:)
  real(wp), allocatable :: l(:), r(:)
  call get_command_argument(1, what); call get_command_argument(2, notes); call get_command_argument(3, a); read (a, *) bpm
  call get_command_argument(4, a); read (a, *) secs; call get_command_argument(5, fout); call get_command_argument(6, a); read (a, *) patch
  call random_seed(size=k0); allocate (seed0(k0)); seed0 = 1893; call random_seed(put=seed0)   ! the same noise every time
  n = int(secs * rate); allocate (l(0:n-1), r(0:n-1)); l = 0; r = 0
  select case (trim(what))
  case ('stairs'); read (notes, *) a; call stairs()
  case default; call play()
  end select
  call save_wav()
contains
  subroutine play()
    integer :: u, ios, m, k
    real(wp) :: b, d, v
    open (newunit=u, file=trim(notes), status='old', action='read'); k = 0
    do
      read (u, *, iostat=ios) b, d, m, v
      if (ios /= 0) exit
      if (trim(what) == 'pluck') then; call pluck(b * 60 / bpm, d * 60 / bpm, m, v, k); else; call tine(b * 60 / bpm, m, v, k); end if
      k = k + 1
    end do
    close (u)
  end subroutine
  ! Karplus-Strong with fractional tuning, a pick-position comb and a small wooden body
  subroutine pluck(t0, dur, m, v, k)
    real(wp), intent(in) :: t0, dur, v
    integer, intent(in) :: m, k
    real(wp) :: f, per, frac, x, y, y1, z, bright, decay, pan, env, body(3), bv(3), g(3), out
    real(wp), allocatable :: line(:), ex(:)
    integer :: len, i, i0, j, p, total, rel, pick
    f = 440 * 2.0_wp**((m - 69) / 12.0_wp); per = rate / f - 0.5_wp; len = int(per); frac = per - len
    allocate (line(0:len), ex(0:len)); call random_number(ex); ex = 2 * ex - 1; pick = max(2, int(len * (0.13_wp + 0.05_wp * patch)))
    y = 0
    do i = 0, len; y = y + (0.25_wp + 0.5_wp * v) * (ex(i) - y); line(i) = y; end do
    line = line - sum(line) / (len + 1); ex = line
    do i = 0, len; line(i) = ex(i) - 0.7_wp * ex(modulo(i - pick, len + 1)); end do
    bright = 0.50_wp - 0.10_wp * patch; decay = 0.9965_wp - 0.0012_wp * max(0, m - 60) / 12.0_wp
    total = int((dur * 1.2_wp + 1.3_wp) * rate); rel = int(0.5_wp * rate); i0 = int(t0 * rate); pan = 0.45_wp * sin(k * 2.399_wp)
    y1 = 0; z = 0; p = 0; body = 0; bv = 0; g = 2 * sin(3.14159265_wp * [105.0_wp, 214.0_wp, 418.0_wp] / rate)
    do i = 0, total - 1
      if (i0 + i > n - 1) exit
      x = line(p) * (1 - frac) + line(modulo(p + 1, len + 1)) * frac
      y = decay * ((1 - bright) * x + bright * y1) + 1e-20_wp; y1 = x; line(p) = y; p = modulo(p + 1, len + 1)
      do j = 1, 3; body(j) = body(j) + g(j) * bv(j); bv(j) = bv(j) + g(j) * (x - body(j) - bv(j) * 0.12_wp); end do
      out = x + 0.16_wp * sum(bv)
      env = min(1.0_wp, i / 60.0_wp); if (total - i < rel) env = env * 0.5_wp * (1 - cos(3.14159265_wp * (total - i) / rel))
      out = out * env * v * 0.42_wp; l(i0+i) = l(i0+i) + out * (1 - pan); r(i0+i) = r(i0+i) + out * (1 + pan)
    end do
  end subroutine
  ! a comb tooth: bar modes 1 : 6.27 : 17.5, a slightly wrong neighbour, and the click of the pin
  subroutine tine(t0, m, v, k)
    real(wp), intent(in) :: t0, v
    integer, intent(in) :: m, k
    real(wp), parameter :: ratio(5) = [1.0_wp, 1.0035_wp, 6.267_wp, 17.55_wp, 2.01_wp], amp(5) = [1.0_wp, 0.35_wp, 0.22_wp, 0.07_wp, 0.12_wp], dec(5) = [1.5_wp, 1.2_wp, 0.22_wp, 0.05_wp, 0.5_wp]
    real(wp) :: f, pan, t, s, warp
    integer :: i, i0, q, total
    f = 440 * 2.0_wp**((m - 69) / 12.0_wp); warp = 1 + 0.0022_wp * patch * sin(k * 1.7_wp); f = f * warp
    total = int(2.9_wp * rate); i0 = int(t0 * rate); pan = 0.4_wp * sin(k * 1.31_wp + 0.5_wp)
    do i = 0, min(total, n - i0) - 1
      t = real(i, wp) / rate; s = 0
      do q = 1, 5
        if (f * ratio(q) < 18000) s = s + amp(q) * exp(-t / (dec(q) * (440 / f)**0.35_wp)) * sin(tau * f * ratio(q) * t)
      end do
      s = s * min(1.0_wp, i / 40.0_wp) * min(1.0_wp, (total - i) / 4800.0_wp) * v * 0.26_wp
      l(i0+i) = l(i0+i) + s * (1 - pan); r(i0+i) = r(i0+i) + s * (1 + pan)
    end do
  end subroutine
  ! endless glissando, tuned so that it passes through the root and its flat second; loops exactly over `secs`
  subroutine stairs()
    integer, parameter :: c = 9
    real(wp) :: root, ph(c), pr(c), o, w, f, sl, sr, turns
    integer :: i, j
    read (notes, *) root; ph = 0; pr = 0; turns = max(1, nint(secs / 26.0_wp)); if (patch == 0) turns = -turns
    do i = 0, n - 1
      sl = 0; sr = 0
      do j = 1, c
        o = modulo((j - 1) + turns * i / real(n, wp), real(c, wp)); f = 440 * 2.0_wp**((root - 69) / 12.0_wp - 1 + o)
        w = exp(-((o - 3.1_wp) / 1.5_wp)**2); if (f > 9000) w = 0
        ph(j) = modulo(ph(j) + f / rate, 1.0_wp); pr(j) = modulo(pr(j) + f * 1.0595_wp / rate, 1.0_wp)
        sl = sl + w * (sin(tau * ph(j)) + 0.35_wp * sin(tau * pr(j))); sr = sr + w * (sin(tau * ph(j) + 1.1_wp) + 0.35_wp * sin(tau * pr(j) + 2.0_wp))
      end do
      l(i) = 0.10_wp * sl; r(i) = 0.10_wp * sr
    end do
  end subroutine
  subroutine save_wav()
    integer :: u, i
    real(real32), allocatable :: s(:, :)
    allocate (s(2, n))
    do concurrent (i = 1:n); s(1, i) = real(l(i-1), real32); s(2, i) = real(r(i-1), real32); end do
    open (newunit=u, file=trim(fout), access='stream', form='unformatted', status='replace')
    write (u) 'RIFF', int(36 + 8 * n, int32), 'WAVEfmt ', 16_int32, 3_int16, 2_int16, int(rate, int32), int(rate * 8, int32), 8_int16, 32_int16, 'data', int(8 * n, int32), s
    close (u)
  end subroutine
end program
