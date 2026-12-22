// Gem materials for MYSTIC INLAY: one sphere per stone, sampled by surface normal in the game's shader.
#version 3.7;
global_settings { assumed_gamma 1.0 }
#declare M = clock;
#declare Deep = array[8] { rgb<.20,.012,.030>, rgb<.42,.17,.015>, rgb<.012,.20,.13>, rgb<.42,.16,.17>, rgb<.03,.07,.26>, rgb<.13,.17,.02>, rgb<.42,.43,.45>, rgb<.13,.035,.21> }
#declare Lit  = array[8] { rgb<1,.10,.13>, rgb<1.15,.62,.12>, rgb<.16,.92,.56>, rgb<1.1,.60,.56>, rgb<.26,.46,1.05>, rgb<.70,.84,.16>, rgb<.92,.95,1>, rgb<.66,.30,1> }
camera { orthographic location <0,0,-4> look_at 0 up <0,2.02,0> right <2.02,0,0> }
light_source { <-5,7,-8> rgb .75 area_light <3,0,0>,<0,3,0>,4,4 adaptive 1 }
light_source { <6,-4,-5> rgb <.35,.42,.5> shadowless }
sky_sphere { pigment { gradient y color_map { [0 rgb <.01,.012,.012>] [.6 rgb <.03,.035,.035>] [1 rgb <.22,.24,.22>] } scale 2 translate -1 } }
// a window with four panes, a candle, and a long lamp for the stones to reflect
union { box{<-3.2,2.2,-6><-2.2,3.6,-5.9>} box{<-2.05,2.2,-6><-1.05,3.6,-5.9>} box{<-3.2,.9,-6><-2.2,2.05,-5.9>} box{<-2.05,.9,-6><-1.05,2.05,-5.9>} pigment{rgb <.95,1,.95>} finish{emission 2.2 diffuse 0} no_shadow }
box { <2.6,-3,-4><3.1,3,-3.9> pigment{rgb<1,.75,.45>} finish{emission .9 diffuse 0} no_shadow }
box { <-6,-3.4,-5><6,-3,-4.9> pigment{rgb<.4,.6,.7>} finish{emission .6 diffuse 0} no_shadow }
sphere { 0,1
  #if (M < 7.5 & (M < 5.5 | M > 6.5))
  texture { pigment { gradient <.62,-.78,0> color_map { [0 Deep[M]*.25] [.35 Deep[M]*.8] [.58 Lit[M]*.42] [.80 Lit[M]*.85] [.93 Lit[M]*1.25] [1 Lit[M]*.8+.1] } scale 2.02 translate -1.01*<.62,-.78,0> }
            finish { emission .62 diffuse .16 specular .75 roughness .004 phong .4 phong_size 40 reflection { .05, .5 fresnel off falloff 4 } } }
  #else // moonstone: soft schiller rather than fire
  texture { pigment { gradient <.62,-.78,0> color_map { [0 rgb<.16,.17,.20>] [.4 rgb<.36,.38,.42>] [.62 rgb<.45,.58,.80>] [.8 rgb<.74,.78,.82>] [1 rgb<.98,.97,.92>] } scale 2.02 translate -1.01*<.62,-.78,0> }
            finish { emission .55 diffuse .28 specular .7 roughness .01 reflection { .05, .4 falloff 3 } } }
  #end
}
