// The five rooms of the house on Marl Street. ROOM = 1..5, BAD = 0 (as commissioned) or 1 (as it is).
#version 3.7;
#include "colors.inc"
#include "woods.inc"
#ifndef (ROOM) #declare ROOM=1; #end
#ifndef (BAD) #declare BAD=0; #end
global_settings { assumed_gamma 1.0 max_trace_level 6
  radiosity { pretrace_start .08 pretrace_end .02 count 60 nearest_count 6 error_bound .7 recursion_limit 2 low_error_factor .6 gray_threshold .1 brightness .9 } }
#declare S1 = seed(41);
camera { location <0,0,(ROOM=5?-13:-23)> look_at <0,0,0> right x*1.905 up y angle (ROOM=5?56:51.5) }
#macro Paper(N)
  #if (N=3 | N=4) #end
  texture { pigment { image_map { ppm concat("wp",str(N,1,0), #if(BAD) "b" #else "a" #end ,".ppm") interpolate 2 } scale 2.15 }
            normal { granite .06 scale .6 } finish { diffuse .8 specular .05 roughness .1 } }
  texture { pigment { bozo turbulence .8 lambda 2.3 color_map { [0 rgbt<.10,.07,.03,.55>] [.42 rgbt<.2,.16,.08,.9>] [.6 rgbt 1] [1 rgbt 1] } scale <2.6,4,1> } finish { diffuse .6 } }
#end
#declare Oak = texture { pigment { wood turbulence .06 octaves 4 color_map { [0 rgb<.105,.052,.026>] [.5 rgb<.16,.08,.038>] [1 rgb<.07,.034,.018>] } scale .13 rotate <2,88,3> } normal { granite .05 scale .3 } finish { diffuse .7 specular .35 roughness .02 reflection { .01,.12 } } }
#declare Brass = texture { pigment { rgb<.42,.29,.11> } normal { granite .08 scale .2 } finish { diffuse .45 specular .8 roughness .02 metallic reflection { .12 metallic } } }
#declare Glass = material { texture { pigment { rgbf<.85,.92,.86,.92> } finish { specular .9 roughness .002 reflection { .04,.6 } } } interior { ior 1.35 } }
#macro Moulding(Y,H) union { box{<-14,Y,-.28><14,Y+H*.45,.1>} box{<-14,Y+H*.45,-.18><14,Y+H*.75,.1>} box{<-14,Y+H*.75,-.4><14,Y+H,.1>} cylinder{<-14,Y+H*.45,-.18><14,Y+H*.45,-.18>,.07} texture{Oak} } #end
#macro Wainscot(Y) union { box{<-14,-9,-.12><14,Y,.1>} #local I=-14; #while (I<14) box{<I+.15,-9,-.2><I+1.45,Y-.5,0>} #local I=I+1.75; #end texture{Oak} } Moulding(Y-.1,.42) #end
#macro Frame(P,W,H,Turned) union {
  difference { box{<-W-.22,-H-.22,-.32><W+.22,H+.22,-.02>} box{<-W,-H,-1><W,H,-.1>} texture{Brass} }
  #if (Turned) box{<-W,-H,-.2><W,H,-.1> pigment{rgb<.24,.17,.10>} normal{granite .3 scale .3}} cylinder{<-W,H*.5,-.24><W,H*.5,-.24>,.015 pigment{rgb .5}}
  #else box{<-W,-H,-.2><W,H,-.1> pigment{ bozo turbulence 1 color_map{[0 rgb<.03,.035,.03>][1 rgb<.12,.12,.09>]} scale .6 } finish{specular .4 roughness .01 reflection .05} }
    ellipse_() #end
  translate P } #end
#macro ellipse_() sphere{0,1 scale<.32,.42,.02> translate<0,.05,-.2> pigment{rgb<.30,.28,.22>}} sphere{0,1 scale<.55,.35,.02> translate<0,-.6,-.2> pigment{rgb<.16,.15,.12>}} #end
// a person, as a shape only
#macro Person(T) blob { threshold .5 sphere{<0,1.62,0>,.42,1.3} sphere{<0,1.42,0>,.3,.8} cylinder{<-.34,1.02,0><.34,1.02,0>,.42,1.1} cylinder{<0,1.0,0><0,.1,0>,.52,1.2} cylinder{<-.44,1,0><-.52,.12,.02>,.2,1} cylinder{<.44,1,0><.52,.12,.02>,.2,1} cylinder{<-.17,.2,0><-.2,-1.2,0>,.3,1.1} cylinder{<.17,.2,0><.2,-1.2,0>,.3,1.1} texture{T} } #end
#declare Shade = texture { pigment { rgb .004 } finish { diffuse .15 } }
// window light: sun through a four-pane sash
#macro Sash(P,L,C) light_source { P C spotlight point_at L radius 9 falloff 15 tightness 2 area_light <.5,0,0>,<0,.5,0>,4,4 adaptive 1 jitter
  projected_through { union { #local I=0; #while(I<2) #local J=0; #while(J<3) box{<-1.02+I*1.06,-1.55+J*1.06,0><-.06+I*1.06,-.6+J*1.06,.01>} #local J=J+1; #end #local I=I+1; #end scale .62
     translate vlength(P-L)*.38*z rotate <degrees(atan2((P-L).y,vlength(<(P-L).x,0,(P-L).z>)))*1,0,0> rotate y*degrees(atan2(-(P-L).x,-(P-L).z))*-1 translate P } } } #end
#macro Sconce(P,On) union { sphere{0,.28 scale<1,1,.4> texture{Brass}} cylinder{<0,0,-.1><0,-.1,-.75>,.045 texture{Brass}} cylinder{<0,-.1,-.75><0,.25,-.75>,.06 texture{Brass}}
  difference{ sphere{<0,.62,-.75>,.36} sphere{<0,.62,-.75>,.34} box{<-1,.85,-2><1,2,1>} material{Glass} no_shadow }
  #if (On) light_source{<0,.6,-.75> rgb<1,.68,.34>*1.5 fade_distance 1.7 fade_power 2 looks_like{ sphere{0,.1 scale<.7,1.7,.7> pigment{rgb<1,.75,.4>} finish{emission 3 diffuse 0}} } } #end translate P } #end

#if (ROOM=1)
  plane{ -z,0 Paper(1) }
  Wainscot(-4.35) Moulding(5.1,.4)
  Sconce(<-9.2,1.4,0>, 1-BAD*.0) Frame(<9.1,2.6,0>,.8,1.1,BAD) Frame(<9.6,-.9,0>,.55,.7,0) Frame(<-9.6,4.05,0>,.5,.45,BAD)
  #local L0=<-15,8.5,-17>; #local T0=<2.6,.1,0>;
  light_source{ L0 rgb<.62,.80,.70>*2.1 spotlight point_at T0 radius 12.5 falloff 13.5 area_light<.35,0,0>,<0,.35,0>,4,4 adaptive 1 jitter }
  union{ #local I=0; #while(I<3) box{<-1.5+I*1.42,-2.3,-.05><-1.34+I*1.42,2.3,.05>} #local I=I+1; #end #local I=0; #while(I<4) box{<-1.5,-2.3+I*1.48,-.05><1.5,-2.14+I*1.48,.05>} #local I=I+1; #end
    difference{ box{<-9,-9,-.05><9,9,.05>} box{<-1.45,-2.25,-1><1.45,2.25,1>} } pigment{rgb 0} no_image no_reflection translate L0+.5*(T0-L0) }
  #if (BAD) object{ Person(Shade) scale 1.12 translate L0+.62*(T0-L0)+<.35,-1.35,0> no_image no_reflection } #end
  light_source{<4,5,-14> rgb<.16,.2,.2> shadowless}
#end
#if (ROOM=2)
  plane{ -z,0 Paper(2) }
  Wainscot(-4.5) Moulding(5.2,.36)
  // height chart: pencil marks by the door frame
  #local I=0; #while (I< (BAD ? 22 : 9)) box{<-9.6,-3.9+I*.42+rand(S1)*.12,-.01><-9.6+.5+.35*rand(S1),0,0> pigment{rgb<.12,.07,.07>} translate 0 scale<1,1,1> clipped_by{box{<-20,-3.95+I*.42,-1><20,-3.95+I*.42+.05,1>}}} #local I=I+1; #end
  union{ box{<7.3,-1.35,-1.1><10.8,-1.2,0>} box{<7.6,-1.9,-.9><7.8,-1.3,0>} box{<10.3,-1.9,-.9><10.5,-1.3,0>} texture{Oak} }
  box{0,.62 rotate y*20 translate<7.7,-1.2,-.95> pigment{rgb<.48,.30,.12>}} box{0,.62 rotate y*-15 translate<8.5,-1.2,-.9> pigment{rgb<.24,.34,.30>}} 
  #if (!BAD) box{0,.55 rotate y*32 translate<8.05,-.58,-.85> pigment{rgb<.55,.22,.2>}} sphere{<9.8,-.8,-.55>,.4 pigment{gradient x color_map{[.5 rgb<.5,.12,.12>][.5 rgb<.6,.55,.42>]} scale .4 translate 9.8*x}} 
  #else sphere{<9.3,-.8,-.55>,.4 pigment{rgb<.6,.55,.42>}} sphere{<9.24,-.72,-.93>,.09 pigment{rgb .01}} #end
  // the mobile hangs above the camera; only its shadow is in the room
  union{ #local I=0; #while(I<5) #local A=I*72+20; 
      #if (!BAD) sphere{0,.3 scale<1.3,.7,.2> translate<1.7*cos(radians(A)),-.5-.35*mod(I,2),1.2*sin(radians(A))>} cone{0,.22,<.5,.2,0>,.02 translate<1.7*cos(radians(A))+.2,-.45-.35*mod(I,2),1.2*sin(radians(A))>}
      #else union{ sphere{0,.2} #local K=0; #while(K<5) cylinder{0,<(K-2)*.13,-.48-.06*(2-abs(K-2)),0>,.045} #local K=K+1; #end translate<1.7*cos(radians(A)),-.7-.35*mod(I,2),1.2*sin(radians(A))>} #end
      cylinder{<1.7*cos(radians(A)),0,1.2*sin(radians(A))>,<1.7*cos(radians(A)),-.4-.35*mod(I,2),1.2*sin(radians(A))>,.02} cylinder{0,<1.7*cos(radians(A)),0,1.2*sin(radians(A))>,.03} #local I=I+1; #end
    pigment{rgb .02} no_image scale 1.15 translate<-3.4,5.4,-4.5> }
  light_source{<-6,9.6,-9.5> rgb<1,.82,.66>*1.15 area_light <.3,0,0>,<0,.3,0>,3,3 adaptive 1 spotlight point_at<-2,1,0> radius 26 falloff 48}
  light_source{<7,2,-12> rgb<.28,.22,.26> shadowless}
#end
#if (ROOM=3)
  plane{ -z,0 Paper(3) }
  Moulding(5.15,.4)
  // stairs go down on the right, under the water
  #local I=0; #while(I<7) box{<5.6+I*1.15,-9,-2.6><18,-1.4+I*.62,.2> texture{Oak}} #local I=I+1; #end
  union{ cylinder{<4.6,-.2,-2.4><12.5,4.1,-2.4>,.13} #local I=0; #while(I<6) cylinder{<6+I*1.15,-1.4+I*.62,-2.4><6+I*1.15,.55+I*.62,-2.4>,.055} #local I=I+1; #end texture{Oak} }
  #declare WL = (BAD ? -2.35 : -3.9);
  plane{ y,WL texture{ pigment{rgbf<.03,.07,.09,.55>} normal{ waves .22 frequency 3 scale 2.2 turbulence .3 phase 1 } finish{ diffuse .1 specular .9 roughness .003 reflection{.25,.95 falloff 2} } } interior{ior 1.33} hollow }
  box{<-30,WL,-.012><30,WL+.5,0> pigment{ gradient y color_map{[0 rgbt<.02,.03,.04,.1>][1 rgbt 1]} scale .5 translate WL*y} }
  Sconce(<-9,2.2,0>,1)
  #if (BAD) object{ Person(Shade) scale 1.5 translate<8.9,1.95,-1.2> } #end
  light_source{<-2,10,-9> rgb<.34,.5,.62>*1.2 area_light<1,0,0>,<0,0,1>,3,3 adaptive 1}
  light_source{<3,-2,-14> rgb<.10,.14,.18> shadowless}
#end
#if (ROOM=4)
  #declare Pl = texture{ pigment{ bozo turbulence .7 color_map{[0 rgb<.50,.45,.38>][.5 rgb<.62,.57,.49>][1 rgb<.56,.49,.40>]} scale<2,3,1>} normal{ bumps .15 scale .8 } finish{diffuse .8} }
             texture{ pigment{ crackle turbulence .25 color_map{[0 rgbt<.10,.07,.05,.1>][.022 rgbt<.2,.16,.12,.75>][.05 rgbt 1][1 rgbt 1]} scale 3.1 } }
             texture{ pigment{ wrinkles turbulence .6 color_map{[0 rgbt<.22,.15,.08,.5>][.35 rgbt 1][1 rgbt 1]} scale 5 } }
  #declare ZP=0;
  #if (BAD)
    // someone is standing on the other side of the plaster and leaning: a height function, so the wall never breaks
    height_field{ pgm "plaster.pgm" smooth scale<26,1.2,14> rotate -90*x translate<-13,-7,0> texture{Pl} }
  #else plane{ -z,0 texture{Pl} } #end
  // pale places where pictures were, and their nails
  #local I=0; #while(I<4) #local X=-9.4+I*6.1+rand(S1); #local Y=2.4+rand(S1)*1.6; box{<X-.9,Y-1.1,ZP-.004><X+.9,Y+1.1,.4> pigment{rgbt<.86,.82,.74,.55>} no_shadow} cylinder{<X,Y+.9,.1><X,Y+.95,ZP-.35>,.05 texture{Brass}} #local I=I+1; #end
  // laths, where it has come away
  difference{ box{<6.9,-5,-.02><10.6,-1.6,.1>} union{ #local I=0; #while(I<14) box{<0,-6+I*.4,-1><20,-5.73+I*.4,1>} #local I=I+1; #end } pigment{rgb<.02,.015,.01>} }
  union{ #local I=0; #while(I<9) box{<6.9+.4*rand(S1),-5+I*.4,-.05><10.3+.5*rand(S1),-4.75+I*.4,.1> rotate z*(rand(S1)-.5)} #local I=I+1; #end texture{Oak pigment{rgb<.30,.20,.11>}} }
  light_source{<-13,3.5,-4.2> rgb<1,.93,.8>*1.5 area_light<0,1,0>,<0,0,1>,4,4 adaptive 1}
  light_source{<4,3,-14> rgb<.13,.13,.15> shadowless}
#end
#if (ROOM=5)
  // the long gallery: the wall in front of you is the far one
  union{ plane{ x,-8.2 } plane{ -x,-8.2 } Paper(5) rotate 0 }
  plane{ y,-5 texture{ Oak scale 3 } } plane{ -y,-5.8 pigment{rgb<.13,.10,.09>} }
  #local I=0; #while(I<12) #local Z=-5+I*7.5;
    union{ box{<-8.25,-5,Z><-7.7,5.8,Z+.7>} box{<7.7,-5,Z><8.25,5.8,Z+.7>} box{<-8.2,4.7,Z><8.2,5.8,Z+.7>} texture{Oak} }
    #local J=0; #while(J<2) #local SX=(J=0?-1:1);
      union{ box{<-.08,-1.6,-1.3><.12,1.6,1.3> texture{Brass}} box{<-.12,-1.35,-1.05><.14,1.35,1.05> pigment{ rgb (BAD ? <.002,.002,.002> : <.07,.065,.05>) } finish{reflection .04} } translate<SX*8.05,.5,Z+4> } #local J=J+1; #end
    #if (mod(I,3)=1 & !(BAD & I=4)) light_source{<0,4.6,Z+4> rgb<1,.66,.36>*.95 fade_distance 5 fade_power 2 looks_like{ sphere{0,.24 pigment{rgb<1,.8,.5>} finish{emission 2.4 diffuse 0} } } } #end
    #local I=I+1; #end
  box{<-9,-6,82><9,6,82.1> texture{Oak}} box{<-1.3,-5,81.8><1.3,2,82> pigment{rgb (BAD? <1,.86,.6>*1.4 : <.02,.02,.02>)} finish{emission BAD diffuse .5}}
  #if (BAD) object{ Person(Shade) scale 2.0 translate<.35,-2.5,46> } #end
  fog{ distance 105 rgb<.035,.022,.024> }
  light_source{<0,3,-12> rgb<.30,.24,.24> fade_distance 14 fade_power 2 shadowless}
#end
