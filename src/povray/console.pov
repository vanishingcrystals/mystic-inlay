// The console: one slab of stained oak with brass-lipped openings. Orthographic, one unit = one pixel of a 1600x900 screen.
#version 3.7;
global_settings { assumed_gamma 1 }
camera { orthographic location <0,0,-600> look_at 0 right 1600*x up 900*y }
light_source { <-900,1100,-1300> rgb <1.0,1.06,.98>*1.02 area_light <260,0,0>,<0,260,0>,5,5 adaptive 1 jitter }
light_source { <1100,-500,-700> rgb <.42,.27,.16> shadowless }
sphere { 0,9000 hollow no_image no_shadow pigment { gradient y color_map { [0 rgb <.02,.03,.02>] [1 rgb <.35,.42,.36>] } scale 18000 translate -9000*y } finish { emission 1 diffuse 0 } }
#macro P(X,Y) <X-800,450-Y,0> #end
#declare Oak = texture { pigment { wood turbulence .05 octaves 4 color_map { [0 rgb<.085,.040,.020>] [.45 rgb<.135,.064,.030>] [.55 rgb<.120,.055,.027>] [1 rgb<.050,.022,.012>] } scale 21 rotate <1.5,89,0> translate <0,340,30> } normal { wood .12 turbulence .08 scale 8 rotate <1.5,89,0> } finish { diffuse .75 specular .3 roughness .025 reflection { .0,.08 } } }
#declare Dark = texture { pigment { rgb<.018,.017,.014> } normal { granite .10 scale 5 } finish { diffuse .6 specular .12 roughness .05 } }
#declare Brass = texture { pigment { bozo color_map { [0 rgb<.40,.27,.095>] [.6 rgb<.30,.20,.075>] [1 rgb<.12,.12,.07>] } scale 38 turbulence .8 } normal { granite .10 scale 14 } finish { diffuse .42 specular .9 roughness .018 metallic reflection { .16 metallic } } }
#macro Hole(X0,Y0,X1,Y1,R) union { box{<X0-800+R,450-Y1,-100><X1-800-R,450-Y0,100>} box{<X0-800,450-Y1+R,-100><X1-800,450-Y0-R,100>} cylinder{P(X0+R,Y0+R)-100*z,P(X0+R,Y0+R)+100*z,R} cylinder{P(X1-R,Y0+R)-100*z,P(X1-R,Y0+R)+100*z,R} cylinder{P(X0+R,Y1-R)-100*z,P(X0+R,Y1-R)+100*z,R} cylinder{P(X1-R,Y1-R)-100*z,P(X1-R,Y1-R)+100*z,R} } #end
#macro Lip(X0,Y0,X1,Y1,R,W) union { cylinder{P(X0+R,Y0),P(X1-R,Y0),W} cylinder{P(X0+R,Y1),P(X1-R,Y1),W} cylinder{P(X0,Y0+R),P(X0,Y1-R),W} cylinder{P(X1,Y0+R),P(X1,Y1-R),W}
  intersection{ torus{R,W rotate 90*x} box{<-99,0,-99><0,99,99>} translate P(X0+R,Y0+R)} intersection{ torus{R,W rotate 90*x} box{<0,0,-99><99,99,99>} translate P(X1-R,Y0+R)}
  intersection{ torus{R,W rotate 90*x} box{<-99,-99,-99><0,0,99>} translate P(X0+R,Y1-R)} intersection{ torus{R,W rotate 90*x} box{<0,-99,-99><99,0,99>} translate P(X1-R,Y1-R)} translate -13*z texture{Brass} } #end
#macro Scroll(C,SX,SY,S) union { // briar scroll with a seed-stone, one per corner
  sphere_sweep{ b_spline 9 <4,-4,0>,5 <8,-6,-4>,5 <34,-5,-9>,5 <62,-12,-8>,4.4 <74,-30,-8>,3.6 <60,-42,-8>,3 <46,-32,-9>,2.4 <52,-22,-10>,2 <58,-24,-10>,1.6 }
  sphere_sweep{ b_spline 9 <4,-4,0>,5 <6,-8,-4>,5 <5,-34,-9>,5 <12,-62,-8>,4.4 <30,-74,-8>,3.6 <42,-60,-8>,3 <32,-46,-9>,2.4 <22,-52,-10>,2 <24,-58,-10>,1.6 }
  sphere_sweep{ b_spline 6 <30,-6,-9>,3 <42,-2,-10>,3.2 <70,6,-8>,3 <98,1,-6>,2 <112,-5,-5>,1.1 <120,-8,-5>,.6 } sphere_sweep{ b_spline 6 <6,-30,-9>,3 <2,-42,-10>,3.2 <-6,-70,-8>,3 <-1,-98,-6>,2 <5,-112,-5>,1.1 <8,-120,-5>,.6 }
  cone{<48,-9,-8>,3,<56,-1,-18>,.3} cone{<9,-48,-8>,3,<1,-56,-18>,.3} cone{<80,3,-8>,2.4,<86,11,-15>,.3} cone{<-3,-80,-8>,2.4,<-11,-86,-15>,.3}
  sphere{<17,-17,-6>,17 scale<1,1,.7>} texture{Brass}
  scale S scale <SX,SY,1> translate C }
  sphere{0,10.5*S scale<1,1,.8> translate C+<SX*17*S,-SY*17*S,-16*S> pigment{rgb<.02,.16,.085>} finish{specular 1 roughness .003 phong .6 phong_size 60 diffuse .5 emission .10 reflection{.05,.5}} } #end
#macro Rivet(X,Y) sphere{P(X,Y)-12*z,4.6 scale 1 texture{Brass}} #end
difference {
  box { <-801,-451,-12><801,451,30> }
  Hole(28,28,1240,664,14) Hole(28,708,1240,872,14) Hole(1276,708,1572,872,14) Hole(1276,28,1572,190,12)
  Hole(1276,204,1572,318,12)
  Hole(1276,334,1418,450,12) Hole(1430,334,1572,450,12) Hole(1276,462,1418,578,12) Hole(1430,462,1572,578,12)
  Hole(1276,592,1418,694,12) Hole(1430,592,1572,694,12)
  // chisel lines along the slab
  #local I=0; #while (I<2) cylinder{P(1258+I*0,20),P(1258,880),3 translate -13*z} cylinder{P(20,686),P(1244,686),3 translate -13*z} #local I=I+1; #end
  texture { Oak }
}
// recess floors (the board opening stays empty: the game draws the room there)
box{<1276-800,450-880,9><1580-800,450-20,11> texture{Dark}}
box{<20-800,450-880,9><1248-800,450-700,11> texture{ pigment{ rgb <.040,.032,.025> } normal{ granite .12 scale 9 } finish{ diffuse .7 specular .12 roughness .06 } } }
Lip(28,28,1240,664,14,8) Lip(28,708,1240,872,14,6) Lip(1276,708,1572,872,14,6) Lip(1276,28,1572,190,12,5) Lip(1276,204,1572,318,12,4)
Lip(1276,334,1418,450,12,4) Lip(1430,334,1572,450,12,4) Lip(1276,462,1418,578,12,4) Lip(1430,462,1572,578,12,4) Lip(1276,592,1418,694,12,4) Lip(1430,592,1572,694,12,4)
Scroll(P(16,16),1,1,1) Scroll(P(1252,16),-1,1,1) Scroll(P(16,676),1,-1,1) Scroll(P(1252,676),-1,-1,1)
#local I=0; #while (I<5) Rivet(1258,120+I*165) #local I=I+1; #end
