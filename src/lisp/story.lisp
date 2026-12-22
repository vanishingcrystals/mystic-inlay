;;;; The commission: 28 panels on 4 walls, and the grammar the endless gallery speaks with.
;;;; WALL 1 -- THE GREEN ROOM
(defpanel "Lamp" :wall 0 :lost "A light that was left on"
 :figure (tp -1 0 1 0 .5 1 1.5 3 .5 5 0 6 -.5 5 -1.5 3 -.5 1)
 :before "Thank you for coming at such short notice. The panels in the green room have lost their stones. They will be brought to you on the belt. Please begin with the lamp."
 :after "The lamp is very like. We understand your mother kept one in the window. She did not say who for.")
(defpanel "Kettle" :wall 0 :lost "Something that called you" :relics 1
 :figure (uni (tp -2 0 2 0 3 2 2 4 -2 4 -3 2) (tp -1 4 1 4 .5 5 -.5 5) (tp 2.5 1 3.5 1 5 4 4 4) (cut (tp -2 4 2 4 3 6 2 8 -2 8 -3 6) (tp -1 4 1 4 2 6 1.5 7 -1.5 7 -2 6)))
 :before "You will find that the stones are warm. This is only the stove beneath the floor."
 :after "There is no stove beneath the floor. We apologise for the error.")
(defpanel "Key" :wall 0 :lost "A small cold shape" :relics 1
 :figure (uni (cut (hx 0 10 2) (hx 0 10 1)) (tp -1 8 0 8 -4 0 -5 0) (tp -4 0 -2 0 -1.5 1 -3.5 1) (tp -3 2 -1 2 -.5 3 -2.5 3))
 :before "The key is for the front door, which is why we would like it finished today."
 :after "Thank you. You will not need to trouble with the door now.")
(defpanel "Chair" :wall 0 :lost "Where someone sat" :relics 2
 :figure (uni (tp -3 4 3 4 3.5 5 -3.5 5) (tp -4 0 -3 0 -1 4 -2 4) (tp 3 0 4 0 2 4 1 4) (tp -3.5 5 -1.5 5 -4 10 -6 10))
 :before "One chair. The last inlayer set it facing the wall. Please use your own judgement."
 :after "You have also set it facing the wall. We find that everybody does.")
(defpanel "Moth" :wall 0 :lost "It wanted the light" :relics 2
 :figure (grow (both (tp 0 1 .6 2 1 6 .6 9 0 10) (tp .5 5 3 9.5 7 11 8 9 6.5 5.5 3.5 4.5) (tp .5 5 3.5 4.6 5 3 4 0 2.5 0 1 3)
               (cap .4 (* 10 +h+) 2.2 (* 12.4 +h+) .42)) 0.68)
 :before "Please do not mind the wallpaper. The pattern repeats every twenty-one inches."
 :after "Somebody has measured. It is twenty inches now.")
(defpanel "The Stairwell" :wall 0 :kind :well :lost "Eleven steps"
 :before "Some of the stones have gone down the stairwell, and things have been coming up after them. Drop your stones to the bottom and close each ring as far down as you can reach."
 :after "We counted eleven steps going down. We would rather you did not count them coming up.")
(defpanel "The House on Marl Street" :wall 0 :warden 1 :lost "Five windows" :relics 2
 :figure (cut (uni (box -4 0 4 (* 6 +h+)) (tp -5 6 5 6 3 10 -3 10) (tp 2 9.9 3 9.9 3.5 11 1.5 11)) (hx -2 4 1) (hx 2 4 1) (hx -2.5 1 1) (hx 2.5 1 1) (hx 0 8 1))
 :then (uni (hx -2 4 1) (hx 2 4 1) (hx 0 8 1))
 :then-note "The windows are filling in. Carry on, please."
 :before "Four windows. The Lodger will be sitting with you while you work. He does not like to be finished around, so expect him to interfere."
 :after "You have set five windows. We went outside to look, and there are five.")
;;;; WALL 2 -- THE NURSERY
(defpanel "Rabbit" :wall 1 :lattice :sqr :lost "It had a name" :relics 1
 :figure (cut (uni (box -4 0 3 5) (box 0 4 5 8) (box 1 8 2 12) (box 3 8 4 12) (box -5 2 -4 4) (box 3 0 5 1) (box -4 0 -1 1)) (box 3 6 4 7))
 :before "The nursery has been shut since the autumn. Which autumn is not recorded."
 :after "It was a toy. You called it something. Do you still have the word?")
