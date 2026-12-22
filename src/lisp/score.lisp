;;;; MYSTIC INLAY -- the score (Common Lisp).
;;;; Melodies are given in full; arpeggios, percussion and second strains are derived from them by rule.
;;;; Emits build/score/cueN.<part>.txt  ("beat length midi velocity" per line), cueN.chords, and symbian/inc/scoredata.h
(defpackage :score (:use :cl)) (in-package :score)
(defparameter *rs* (sb-ext:seed-random-state 1893))
(defun rnd (a b) (+ a (random (float (- b a) 1d0) *rs*)))

;;; ---- notation ----
(defun midi (name)                                   ; "C#5", "Bb3"
  (let* ((pc (cdr (assoc (char name 0) '((#\C . 0) (#\D . 2) (#\E . 4) (#\F . 5) (#\G . 7) (#\A . 9) (#\B . 11)))))
         (i 1) (acc (case (char name 1) (#\# (incf i) 1) (#\b (incf i) -1) (t 0))))
    (+ 12 (* 12 (parse-integer name :start i)) pc acc)))
(defun split (s) (loop with out and cur = "" for ch across (concatenate 'string s " ")
                       do (if (char= ch #\Space) (progn (when (plusp (length cur)) (push cur out)) (setf cur "")) (setf cur (concatenate 'string cur (string ch))))
                       finally (return (nreverse out))))
(defun num (s) (let ((*read-default-float-format* 'double-float)) (float (read-from-string s) 1d0)))
(defun tune (text &optional (at 0) (vel .8))         ; "A4:1.5 -:0.5 C5:1" -> ((beat dur midi vel) ...)
  (loop for tok in (split text) for c = (position #\: tok) for d = (num (subseq tok (1+ c)))
        unless (char= (char tok 0) #\-) collect (list at d (midi (subseq tok 0 c)) (* vel (rnd .92 1.05))) do (incf at d)))
(defun chord (spec)                                  ; "Am9" -> (root i1 i2 i3)
  (let* ((acc (and (> (length spec) 1) (find (char spec 1) "#b"))) (root (mod (midi (concatenate 'string (subseq spec 0 (if acc 2 1)) "4")) 12)) (q (subseq spec (if acc 2 1))))
    (cons root (cdr (assoc q '(("" 4 7 12) ("m" 3 7 12) ("m7" 3 7 10) ("m9" 3 7 14) ("maj7" 4 7 11) ("7" 4 7 10) ("7b9" 4 10 13) ("sus" 5 7 12) ("m6" 3 7 9) ("dim" 3 6 9) ("add9" 4 7 14) ("mM7" 3 7 11)) :test 'string=)))))
;;; ---- transformations ----
(defun shift (part beats) (mapcar (lambda (n) (cons (+ (first n) beats) (rest n))) part))
(defun transpose (part st) (mapcar (lambda (n) (list (first n) (second n) (+ st (third n)) (fourth n))) part))
(defun loud (part k) (mapcar (lambda (n) (list (first n) (second n) (third n) (* k (fourth n)))) part))
(defun thin (part keep) (remove-if (lambda (n) (declare (ignore n)) (> (rnd 0 1) keep)) part))
(defun stretch (part k) (mapcar (lambda (n) (list (* k (first n)) (* k (second n)) (third n) (fourth n))) part))
(defun retro (part len) (sort (mapcar (lambda (n) (list (- len (first n) (second n)) (second n) (third n) (fourth n))) part) '< :key 'first))
(defun euclid (k n &optional (rot 0)) (loop for i below n collect (< (mod (* (+ i rot) k) n) k)))
(defun tones (ch lo n) (let ((r (+ (first ch) (* 12 (floor (- lo (first ch)) 12)))) out) ; n ascending chord tones from lo upward
  (loop for oct from 0 while (< (length out) n) do (dolist (i (cons 0 (rest ch))) (let ((m (+ r (* 12 oct) i))) (when (>= m lo) (pushnew m out)))))
  (subseq (sort out '<) 0 n)))
(defparameter *cues* nil)
(defstruct cue id name bpm meter bars chords parts)
(defun expand (names bars) (let ((c (mapcar 'chord (split names)))) (loop for i below bars collect (nth (mod (floor (* i (length c)) bars) (length c)) c))))
(defmacro bars-do ((b ch t0) cue &body body) `(loop for ,b below (cue-bars ,cue) for ,ch in (cue-chords ,cue) for ,t0 = (* ,b (cue-meter ,cue)) append (locally (declare (ignorable ,b ,ch ,t0)) ,@body)))
(defun arp (cue pattern step lo &key (len .8) (vel .6) (from 0) (count 6))      ; pattern: indexes into the chord, may be any length (polymeter)
  (let ((i -1)) (bars-do (b ch t0) cue (when (>= b from) (let ((ts (tones ch lo count)))
     (loop for x from 0d0 below (cue-meter cue) by step do (incf i) when (nth (mod i (length pattern)) pattern)
           collect (list (+ t0 x) (* step len) (nth (mod (nth (mod i (length pattern)) pattern) count) ts) (* vel (if (zerop (mod i 4)) 1 .78) (rnd .9 1.05)))))))))
(defun hits (cue id grid step vel &key (from 0) (prob 1))                        ; grid: t/nil list, loops over the bar
  (bars-do (b ch t0) cue (when (>= b from) (loop for g in grid for x from 0d0 by step while (< x (cue-meter cue)) when (and g (< (rnd 0 1) prob)) collect (list (+ t0 x) .2 id (* vel (rnd .88 1.06)))))))
(defun bassline (cue grid step lo &key (vel .8) (len .85) (oct nil) (from 0))
  (bars-do (b ch t0) cue (when (>= b from) (let ((r (first (tones ch lo 1)))) (loop for n from 0 for g in grid for x from 0d0 by step while (< x (cue-meter cue)) when g collect (list (+ t0 x) (* step len) (+ r (if (and oct (oddp n)) 12 0) (if (numberp g) g 0)) (* vel (rnd .92 1.04))))))))
(defun defcue (id name bpm meter chords fn &optional (bars 32))
  (let ((c (make-cue :id id :name name :bpm bpm :meter meter :bars bars))) (setf (cue-chords c) (expand chords bars)) (setf (cue-parts c) (funcall fn c)) (push c *cues*)))
(defun x (s) (loop for ch across s collect (case ch (#\. nil) (#\x t) (t (digit-char-p ch 16)))))

;;; ---- the pieces -------------------------------------------------------------
;; 0. The Household: a music box that has been wound by somebody else. The melody falls a semitone short of home.
(defcue 0 "The Household" 72 3 "Dm Dm Bbmaj7 Bbmaj7 Gm Gm6 A7 A7b9 Dm F Ebmaj7 Ebmaj7 Gm Dm A7 Dm"
 (lambda (c) (let ((m (tune "D5:2 E5:1 F5:2 A5:1 D6:1.5 C#6:.5 A5:1 Bb5:3 G5:2 A5:1 Bb5:1 A5:1 G5:1 E5:1 F5:1 G5:1 C#5:3 D5:2 F5:1 A5:2 C6:1 G5:1.5 F5:.5 Eb5:1 Bb5:3 G5:1 Bb5:1 D6:1 A5:2 F5:1 E5:1 C#5:1 E5:1 D5:3")))
   (list :box (append m (shift (thin (transpose m -12) .8) 48)) :pluck (append (arp c '(0 2 3) 1d0 50 :len 1.6 :vel .45 :count 4) nil)
         :glass (shift (loud (stretch (subseq m 0 14) 1) .5) 48) :bow (bassline c '(t) 3d0 38 :vel .5 :len .98) :drums (append (hits c 37 (x "x..") 1d0 .35 :from 8) (hits c 36 (x "x..") 1d0 .3 :from 16))
         :bass (bassline c (x "x..") 1d0 26 :len 2.6 :vel .5 :from 8) :lead (shift (loud (transpose m 0) .5) 48) :arp (arp c '(0 1 2 3 2 1 4) .5d0 62 :vel .28 :from 16) :choir (bassline c '(t) 3d0 50 :len 1.0 :vel .5)))))
;; 1. Arsenic Green: four-on-the-floor heard through a wall, a two-bar hook, and a flat second that should not be there.
(defcue 1 "Arsenic Green" 100 4 "Am9 Am9 Fmaj7 Fmaj7 Dm7 Dm7 E7b9 E7 Am C Fmaj7 Bbmaj7 Dm7 F E7b9 E7"
 (lambda (c) (let* ((h (tune "E5:.75 E5:.75 A5:.5 B5:1 C6:1 B5:.5 A5:.5 E5:3 F5:.75 F5:.75 A5:.5 C6:1 E6:1 C6:1 A5:3 D6:.75 C6:.75 A5:.5 F5:2 A5:1 G5:1 F5:2 E5:1.5 F5:.5 G#5:1 B5:1 G#5:4")) (h2 (shift (transpose (thin h .85) 0) 64)))
   (list :lead (append h h2) :box (append (shift (retro (transpose h 0) 32) 32) (shift (retro h 32) 96)) :arp (arp c '(0 2 4 1 3 5 2) .25d0 57 :vel .42) :pluck (arp c '(0 nil 3 nil 5 4 nil 2 nil nil 1 nil) .5d0 52 :vel .5 :len 1.8)
         :bass (bassline c (x "x.xx.xx.") .5d0 33 :vel .85) :drums (append (hits c 36 (x "x.x.x.x.") .5d0 .95) (hits c 42 (x "xxxxxxxxxxxxxxxx") .25d0 .34 :prob .93) (hits c 46 (x ".x.x.x.x") .5d0 .30 :from 8) (hits c 39 (x "..x...x.") .5d0 .55 :from 4) (hits c 37 (loop for g in (euclid 5 16 3) collect g) .25d0 .22 :from 16))
         :glass (bassline c '(t) 4d0 64 :vel .4 :len 1.0) :bow (bassline c '(t) 4d0 45 :vel .4 :len 1.0) :choir (bassline c '(t) 4d0 57 :vel .5 :len 1.0)))))
;; 2. Twenty Inches: the nursery waltz, measured again and found shorter.
(defcue 2 "Twenty Inches" 92 3 "F#m D Bm C#7 F#m A D Gmaj7 Bm F#m C#7 C#7b9 F#m D Bm C#7"
 (lambda (c) (let* ((m (tune "C#5:1 F#5:1 G#5:1 A5:2 F#5:1 D5:1 F#5:1 B5:1 G#5:3 C#6:1 A5:1 F#5:1 E5:1 A5:1 C#6:1 D6:1.5 C#6:.5 A5:1 B5:3 D6:1 B5:1 F#5:1 A5:2 F#5:1 G#5:1 F5:1 G#5:1 C#5:3 F#5:1 C#5:1 A4:1 D5:2 F#5:1 B4:1 D5:1 F#5:1 E5:1 F5:1 G#5:1")))
   (list :box (append m (shift (loud (transpose m 12) .6) 48)) :arp (arp c '(0 3 2 4 1) .5d0 61 :vel .40) :pluck (arp c '(0 2 3) 1d0 54 :vel .5 :len 1.5 :count 4)
         :bass (bassline c (x "x..") 1d0 30 :vel .8 :len 1.4) :drums (append (hits c 36 (x "x..") 1d0 .8) (hits c 37 (x ".xx") 1d0 .45) (hits c 42 (x "x.xxx.") .5d0 .28) (hits c 39 (x "..x") 1d0 .28 :from 16))
         :lead (append (shift (loud m .8) 48)) :glass (shift (loud (transpose m -12) .5) 0) :bow (bassline c '(t) 3d0 42 :vel .4 :len 1.0) :choir (bassline c '(t) 3d0 54 :vel .55 :len 1.0)))))
;; 3. The Water Stair: slow, wide, half drowned. A cello that has not been told the tide is in.
(defcue 3 "The Water Stair" 84 4 "Cm9 Cm9 Abmaj7 Abmaj7 Fm9 Fm9 Cm Cm Eb Eb Abmaj7 Abmaj7 Dbmaj7 Dbmaj7 Gsus G7"
 (lambda (c) (let* ((m (tune "G4:3 Eb5:1 D5:2 C5:2 C5:3 G5:1 Eb5:4 Ab5:3 G5:1 F5:2 C5:2 Eb5:3 D5:1 C5:4 Bb5:3 G5:1 F5:2 Eb5:2 C6:3 Ab5:1 G5:4 F5:2 Ab5:2 C6:2 Db6:2 D5:4 B4:2 D5:2")))
   (list :bow (append (transpose m -12) (shift (transpose (thin m .9) -12) 64)) :glass (append (loud m .7) (shift m 64)) :arp (arp c '(0 nil 2 nil 4 nil 3 nil 5 nil 1) .5d0 60 :vel .36 :len 1.4) :pluck (arp c '(0 3 5 2 4 1 3) .75d0 55 :vel .45 :len 2)
         :bass (bassline c (x "x.....x.") .5d0 24 :vel .85 :len 3.2) :drums (append (hits c 36 (x "x....x..") .5d0 .85) (hits c 38 (x "....x...") .5d0 .5 :from 4) (hits c 42 (loop for g in (euclid 7 16) collect g) .25d0 .2 :from 8))
         :box (shift (retro m 64) 64) :lead (shift (loud m .55) 64) :choir (bassline c '(t) 4d0 48 :vel .6 :len 1.0)))))
;; 4. Plaster: tapping. Then the tapping answers.
(defcue 4 "Plaster" 108 4 "Em Em Fmaj7 Em Em Am Fmaj7 B7 Em G Fmaj7 Am C Fmaj7 B7 B7b9"
 (lambda (c) (let* ((m (tune "B4:.5 E5:.5 F5:1 E5:2 B4:.5 E5:.5 G5:1 F5:2 A5:1.5 G5:.5 F5:1 C5:1 E5:4 B4:.5 E5:.5 G5:1 B5:2 C6:1 B5:1 A5:2 F5:1.5 E5:.5 C5:2 D#5:1 F#5:1 B5:2")))
   (list :pluck (append m (shift (transpose m 12) 32) (shift m 64) (shift (retro m 32) 96)) :arp (arp c '(0 1 nil 3 0 nil 2) .25d0 52 :vel .36) :box (shift (loud (transpose m 12) .6) 64)
         :bass (bassline c (x "x..x..x.") .5d0 28 :vel .9) :drums (append (hits c 36 (x "x..x..x...x.....") .25d0 .9) (hits c 37 (loop for g in (euclid 5 16) collect g) .25d0 .5) (hits c 37 (loop for g in (euclid 7 16 5) collect g) .25d0 .3 :from 16) (hits c 38 (x "....x.......x...") .25d0 .5 :from 8) (hits c 42 (x "..x...x...x...x.") .25d0 .3))
         :lead (shift (loud (transpose m 0) .7) 64) :glass (bassline c '(t) 4d0 59 :vel .4 :len 1.0) :bow (bassline c '(t) 4d0 40 :vel .5 :len 1.0) :choir (bassline c '(t) 4d0 52 :vel .6 :len 1.0)))))
;; 5. Down the Well: hard, fast, acid and chip; the hook climbs and the floor does not arrive.
(defcue 5 "Down the Well" 138 4 "Fm Fm Dbmaj7 Eb Fm Ab Bbm C7 Fm Fm Gbmaj7 Gbmaj7 Bbm Db C7 C7b9"
 (lambda (c) (let* ((m (tune "C5:.5 F5:.5 G5:.5 Ab5:1 G5:.5 F5:1 C5:.5 F5:.5 Ab5:.5 C6:1.5 Bb5:1 Ab5:.5 F5:.5 Ab5:.5 Db6:1 C6:.5 Ab5:1 G5:.5 Bb5:.5 Eb6:.5 G5:2.5 C6:.5 Ab5:.5 F5:.5 C6:1 Ab5:.5 F5:1 Eb5:.5 Ab5:.5 C6:.5 Eb6:1.5 C6:1 Db6:.5 Bb5:.5 F5:.5 Db6:1 Bb5:.5 F5:1 E5:.5 G5:.5 Bb5:.5 C6:2.5")))
   (list :lead (append m (shift m 32) (shift (transpose m 0) 64) (shift (transpose (thin m .9) 12) 96)) :arp (arp c '(0 3 1 4 2 5 3 1) .25d0 65 :vel .5) :pluck (arp c '(5 nil 4 nil nil 3 nil 2 nil nil 1 nil) .25d0 60 :vel .5)
         :bass (bassline c (x ".xxx.xxx.xxx.xxx") .25d0 29 :vel .9 :len .7) :acid (bassline c '(0 nil 12 0 3 nil 0 10 0 12 nil 7 0 nil 13 12) .25d0 41 :vel .8 :len .9 :from 8)
         :drums (append (hits c 36 (x "x...x...x...x...") .25d0 1.0) (hits c 46 (x "..x...x...x...x.") .25d0 .5) (hits c 42 (x "xxxxxxxxxxxxxxxx") .25d0 .32) (hits c 39 (x "....x.......x...") .25d0 .75) (hits c 38 (loop for g in (euclid 3 16 2) collect g) .25d0 .28 :from 16))
         :box (shift (loud (transpose (stretch (subseq m 0 24) 2) 0) .5) 64) :glass (bassline c '(t) 4d0 65 :vel .4 :len 1.0) :bow (bassline c '(t) 4d0 41 :vel .4 :len 1.0) :choir (bassline c '(t) 4d0 53 :vel .7 :len 1.0)))))
;; 6. The Long Gallery: the endless one, so its phrases are of three, four and five bars and never quite meet.
(defcue 6 "The Long Gallery" 112 4 "G Asus Bm9 F#m7 G D Em7 F#7 Bm9 Bm9 Gmaj7 A Cmaj7 Cmaj7 F#7 F#7b9"
 (lambda (c) (let* ((m (tune "B4:1 D5:.5 F#5:1.5 E5:1 E5:1 D5:.5 A5:2.5 F#5:1 D5:.5 B4:.5 C#5:2 C#5:1.5 E5:.5 A5:2 B5:1 A5:.5 G5:1.5 D5:1 F#5:1 A5:1 D6:2 B5:1.5 G5:.5 E5:2 C#5:1 E5:1 A#4:2")))
   (list :lead (append m (shift m 64)) :box (append (shift (transpose m 12) 32) (shift (retro m 32) 96)) :arp (arp c '(0 2 3 5 4) .25d0 59 :vel .42) :pluck (arp c '(0 3 1 4 2 5 nil) .5d0 54 :vel .5 :len 2)
         :bass (bassline c (x "xxxxxxxx") .5d0 31 :vel .8 :oct t) :drums (append (hits c 36 (x "x...x...x...x...") .25d0 .9) (hits c 42 (x "xxxxxxxxxxxxxxxx") .25d0 .28 :prob .94) (hits c 46 (x "..x...x...x...x.") .25d0 .30 :from 8) (hits c 38 (x "....x.......x...") .25d0 .6) (hits c 37 (loop for g in (euclid 3 10) collect g) .25d0 .2))
         :glass (append (shift (loud m .5) 64)) :bow (bassline c '(t) 4d0 43 :vel .35 :len 1.0) :choir (bassline c '(t) 4d0 55 :vel .6 :len 1.0)))))
;; 7. He Does Not Like to Be Finished Around: the wardens.
(defcue 7 "Not to Be Finished Around" 126 4 "C#m C#m A A F#m F#m G#7 G#7b9 C#m E A Dmaj7 F#m Dmaj7 G#7 G#7b9"
 (lambda (c) (let* ((m (tune "G#4:.5 C#5:.5 E5:1 D#5:.5 C#5:1.5 G#4:.5 C#5:.5 G#5:1 F#5:.5 E5:1.5 A4:.5 C#5:.5 E5:1 A5:.5 G#5:1.5 E5:2 C#5:2 F#5:.5 A5:.5 C#6:1 B5:.5 A5:1.5 A5:.5 G#5:.5 F#5:1 C#5:2 B#4:1 D#5:1 F#5:1 A5:1 G#5:4")))
   (list :lead (append m (shift (transpose m 12) 32) (shift m 64) (shift (retro m 32) 96)) :arp (arp c '(0 1 2 0 1 3) .25d0 56 :vel .5) :pluck (arp c '(0 0 nil 0 nil 2 nil 1) .5d0 49 :vel .6)
         :bass (bassline c '(0 nil 0 0 nil 0 1 0) .5d0 25 :vel .95) :drums (append (hits c 36 (x "x..x..x.x..x..x.") .25d0 1.0) (hits c 38 (x "....x.......x...") .25d0 .85) (hits c 42 (x "x.xxx.xxx.xxx.xx") .25d0 .34) (hits c 45 (loop for g in (euclid 3 16 1) collect g) .25d0 .5 :from 8) (hits c 39 (x "............x..x") .25d0 .4 :from 16))
         :box (shift (loud (transpose m 12) .5) 64) :glass (bassline c '(t) 4d0 61 :vel .4 :len 1.0) :bow (bassline c (x "x.x.x.x.") .5d0 37 :vel .6 :len .7) :choir (bassline c '(t) 4d0 49 :vel .8 :len 1.0)))))
;; 8. A Good Likeness: the Household theme, slowed, in the major, which is worse.
(defcue 8 "A Good Likeness" 66 4 "Dm Bbmaj7 F C Gm Dm Asus A7 Dm Bbmaj7 F Ebmaj7 Gm Bbmaj7 A7 D"
 (lambda (c) (let* ((m (tune "D5:2 E5:1 F5:1 A5:3 D6:1 C6:2 A5:2 G5:4 Bb5:2 A5:1 G5:1 F5:3 E5:1 D5:2 E5:2 C#5:4 D5:2 E5:1 F5:1 A5:2 D6:2 C6:2 F6:2 Eb6:4 D6:2 Bb5:2 A5:2 G5:2 E5:2 G5:2 F#5:4")))
   (list :box m :pluck (arp c '(0 2 3 5 3 2) .5d0 50 :vel .45 :len 2.4) :bow (append (transpose m -12) nil) :glass (loud m .5) :arp (arp c '(0 3 5 4) .5d0 62 :vel .25 :from 8) :bass (bassline c '(t) 4d0 26 :vel .7 :len .95)
         :drums (append (hits c 36 (x "x...") 1d0 .5 :from 8) (hits c 37 (x "xxxx") 1d0 .25)) :lead (loud m .4) :choir (bassline c '(t) 4d0 50 :vel .7 :len 1.0))))
 16)

;;; ---- emit --------------------------------------------------------------------
(setf *cues* (nreverse *cues*))
(dolist (c *cues*)
  (let ((len (* (cue-bars c) (cue-meter c))))
    (loop for (part notes) on (cue-parts c) by #'cddr do
      (with-open-file (o (format nil "../../build/score/cue~D.~A.txt" (cue-id c) (string-downcase part)) :direction :output :if-exists :supersede)
        (dolist (n (sort (remove-if (lambda (n) (or (< (first n) 0) (>= (first n) len))) (copy-list notes)) '< :key 'first)) (format o "~,4F ~,4F ~D ~,3F~%" (first n) (second n) (third n) (min 1.0 (fourth n))))))
    (with-open-file (o (format nil "../../build/score/cue~D.chords" (cue-id c)) :direction :output :if-exists :supersede)
      (format o "~D ~D ~D~%" (cue-bpm c) (cue-meter c) (cue-bars c)) (dolist (ch (cue-chords c)) (format o "~{~D~^ ~}~%" ch)))))
(with-open-file (h "../../symbian/inc/scoredata.h" :direction :output :if-exists :supersede)
  (format h "// generated by src/lisp/score.lisp -- do not edit~%#ifndef __SCOREDATA_H__~%#define __SCOREDATA_H__~%~%const TReal32 KCueBpm[] = { ~{~D.f~^, ~} };~%const TInt KCueMeter[] = { ~{~D~^, ~} };~%const TInt KCueBars[] = { ~{~D~^, ~} };~%"
    (mapcar 'cue-bpm *cues*) (mapcar 'cue-meter *cues*) (mapcar 'cue-bars *cues*))
  (format h "// root | interval << 4 | interval << 8 | interval << 12~%const TInt KCueChords[][32] =~%	{~%")
  (dolist (c *cues*) (format h "	{ ~{0x~X~^, ~} },~%" (loop for ch in (cue-chords c) collect (+ (first ch) (ash (second ch) 4) (ash (third ch) 8) (ash (fourth ch) 12)))))
  (format h "	};~%~%#endif	// __SCOREDATA_H__~%"))
(format t "~{~A~%~}" (loop for c in *cues* collect (format nil "~D ~A: ~D parts, ~,1Fs" (cue-id c) (cue-name c) (/ (length (cue-parts c)) 2) (* 60.0 (/ (* (cue-bars c) (cue-meter c)) (cue-bpm c))))))
