! MYSTIC INLAY -- membrane and web geometry (Fortran 2008, bind(C)).
! The panel is a damped 2-D wave field that every stone strikes; the Well's web is a harmonic series that breathes.
module membrane
  use iso_c_binding
  implicit none
  real(c_float), parameter :: pi = 3.14159265358979
contains
  subroutine mb_step(nx, ny, u, v, c2, damp) bind(c, name="mb_step")
    integer(c_int), value :: nx, ny
    real(c_float), intent(inout) :: u(nx, ny), v(nx, ny)
    real(c_float), value :: c2, damp
    integer :: i, j
    do concurrent (j = 2:ny-1, i = 2:nx-1)
      v(i, j) = (v(i, j) + c2 * (u(i-1, j) + u(i+1, j) + u(i, j-1) + u(i, j+1) - 4.0 * u(i, j))) * damp
    end do
    u(2:nx-1, 2:ny-1) = u(2:nx-1, 2:ny-1) + v(2:nx-1, 2:ny-1)
    u(1, :) = u(2, :); u(nx, :) = u(nx-1, :); u(:, 1) = u(:, 2); u(:, ny) = u(:, ny-1)
  end subroutine
  subroutine mb_strike(nx, ny, v, x, y, r, p) bind(c, name="mb_strike")
    integer(c_int), value :: nx, ny
    real(c_float), intent(inout) :: v(nx, ny)
    real(c_float), value :: x, y, r, p            ! x,y in 0..1, r in cells
    integer :: i, j
    do concurrent (j = 1:ny, i = 1:nx)
      v(i, j) = v(i, j) + p * exp(-((real(i) - x * nx)**2 + (real(j) - y * ny)**2) / (r * r))
    end do
  end subroutine
  ! slope field packed as RGBA8 for the display shader: dx, dy, height
  subroutine mb_pack(nx, ny, u, px) bind(c, name="mb_pack")
    integer(c_int), value :: nx, ny
    real(c_float), intent(in) :: u(nx, ny)
    integer(c_int8_t), intent(out) :: px(4, nx, ny)
    integer :: i, j, i0, i1, j0, j1
    do j = 1, ny; do i = 1, nx
      i0 = max(1, i-1); i1 = min(nx, i+1); j0 = max(1, j-1); j1 = min(ny, j+1)
      px(1, i, j) = pack8((u(i1, j) - u(i0, j)) * 2.0); px(2, i, j) = pack8((u(i, j1) - u(i, j0)) * 2.0)
      px(3, i, j) = pack8(u(i, j)); px(4, i, j) = -1_c_int8_t
    end do; end do
  end subroutine
  pure integer(c_int8_t) function pack8(x)
    real(c_float), intent(in) :: x
    integer :: k
    k = nint(127.5 + 127.5 * max(-1.0, min(1.0, x)))
    if (k > 127) k = k - 256
    pack8 = int(k, c_int8_t)
  end function
  ! rim of web `shape` with n lanes, morphing toward `next` by m (0..1), breathing with phase t. Radius about 1.
  subroutine wb_rim(shape, next, m, n, t, breath, xy) bind(c, name="wb_rim")
    integer(c_int), value :: shape, next, n
    real(c_float), value :: m, t, breath
    real(c_float), intent(out) :: xy(2, 0:n)
    integer :: i
    real(c_float) :: a(2), b(2), s, w
    s = m * m * (3.0 - 2.0 * m)
    do i = 0, n
      a = curve(shape, real(i) / n); b = curve(next, real(i) / n)
      w = 1.0 + breath * (0.05 * sin(3.0 * 2.0 * pi * i / n + t) + 0.03 * sin(5.0 * 2.0 * pi * i / n - 1.7 * t))
      xy(:, i) = (a * (1.0 - s) + b * s) * w
    end do
  end subroutine
  pure function curve(k, u) result(p)
    integer(c_int), intent(in) :: k
    real(c_float), intent(in) :: u
    real(c_float) :: p(2), th, r, q
    th = 2.0 * pi * u - 0.5 * pi; r = 1.0
    select case (mod(k, 9))
    case (0); r = 1.0                                                        ! drum
    case (1); q = 4.0; r = 0.94 / (abs(cos(th))**q + abs(sin(th))**q)**(1.0 / q)! box
    case (2); r = 0.86 + 0.20 * cos(3.0 * (th + 0.5 * pi))                   ! trefoil
    case (3); r = 0.86 + 0.17 * cos(4.0 * th)                                ! cross
    case (4); r = 0.90 * (1.0 + 0.26 * sin(th)) * (1.0 - 0.10 * cos(2.0 * th))! bell
    case (5); r = 0.84 + 0.20 * cos(5.0 * (th + 0.5 * pi))                   ! rosette
    case (6); r = 0.92 - 0.30 * exp(-6.0 * (sin(th) - 1.0)**2)               ! kidney
    case (7); r = 0.95 * sqrt(0.32 + 0.68 * cos(th)**2) + 0.10               ! eye
    case (8); r = 0.88 + 0.12 * abs(sin(3.0 * th))                           ! pelvis
    end select
    p = [r * cos(th), r * sin(th)]
    if (mod(k, 9) == 7) p(1) = p(1) * 1.12
  end function
end module