(defpanel "Kite" :wall 1 :lost "Somebody let go" :relics 1
 :figure (grow (uni (tp 0 5 3.5 11 0 16 -3.5 11) (cap 0 (* 5 +h+) -1.6 (* 3 +h+) .45) (cap -1.6 (* 3 +h+) .6 (* 1 +h+) .45) (cap .6 (* 1 +h+) -1.4 (* -1 +h+) .45)
              (tp -3.6 2 -1.6 3 -3.6 4) (tp .2 3.4 -1.6 3 .2 2.2) (tp 2.4 0 .6 1 2.6 2) ) 0.86)
 :before "A paper kite, red in the original. We have no red. Use what comes."
 :after "The string is not part of the picture. Please stop looking for who is holding it.")
(defpanel "Cradle" :wall 1 :lost "It has stopped" :relics 2
 :figure (uni (tp -3 2 3 2 5 6 -5 6) (tp -5 6 -1 6 -2 8 -3 10 -5 10 -6 8) (tp -4 0 4 0 5 2 4 2 3.5 1 -3.5 1 -4 2 -5 2) (tp -2.5 1 -1.5 1 -1 2 -2 2) (tp 1.5 1 2.5 1 2 2 1 2))
 :before "Please work quietly in this room."
 :after "Thank you. It has stopped.")
(defpanel "Music Box" :wall 1 :lattice :sqr :lost "Nineteen notes" :relics 2
 :figure (cut (uni (box -5 0 5 5) (box -1 5 1 6) (box -3 6 3 7) (box -2 7 2 8) (box -1 8 1 10) (box -3 9 3 10) (box -1 11 1 12) (box -1 10 1 11) (box 5 2 7 3) (box 6 2 7 5)) (box -3 2 3 3))
 :then (box -3 2 3 3)
 :then-note "There is a drawer. It was not in the drawing."
 :before "If the music keeps time with your hands, that is a property of the room. Set stones on the beat and it will thank you."
 :after "There are eighteen notes on the comb. You have been humming nineteen.")
(defpanel "Paper Boat" :wall 1 :lost "You folded these" :relics 2
 :figure (grow (uni (tp -4 0 4 0 7.5 5 2 4 -2 4 -7.5 5) (tp -3 4 3 4 0 11) (tp -7 -1.02 7 -1.02 6 0 -6 0)) 0.76)
 :before "The panel is damp. Press each stone until it stops pushing back."
 :after "You folded these for somebody. We have her down as a sister. Please correct us if you are able.")
(defpanel "The Drain" :wall 1 :kind :well :lost "The water has gone"
 :before "The bath has been run. We do not know by whom. The stones went down with the water."
 :after "The water has gone. What was holding the plug was not a hand.")
(defpanel "Doll" :wall 1 :warden 2 :lost "Her face, as you remember it" :relics 2
 :figure (cut (both (hx 0 12 2) (tp -1 10 1 10 4 4 -4 4) (tp 1.5 9 4.5 9 4 8 2 8) (tp 1 4 2 4 3 2 2 2) (hx 2 14 1)) (tp .5 11 1 12 .5 13 0 12) (tp -.5 11 0 12 -.5 13 -1 12))
 :then (uni (tp .5 11 1 12 .5 13 0 12) (tp -.5 11 0 12 -.5 13 -1 12))
 :then-note "She would like her eyes now."
 :before "The Nurse will see that you are not disturbed. She counts the stones, and she expects them all to be there."
 :after "The face came out as you remember it. The Nurse has taken it down to compare.")
;;;; WALL 3 -- THE WATER STAIR
(defpanel "Fish" :wall 2 :lost "There was a pond" :relics 2
 :figure (grow (cut (uni (ell -1 5 5.6 3.1) (tp 3.6 5.8 8 10.5 7 5.8 8 1 ) (tp -2 8.5 2.6 8.5 1.6 11 -1 10.4) (tp -1 3 1.8 3 1.4 .6)) (disc -4 5.7 .55)) 0.8)
 :before "The lower stair is under water until the spring. The belt runs beneath it, and the stones come up clean."
 :after "There was a pond at your school. It is not on the plans any more either.")
(defpanel "Clock" :wall 2 :lattice :rnd :sectors 24 :rings 6 :lost "Eleven minutes" :relics 1
 :figure (lambda (a b) (or (= b 5) (and (= b 4) (zerop (mod a 2))) (and (<= 0 b 4) (<= 5 a 6)) (and (<= 0 b 2) (<= 13 a 14)) (= b 0)))
 :then (lambda (a b) (or (= b 4) (and (= b 3) (<= 7 a 12))))
 :then-note "It has moved on. So must you."
 :before "This panel is round, and it turns a little. It is still going. Work with it."
 :after "It lost eleven minutes while you had it open. We have taken them from you, as is usual.")
