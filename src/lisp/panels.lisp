;;;; MYSTIC INLAY -- panel definition language (Common Lisp / SBCL)
;;;; Figures are written as shapes (discs, polygons, capsules, rings...) and are
;;;; rasterised onto one of three lattices: :TRI (triangles), :SQR (squares), :RND (a wheel).
;;;; Output: build/panels.txt (read by F#, Python) and symbian/inc/panelsdata.h (compiled into the game).
(defpackage :inlay (:use :cl)) (in-package :inlay)
(defconstant +h+ (/ (sqrt 3d0) 2d0))
(defparameter *panels* nil)

;;; ---- shape algebra: every shape is a predicate (x y) -> boolean, y points up ----
(defun disc (x y r) (lambda (px py) (<= (+ (expt (- px x) 2) (expt (- py y) 2)) (* r r))))
(defun ell (x y rx ry) (lambda (px py) (<= (+ (expt (/ (- px x) rx) 2) (expt (/ (- py y) ry) 2)) 1)))
(defun ring (x y r0 r1) (lambda (px py) (<= (* r0 r0) (+ (expt (- px x) 2) (expt (- py y) 2)) (* r1 r1))))
(defun box (x0 y0 x1 y1) (lambda (px py) (and (<= x0 px x1) (<= y0 py y1))))
(defun cap (x0 y0 x1 y1 w)
  (lambda (px py) (let* ((dx (- x1 x0)) (dy (- y1 y0)) (l (+ (* dx dx) (* dy dy)))
                         (u (max 0 (min 1 (/ (+ (* (- px x0) dx) (* (- py y0) dy)) (max l 1d-9)))))
                         (qx (- px (+ x0 (* u dx)))) (qy (- py (+ y0 (* u dy)))))
                    (<= (+ (* qx qx) (* qy qy)) (* w w)))))
(defun poly (&rest xy)
  (let ((pts (loop for (x y) on xy by #'cddr collect (cons x y))))
    (lambda (px py)
      (let ((in nil))
        (loop for (a . rest) on pts for b = (if rest (car rest) (car pts)) do
          (when (and (not (eq (> (cdr a) py) (> (cdr b) py)))
                     (< px (+ (car a) (/ (* (- (car b) (car a)) (- py (cdr a))) (- (cdr b) (cdr a))))))
            (setf in (not in))))
        in))))
;; TP: polygon whose y values are lattice rows, so edges can lie exactly on the triangular grid
(defun tp (&rest xv) (apply #'poly (loop for (x v) on xv by #'cddr append (list x (* v +h+)))))
(defun hx (cx row r) (tp (- cx (/ r 2d0)) (- row r) (+ cx (/ r 2d0)) (- row r) (+ cx r) row (+ cx (/ r 2d0)) (+ row r) (- cx (/ r 2d0)) (+ row r) (- cx r) row))
(defun uni (&rest s) (lambda (x y) (some (lambda (f) (funcall f x y)) s)))
(defun cut (a &rest s) (lambda (x y) (and (funcall a x y) (notany (lambda (f) (funcall f x y)) s))))
(defun both (&rest s) (let ((f (apply #'uni s))) (lambda (x y) (or (funcall f x y) (funcall f (- x) y)))))
(defun shift (s dx dy) (lambda (x y) (funcall s (- x dx) (- y dy))))
(defun grow (s k) (lambda (x y) (funcall s (/ x k) (/ y k))))

;;; ---- rasterisers ----
(defun coverage (s pts) (/ (count-if (lambda (p) (funcall s (car p) (cdr p))) pts) (length pts)))
(defun tri-samples (a b k)
  (let* ((v (if (= k 0) (list (cons a b) (cons (1+ a) b) (cons a (1+ b)))
                (list (cons (1+ a) b) (cons (1+ a) (1+ b)) (cons a (1+ b)))))
         (c (mapcar (lambda (p) (cons (+ (car p) (/ (cdr p) 2d0)) (* (cdr p) +h+))) v)) out)
    (loop for i from 1 to 6 do (loop for j from 1 to (- 7 i) do
      (let* ((u (/ (- i .5d0) 7)) (w (/ (- j .5d0) 7)) (z (- 1 u w)))
        (push (cons (+ (* u (car (first c))) (* w (car (second c))) (* z (car (third c))))
                    (+ (* u (cdr (first c))) (* w (cdr (second c))) (* z (cdr (third c))))) out))))
    out))
(defun rast-tri (s th)
  (loop for b from -4 to 24 append
    (loop for a from -34 to 24 append
      (loop for k in '(0 1) when (>= (coverage s (tri-samples a b k)) th) collect (list a b k)))))
(defun rast-sqr (s th)
  (loop for b from -2 to 24 append
    (loop for a from -16 to 16
          when (>= (coverage s (loop for i below 5 append (loop for j below 5 collect
                   (cons (+ a .1d0 (* i .2d0)) (+ b .1d0 (* j .2d0)))))) th) collect (list a b 0))))
;; wheel: shape gets (sector ring) directly
(defun rast-rnd (s sectors rings)
  (loop for b below rings append (loop for a below sectors when (funcall s a b) collect (list a b 0))))
;; keep only the largest edge-connected piece plus islands of 4+ cells; drop crumbs
(defun nbrs (lat c n)
  (destructuring-bind (a b k) c
    (ecase lat
      (:tri (if (= k 0) (list (list a b 1) (list (1- a) b 1) (list a (1- b) 1))
                (list (list a b 0) (list (1+ a) b 0) (list a (1+ b) 0))))
      (:sqr (list (list (1+ a) b 0) (list (1- a) b 0) (list a (1+ b) 0) (list a (1- b) 0)))
      (:rnd (list (list (mod (1+ a) n) b 0) (list (mod (1- a) n) b 0) (list a (1+ b) 0) (list a (1- b) 0))))))
(defun clean (lat cells n)
  (let ((set (make-hash-table :test 'equal)) (out nil))
    (dolist (c cells) (setf (gethash c set) t))
    (dolist (c cells)
      (when (gethash c set)
        (let ((stack (list c)) (comp nil)) (remhash c set)
          (loop while stack do (let ((x (pop stack))) (push x comp)
            (dolist (y (nbrs lat x n)) (when (gethash y set) (remhash y set) (push y stack)))))
          (when (>= (length comp) 2) (setf out (append comp out))))))
    (sort out (lambda (p q) (or (< (second p) (second q)) (and (= (second p) (second q))
                                (or (< (first p) (first q)) (and (= (first p) (first q)) (< (third p) (third q))))))))))

(defmacro defpanel (name &rest keys) `(push (list :name ,name ,@keys) *panels*))
(load "story.lisp")
(setf *panels* (nreverse *panels*))

;;; ---- emit ----
(defun cstr (s) (with-output-to-string (o) (write-char #\" o)
  (loop for ch across (or s "") do (case ch (#\" (write-string "\\\"" o)) (#\Newline (write-string "\\n" o)) (t (write-char ch o))))
  (write-char #\" o)))
(defun emit ()
  (with-open-file (h "../../symbian/inc/panelsdata.h" :direction :output :if-exists :supersede :external-format :utf-8)
   (with-open-file (tx "../../build/panels.txt" :direction :output :if-exists :supersede :external-format :utf-8)
    (format h "// generated by src/lisp/panels.lisp -- do not edit~%#pragma once~%")
    (loop for p in *panels* for i from 0 do
      (let* ((lat (getf p :lattice :tri)) (n (getf p :sectors 24)) (rings (getf p :rings 6)))
        (dolist (key '(:figure :then))
          (let* ((s (getf p key))
                 (cells (when s (clean lat (ecase lat (:tri (rast-tri s (getf p :cover .5))) (:sqr (rast-sqr s (getf p :cover .5)))
                                                       (:rnd (rast-rnd s n rings))) n))))
            (when (eq key :then) (setf cells (set-difference cells (getf p :cells1) :test 'equal)))
            (when (eq key :figure) (setf (getf p :cells1) cells))
            (format h "static const short P~D_~D[]={~{~{~D,~D,~D~}~^,~}};~%" i (if (eq key :figure) 0 1) (or cells '((0 0 0))))
            (format h "enum{N~D_~D=~D};~%" i (if (eq key :figure) 0 1) (length cells))
            (format tx "PANEL ~D ~D ~A ~D ~D ~A~%" i (if (eq key :figure) 0 1) lat n (length cells) (getf p :name))
            (format tx "~{~{~D ~D ~D~}~^ ~}~%" cells)))))
    (format h "static const PanelDef PANELS[]={~%")
    (loop for p in *panels* for i from 0 do
      (format h "{~A,~A,~D,~D,~D,~D,P~D_0,N~D_0,P~D_1,N~D_1,~D,~D,~D,~A,~A,~A},~%"
        (cstr (getf p :name)) (cstr (getf p :lost)) (getf p :wall)
        (position (getf p :lattice :tri) '(:tri :sqr :rnd)) (getf p :sectors 24) (getf p :rings 6) i i i i
        (position (getf p :kind :panel) '(:panel :well)) (getf p :warden 0) (getf p :relics 0)
        (cstr (getf p :before)) (cstr (getf p :after)) (cstr (getf p :then-note ""))))
    (format h "};~%enum{N_PANELS=~D};~%" (length *panels*))
    (dolist (g *grammar*)
      (format h "static const char*const G_~A[]={~{~A~^,~}};~%" (string-upcase (car g)) (mapcar #'cstr (cdr g)))
      (format h "enum{NG_~A=~D};~%" (string-upcase (car g)) (length (cdr g))))))
  (format t "~D panels~%" (length *panels*)))
(emit)
;; every line the Household speaks aloud: key|text
(with-open-file (o "../../build/lines.txt" :direction :output :if-exists :supersede :external-format :utf-8)
  (loop for p in *panels* for i from 0 do (format o "b~2,'0D|~A~%a~2,'0D|~A~%" i (getf p :before) i (getf p :after)))
  (dolist (g '((open . "o") (close . "c") (ask . "q")))
    (loop for l in (cdr (assoc (car g) *grammar*)) for i from 0 do (format o "~A~2,'0D|~A~%" (cdr g) i l))))