(defpanel "Umbrella" :wall 2 :lost "A visitor who did not go" :relics 2
 :figure (uni (grow (cut (disc 0 6.6 6.3) (box -9 -9 9 6.3) (disc -4.2 6.2 1.15) (disc 0 6.2 1.15) (disc 4.2 6.2 1.15)) .84) (tp 0 6 1 6 -2 0 -3 0) (tp -.5 7 1.5 7 1 6 0 6) (tp -4.5 -1 -2.5 -1 -2 0 -5 0) (tp -5 0 -4 0 -4.5 1) (hx 0 13 1))
 :before "Left in the hall by a visitor who did not go."
 :after "It was your father's. You did not know that this morning, and you do not know it now.")
(defpanel "Rose Window" :wall 2 :lattice :rnd :sectors 24 :rings 7 :lost "What came up" :relics 2
 :figure (lambda (a b) (let ((m (mod a 4))) (case b (0 t) (1 (member m '(0 1))) (2 (member m '(0 1))) (3 t) (4 (member m '(2 3))) (5 (member m '(1 2 3))) (6 t))))
 :before "The glass was taken out in the war and buried for safety. This is what came up."
 :after "The light through it falls the wrong way. Please do not stand in it.")
(defpanel "Swan" :wall 2 :lost "Her notes, in your hand" :relics 2
 :figure (grow (uni (cut (ell 1.2 2.6 5.6 2.8) (box -9 -9 9 .2)) (tp 3 4 8 8 6 3) (tp -1 5 3.5 9.4 5 5) (cap -3.6 3 -4.4 6 .8) (cap -4.4 6 -2.6 8.6 .75) (cap -2.6 8.6 -3.4 10.6 .8) (cap -3.4 10.6 -5 10.3 .8) (tp -5 11 -7.4 10.6 -5.4 12.6)) 0.84)
 :before "You asked about the last inlayer. Her notes are in the drawer, in your handwriting."
 :after "Your notes are in the drawer.")
(defpanel "The Cistern" :wall 2 :kind :well :lost "The lid"
 :before "You have been very good about the stairs. There is one more flight, below the last."
 :after "We have closed the lid. Please ignore the lid.")
(defpanel "Bell" :wall 2 :warden 3 :lost "It rang in your hand" :relics 2
 :figure (uni (tp -5.5 1 5.5 1 6 2 -6 2) (tp -4 2 4 2 3 4 2.5 9 2 10 1 12 -1 12 -2 10 -2.5 9 -3 4) (cut (hx 0 14 2) (hx 0 14 1)) (hx 0 0 1))
 :then (grow (uni (tp 7 6 9.4 7.4 9.4 9 7 7.6) (tp -7 6 -9.4 7.4 -9.4 9 -7 7.6) (tp 6.4 9.6 8.6 11.6 7.8 13 6 11) (tp -6.4 9.6 -8.6 11.6 -7.8 13 -6 11)) 0.8)
 :then-note "It is ringing. Set that as well."
 :before "The Tide comes in at four. If stones go missing, let them go. It brings them back, although not to the same place."
 :after "It rang once, in your hand. Everybody in the house sat up.")
;;;; WALL 4 -- THE PLASTER
(defpanel "Hand" :wall 3 :lost "Count yours" :relics 2
 :figure (grow (uni (tp -3 0 2.4 0 3.2 7 -3.2 7) (cap -2.6 5.6 -3.4 10.2 .74) (cap -.8 6 -1 11.8 .78) (cap 1 6 1.4 11.2 .76) (cap 2.6 5.6 3.7 9.4 .68) (cap 2.2 1.8 5.6 5 .82)) 0.88)
 :before "The paper is down, and this is the wall itself. We cannot supply the pictures from here. Please use your own."
 :after "Five fingers, thank you. Would you count yours.")
(defpanel "Eye" :wall 3 :lattice :rnd :sectors 28 :rings 7 :lost "It was only resting on you" :relics 2
 :figure (lambda (a b) (let* ((q (mod (+ a 7) 14)) (d (min q (- 14 q))) (lim (case d (0 7) (1 7) (2 6) (3 5) (t 4)))) (and (< b lim) (not (= b 1)))))
 :then (lambda (a b) (declare (ignore a)) (= b 1))
 :then-note "It would like the dark part last."
 :before "It will follow your work with interest. Set the white first."
 :after "It has closed. It was only resting on you.")
(defpanel "Door" :wall 3 :lattice :sqr :lost "It opens outward" :relics 2
 :figure (cut (uni (box -4 0 4 13) (box -5 0 5 1)) (box -3 7 -1 11) (box 1 7 3 11) (box -3 2 -1 5) (box 1 2 3 5))
 :then (uni (box -3 7 -1 11) (box 1 7 3 11))
 :then-note "Somebody has put the light on, on the other side."
 :before "This door is not on the plans. It has been knocked on from the other side for eleven years, always politely."
 :after "You may stop holding it now. It opens outward.")
(defpanel "Tooth" :wall 3 :lost "That is where ours went too" :relics 1
 :figure (grow (cut (uni (ell 0 8 4.3 3.4) (both (tp 0 8 4.2 8 3.6 4 2.4 0 1.5 0 .6 4.5 0 5))) (disc 0 12 2.3)) .8)
 :before "A small panel. You will know where it goes."
 :after "That is where ours went too.")
(defpanel "Somebody, From Behind" :wall 3 :lost "They have turned around" :relics 2
 :figure (grow (uni (disc 0 10.6 2.55) (tp -1 8 1 8 1 10 -1 10) (both (tp 0 0 6 0 6 5 5 7.6 2 9 0 9))) 0.78)
 :before "Please do not ask them to turn around. They have been told the same about you."
 :after "They turned around as you set the last stone. You were looking at the belt.")
(defpanel "The Throat" :wall 3 :kind :well :lost "In rather than down"
 :before "The stairwell again. You will find it narrower, and you will find that it swallows."
 :after "That was the last of the stairs. From here the house goes in rather than down.")
(defpanel "You" :wall 3 :warden 4 :lost "A good likeness" :relics 0
 :figure (cut (both (disc 0 14 1.95) (tp 0 7 1.9 7 2.6 13.6 0 13.9) (cap 2.1 10.5 4.6 6.6 .66) (cap 4.6 6.6 4.2 3.4 .6) (tp .15 0 1.8 0 2 7.4 .15 7.4) (tp .15 -1 2.6 -1 1.8 0 .15 0))
              (disc 0 9.9 .9))
 :then (disc 0 9.9 .9)
 :then-note "One stone left. It is the warm one. You may set it, or you may drop it."
 :before "This is the last panel, and the only one we commissioned. The others were practice, and payment. It is a good likeness already. Set the final stone and you may stop."
 :after "")

;;;; ---- the voice of the long gallery ----
(defparameter *grammar* '(
 (open "The next panel was here when we arrived." "This one was delivered without a crate." "We do not have this one in the inventory." "Please take your time. There is a great deal of it."
  "The corridor is longer today. We have moved the lamp to keep up." "This panel was finished yesterday. It has come undone." "Your supper is outside the last door but one."
  "This was found behind the previous panel." "The stones for this one asked for you." "Nobody has claimed this." "We have had to add a wall." "You signed for this one already."
  "The paper has started to match." "This is the same panel as before. Please notice what has changed." "We are nearly at the end. We have been nearly at the end since the spring.")
 (close "Thank you. It has been hung." "Received with thanks. It is still wet." "That one will be missed." "We have put it with the others. They moved up." "It looked at the door the whole time."
  "Very like. Very like." "We had it the other way up. Yours is better." "Somebody is crying in the next room, so you must have got it right." "Entered in the book under your name, twice."
  "The floor has settled. That is usual." "We will not be keeping that one near the children." "Noted. You did not blink.")
 (ask "What did you see?" "Before we hang it: what was it?" "For the label, please. What did you make?" "The book requires a description." "Quickly, before it dries. What was it?")
 (seen "a moth" "two women, talking" "a pelvis" "my own coat" "a map of the garden" "two animals eating" "a lampshade" "someone bowing" "a spill" "the inside of a mouth" "lungs" "a mask, from behind"
  "roots" "a dress on a line" "the dog" "a keyhole" "hands, folded" "a crowd" "the ceiling at home" "nothing" "a bird that hit the window" "a stair" "my handwriting" "a face I should know"
  "a boat, underneath" "wallpaper" "twins" "an open book" "smoke" "a beetle")
 (adj "Second" "Late" "Damp" "Borrowed" "Unsigned" "Patient" "Folded" "Quiet" "Left-Handed" "Spare" "Nearly" "Swept" "Overheard" "Unfinished" "Polite" "Returned" "Lower" "Counted" "Upright" "Lukewarm")
 (noun "Aunt" "Corridor" "Supper" "Window" "Portrait" "Congregation" "Orchard" "Visitor" "Handkerchief" "Staircase" "Choir" "Winter" "Neighbour" "Bouquet" "Animal" "Alphabet" "Harvest" "Twin" "Parlour" "Mirror")
 (hint "The stones know where they go." "Breathe with the grid." "Listen for the beat. It is under the floor." "Do not count the wallpaper." "Somebody has been turning the stones over." "Set same beside same and the vein will light." "You can put a stone in your palm. It will keep.")))
