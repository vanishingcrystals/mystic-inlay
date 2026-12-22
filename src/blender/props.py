# Every hand-held thing in MYSTIC INLAY, modelled from code in Blender 5.3 (Cycles, CPU) and rendered with a transparent film.
# usage: python3 props.py [name ...]
import bpy, math, os, random, sys
from mathutils import Vector
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/'
OUT = ROOT + 'build/art/'
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles; c.device = 'CPU'; c.samples = 48; c.use_denoising = True
    try: c.denoiser = 'OPENIMAGEDENOISE'
    except Exception: pass
    c.max_bounces = 8; c.transparent_max_bounces = 12; s.render.film_transparent = True; s.render.threads_mode = 'AUTO'
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'
    s.render.image_settings.file_format = 'PNG'; s.render.image_settings.color_mode = 'RGBA'
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.045, .06, .055, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1
    return s
def light(loc, power, size, col, tgt=(0, 0, 0)):
    d = bpy.data.lights.new('l', 'AREA'); d.energy = power; d.size = size; d.color = col; o = bpy.data.objects.new('l', d); bpy.context.collection.objects.link(o); o.location = loc
    o.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
def camera(loc, tgt=(0, 0, 0), ortho=2.4):
    d = bpy.data.cameras.new('c'); d.type = 'ORTHO'; d.ortho_scale = ortho; o = bpy.data.objects.new('c', d); bpy.context.collection.objects.link(o); o.location = loc
    o.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); bpy.context.scene.camera = o
def rig(ortho=2.4):
    camera((0.6, -6, 2.4), ortho=ortho); light((-4, -4, 5), 420, 2.2, (.86, 1, .9)); light((4, -2, 1.5), 130, 1.5, (1, .62, .34)); light((1, 4, 4), 260, 2, (.55, .75, 1))
def mat(name, col, metal=0., rough=.4, trans=0., bump=0., scale=14., emit=0., ior=1.5, coat=0., sss=0., col2=None):
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; b = nt.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Metallic'].default_value = metal; b.inputs['Roughness'].default_value = rough
    b.inputs['Transmission Weight'].default_value = trans; b.inputs['IOR'].default_value = ior; b.inputs['Coat Weight'].default_value = coat
    if sss: b.inputs['Subsurface Weight'].default_value = sss; b.inputs['Subsurface Radius'].default_value = (.3, .12, .06)
    if emit: b.inputs['Emission Color'].default_value = (*col, 1); b.inputs['Emission Strength'].default_value = emit
    if bump or col2:
        n = nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = 7
        if bump:
            u = nt.nodes.new('ShaderNodeBump'); u.inputs['Strength'].default_value = bump; u.inputs['Distance'].default_value = .05; nt.links.new(n.outputs[0], u.inputs['Height']); nt.links.new(u.outputs[0], b.inputs['Normal'])
        if col2:
            r = nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].color = (*col2, 1); r.color_ramp.elements[1].color = (*col, 1); r.color_ramp.elements[0].position = .38; r.color_ramp.elements[1].position = .62
            nt.links.new(n.outputs[0], r.inputs[0]); nt.links.new(r.outputs[0], b.inputs['Base Color'])
    return m
def fin(o, m, smooth=True, bevel=0.):
    o.data.materials.clear(); o.data.materials.append(m)
    if bevel: b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = 3
    if smooth and o.type == 'MESH':
        for p in o.data.polygons: p.use_smooth = True
        if bevel: o.modifiers.new('w', 'WEIGHTED_NORMAL')
    return o
def box(loc, size, m, bevel=.02, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=rot); o = bpy.context.object; o.scale = size; bpy.ops.object.transform_apply(location=False, rotation=False); return fin(o, m, True, bevel)
def ball(loc, r, m, scale=(1, 1, 1), rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=loc, segments=40, ring_count=22, rotation=rot); o = bpy.context.object; o.scale = scale; return fin(o, m)
def lathe(prof, m, loc=(0, 0, 0), rot=(0, 0, 0), seg=48, scale=(1, 1, 1)):
    v = []; f = []
    for (r, z) in prof:
        for i in range(seg): a = 2 * math.pi * i / seg; v.append((r * math.cos(a), r * math.sin(a), z))
    for j in range(len(prof) - 1):
        for i in range(seg): k = (i + 1) % seg; f.append((j * seg + i, j * seg + k, (j + 1) * seg + k, (j + 1) * seg + i))
    me = bpy.data.meshes.new('l'); me.from_pydata(v, [], f); me.update(); o = bpy.data.objects.new('l', me); bpy.context.collection.objects.link(o); o.location = loc; o.rotation_euler = rot; o.scale = scale; return fin(o, m)
def tube(pts, r, m, cyclic=False, radii=None):
    c = bpy.data.curves.new('t', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 5; c.use_fill_caps = True; c.resolution_u = 14
    s = c.splines.new('NURBS'); s.points.add(len(pts) - 1); s.use_endpoint_u = True; s.order_u = min(4, len(pts)); s.use_cyclic_u = cyclic
    for i, p in enumerate(pts): s.points[i].co = (*p, 1); s.points[i].radius = radii[i] if radii else 1
    o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); c.materials.append(m); return o
def meta(items, m, res=.05, th=.6):
    d = bpy.data.metaballs.new('m'); d.resolution = res; d.render_resolution = res; d.threshold = th
    for it in items:
        e = d.elements.new(type=it.get('t', 'BALL')); e.co = it['c']; e.radius = it['r']; e.stiffness = it.get('s', 2.)
        if 'size' in it: e.size_x, e.size_y, e.size_z = it['size']
        if 'rot' in it: e.rotation = it['rot'].to_quaternion() if hasattr(it['rot'], 'to_quaternion') else it['rot']
    o = bpy.data.objects.new('m', d); bpy.context.collection.objects.link(o); d.materials.append(m); return o
def prism(pts, depth, m, loc=(0, 0, 0), rot=(0, 0, 0), bevel=.03):       # outline in XZ, extruded in Y
    n = len(pts); v = [(x, -depth / 2, z) for x, z in pts] + [(x, depth / 2, z) for x, z in pts]
    f = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    me = bpy.data.meshes.new('p'); me.from_pydata(v, [], f); me.update(); o = bpy.data.objects.new('p', me); bpy.context.collection.objects.link(o); o.location = loc; o.rotation_euler = rot; return fin(o, m, False, bevel)
def M():
    return dict(
        brass=mat('brass', (.55, .36, .12), 1, .28, bump=.12, scale=9, col2=(.26, .17, .07)), steel=mat('steel', (.55, .56, .54), 1, .25, bump=.08, col2=(.25, .24, .22)),
        silver=mat('silver', (.75, .76, .74), 1, .2, bump=.06, col2=(.3, .3, .29)), lead=mat('lead', (.20, .21, .23), 1, .5, bump=.25),
        wood=mat('wood', (.16, .06, .025), 0, .32, coat=.6, bump=.1, scale=6, col2=(.06, .022, .012)), pale=mat('pale', (.52, .33, .16), 0, .45, bump=.15, scale=8, col2=(.34, .19, .08)),
        bone=mat('bone', (.80, .73, .58), 0, .38, bump=.12, scale=20, sss=.15, col2=(.62, .50, .33)), wax=mat('wax', (.86, .78, .60), 0, .42, sss=.5, bump=.05),
        glass=mat('glass', (.93, 1, .96), 0, .02, trans=1, ior=1.42), velvet=mat('velvet', (.20, .015, .035), 0, .9, bump=.4, scale=60), cloth=mat('cloth', (.05, .055, .06), 0, .95, bump=.5, scale=50, col2=(.02, .02, .025)),
        porcelain=mat('porc', (.88, .86, .80), 0, .16, coat=.8), black=mat('black', (.006, .006, .007), 0, .25, coat=.5), sand=mat('sand', (.62, .44, .26), 0, .9, bump=.4, scale=80),
        flame=mat('flame', (1, .52, .16), 0, .5, emit=9), red=mat('red', (.42, .03, .03), 0, .45, bump=.1, scale=20), teal=mat('teal', (.02, .13, .12), .2, .3, coat=.6), hair=mat('hair', (.03, .018, .012), 0, .35))
P = {}
def prop(f): P[f.__name__] = f; return f
def rad(d): return math.radians(d)
# --- tools -------------------------------------------------------------------
@prop
def tool_needle(m):
    rig(2.5); tube([(-.85, 0, -.85), (-.3, 0, -.3), (.55, 0, .55), (.8, 0, .8)], .05, m['silver'], radii=[.05, .7, 1.25, 1.1]); tube([(.62, -.03, .62), (.69, -.05, .69), (.74, -.03, .74)], .022, m['black'])
    tube([(.72, .02, .72), (.95, -.1, .55), (.55, -.2, .1), (.9, -.1, -.35), (.35, -.1, -.6), (-.2, -.1, -.35), (-.5, -.1, -.75)], .021, m['red'])
@prop
def tool_hammer(m):
    rig(2.5); r = rad(-38); tube([(-.62, 0, -.82), (-.2, 0, -.28), (.32, 0, .42)], .075, m['pale'], radii=[1.25, .85, 1])
    c = (.38, 0, .5); d = (.79, 0, -.62)
    lathe([(0, -.12), (.17, -.12), (.18, 0), (.12, .06), (.10, .34), (.13, .42), (.13, .54), (.10, .60), (.085, .8), (.02, 1.02), (0, 1.02)], m['steel'], (c[0] + d[0] * .55, 0, c[2] + d[2] * .55), (0, rad(-52), 0))
@prop
def tool_belljar(m):
    rig(2.5); lathe([(0, -.95), (.78, -.95), (.80, -.86), (.70, -.80), (.70, -.74), (0, -.74)], m['wood'])
    lathe([(.58, -.74), (.585, .15), (.54, .45), (.38, .68), (.16, .78), (.05, .79), (.05, .82), (.03, .78), (.14, .75), (.36, .65), (.51, .43), (.555, .15), (.55, -.74)], m['glass']); ball((0, 0, .88), .085, m['glass'])
    ball((0, 0, -.45), .2, m['bone'], (1, .8, .55)); ball((.02, -.01, -.25), .14, m['bone'], (.9, .75, .5)); tube([(-.02, 0, -.2), (.05, 0, .02), (-.03, 0, .2), (.04, 0, .33)], .02, m['hair'])
@prop
def tool_hourglass(m):
    rig(2.6)
    for z in (-.92, .92): lathe([(0, z - .06), (.58, z - .06), (.62, z), (.58, z + .06), (0, z + .06)], m['wood'])
    for a in (30, 150, 270): lathe([(.035, -.88), (.05, -.6), (.03, -.3), (.055, 0), (.03, .3), (.05, .6), (.035, .88)], m['wood'], (.5 * math.cos(rad(a)), .5 * math.sin(rad(a)), 0), seg=16)
    lathe([(.36, -.86), (.42, -.6), (.36, -.32), (.05, -.02), (.05, .02), (.36, .32), (.42, .6), (.36, .86)], m['glass']); lathe([(0, -.84), (.35, -.84), (.36, -.62), (.12, -.42), (0, -.38)], m['sand']); lathe([(0, .1), (.10, .12), (.33, .38), (0, .34)], m['sand']); tube([(0, 0, .1), (0, 0, -.4)], .012, m['sand'])
# --- relics ------------------------------------------------------------------
@prop
def relic_tacktin(m):
    rig(2.5); lathe([(0, -.6), (.74, -.6), (.78, -.56), (.78, .02), (.74, .04), (.70, .02), (.70, -.5), (0, -.5)], m['teal']); lathe([(0, 0), (.8, 0), (.82, .03), (.82, .16), (.78, .2), (0, .2)], m['teal'], (.42, .5, .06), (rad(-62), rad(18), 0)); random.seed(3)
    for i in range(60):
        a = random.random() * 6.28; q = .62 * math.sqrt(random.random()); lathe([(0, 0), (.085, 0), (.08, .03), (.018, .04), (.0, .3)], m['steel'] if i % 3 else m['brass'], (q * math.cos(a), q * math.sin(a), -.1 + .14 * random.random()), (random.random() * 6, random.random() * 6, 0), 12)
@prop
def relic_pincushion(m):
    rig(2.5); ball((0, 0, -.25), .82, m['velvet'], (1, 1, .62)); lathe([(0, -.86), (.6, -.86), (.66, -.7), (.5, -.55), (0, -.5)], m['brass']); random.seed(5)
    for i in range(17):
        a = random.random() * 6.28; t = random.random() * .95; d = Vector((math.sin(t) * math.cos(a), math.sin(t) * math.sin(a), math.cos(t))); p = Vector((0, 0, -.25)) + Vector((d.x * .78, d.y * .78, d.z * .46)); q = p + d * (.45 + .3 * random.random()); tube([p, (p + q) / 2, q], .013, m['silver']); ball(q, .045, m[random.choice(['bone', 'black', 'red', 'porcelain'])])
@prop
def relic_moth(m):
    rig(2.5); w = mat('wing', (.62, .52, .36), 0, .7, bump=.3, scale=26, col2=(.20, .13, .08), sss=.1)
    for s in (-1, 1):
        o = prism([(0, .08), (.5 * s, .62), (1.02 * s, .72), (1.1 * s, .5), (.86 * s, .1), (.4 * s, -.12)], .02, w, (0, -.02, .05), (rad(14), rad(4 * s), rad(8 * s)), .01); prism([(0, 0), (.42 * s, -.08), (.78 * s, -.14), (.72 * s, -.55), (.4 * s, -.72), (.14 * s, -.45)], .02, w, (0, .03, 0), (rad(8), 0, rad(6 * s)), .01)
        lathe([(0, 0), (.13, .0), (.13, .012), (0, .02)], m['black'], (.68 * s, -.10 - .06, .44), (rad(104), 0, 0)); lathe([(0, 0), (.06, .0), (.06, .016), (0, .02)], m['bone'], (.68 * s, -.125 - .06, .44), (rad(104), 0, 0)); tube([(.03 * s, -.1, .32), (.16 * s, -.16, .6), (.38 * s, -.16, .72)], .014, m['hair'])
    ball((0, -.06, .22), .15, m['cloth'], (.9, .8, 1.2)); ball((0, -.03, -.18), .14, m['bone'], (.85, .8, 2.3))
@prop
def relic_mincer(m):
    rig(2.7); lathe([(.30, -.5), (.33, -.45), (.33, .42), (.24, .5), (0, .5)], m['steel'], (-.1, 0, .1), (0, rad(90), 0)); lathe([(.10, 0), (.12, .3), (.5, .62), (.55, .66), (.5, .66), (.1, .32)], m['steel'], (-.1, 0, .28)); lathe([(0, 0), (.38, 0), (.40, .05), (.38, .1), (0, .1)], m['steel'], (-.64, 0, .1), (0, rad(90), 0))
    for i in range(7): a = i * 6.28 / 6; q = 0 if i == 6 else .22; ball((-.655, q * math.cos(a), .1 + q * math.sin(a)), .055, m['black'], (.3, 1, 1))
    tube([(.36, 0, .1), (.62, 0, .1), (.70, -.05, .1), (.72, -.1, -.45)], .055, m['steel']); lathe([(0, 0), (.09, 0), (.11, .15), (.07, .34), (0, .34)], m['wood'], (.72, -.08, -.48), (rad(75), 0, 0)); tube([(-.1, 0, -.2), (-.1, 0, -.6), (.0, 0, -.9), (.3, 0, -.92)], .10, m['steel'])
@prop
def relic_matchbox(m):
    rig(2.5); box((0, 0, -.2), (1.25, .75, .34), m['pale'], .015, (0, 0, rad(18))); box((0, -.0, -.03), (.9, .5, .012), m['red'], .004, (0, 0, rad(18))); box((.38, -.55, -.2), (1.1, .68, .26), m['bone'], .012, (0, 0, rad(18)))
    for i in range(7): x = .1 + i * .11; tube([(x, -.83 + .035 * i, -.03), (x - .16, -.30 + .035 * i, -.03)], .024, m['pale']); ball((x, -.83 + .035 * i, -.03), .042, m['red'], (1, 1.3, 1))
    tube([(-.75, -.4, -.25), (-.5, -.5, .25), (-.42, -.52, .42)], .026, m['pale']); ball((-.41, -.52, .5), .05, m['black']); lathe([(0, 0), (.09, .1), (.10, .2), (.05, .4), (0, .56)], m['flame'], (-.41, -.52, .46), seg=20)
def milk(m, col):
    rig(2.4); t = mat('tooth', col, 0, .18, coat=.8, sss=.25, bump=.06)
    meta([dict(c=(-.28, 0, .3), r=.62), dict(c=(.28, 0, .3), r=.62), dict(c=(0, .1, .18), r=.7), dict(c=(-.34, 0, -.25), r=.42), dict(c=(.34, 0, -.25), r=.42), dict(c=(-.38, 0, -.62), r=.27), dict(c=(.38, 0, -.62), r=.27), dict(c=(-.38, 0, -.86), r=.17), dict(c=(.38, 0, -.86), r=.17)], t, .04)
@prop
def relic_tooth1(m): milk(m, (.82, .78, .66))
@prop
def relic_tooth2(m): milk(m, (.78, .52, .16))
@prop
def relic_tooth3(m): milk(m, (.10, .42, .26))
# --- keepsakes ---------------------------------------------------------------
@prop
def keep_plumb(m): rig(2.5); lathe([(0, -.95), (.05, -.82), (.30, -.25), (.36, .0), (.33, .2), (.2, .3), (.11, .34), (.11, .44), (.05, .48), (0, .48)], m['lead']); tube([(0, 0, .46), (.02, 0, .7), (-.05, 0, .95), (.2, 0, 1.12)], .022, m['bone'])
@prop
def keep_wishbone(m): rig(2.5); tube([(-.62, 0, -.82), (-.55, 0, -.2), (-.22, 0, .45), (0, 0, .62), (.22, 0, .45), (.55, 0, -.2), (.62, 0, -.82)], .085, m['bone'], radii=[1.5, .9, .95, 1.4, .95, .9, 1.5]); ball((0, 0, .72), .15, m['bone'], (.55, .5, 1.5))
@prop
def keep_locket(m):
    rig(2.5)
    for x, t in ((-.36, 24), (.36, -24)): lathe([(0, 0), (.36, 0), (.40, .03), (.38, .09), (.3, .08), (.28, .05), (0, .05)], m['brass'], (x, 0, -.15), (rad(90), 0, rad(t)), scale=(1, 1.28, 1)); ball((x, -.05, -.12), .15, m['porcelain'] if x < 0 else m['black'], (1, .2, 1.3), (0, 0, rad(t)))
    tube([(-.36, 0, .36), (-.5, .1, .8), (0, .2, 1.05), (.5, .1, .8), (.36, 0, .36)], .025, m['brass'])
@prop
def keep_candle(m): rig(2.5); lathe([(0, -.9), (.78, -.9), (.82, -.8), (.72, -.8), (.3, -.84), (.28, -.6), (0, -.6)], m['brass']); lathe([(0, -.8), (.25, -.8), (.26, -.1), (.22, .0), (.1, -.04), (0, -.04)], m['wax']); tube([(0, 0, -.05), (.01, 0, .1)], .016, m['black']); lathe([(0, 0), (.09, .1), (.10, .22), (.05, .44), (0, .62)], m['flame'], (0, 0, .05), seg=20)
@prop
def keep_salt(m): rig(2.5); lathe([(0, -.8), (.45, -.8), (.5, -.72), (.3, -.55), (.3, -.45), (.62, -.2), (.68, .12), (.62, .14), (.55, -.12), (0, -.2)], m['silver']); s = mat('salt', (.85, .85, .82), 0, .9, bump=.8, scale=60); ball((0, 0, .05), .56, s, (1, 1, .42)); tube([(.2, -.1, .1), (.5, -.2, .55), (.75, -.25, .95)], .035, m['silver'], radii=[2.6, .8, 1.2])
@prop
def keep_fork(m): rig(2.6); tube([(-.22, 0, 1.0), (-.22, 0, .3), (-.2, 0, .0), (0, 0, -.12), (.2, 0, .0), (.22, 0, .3), (.22, 0, 1.0)], .075, m['steel']); tube([(0, 0, -.08), (0, 0, -.6), (0, 0, -.9)], .07, m['steel']); ball((0, 0, -.98), .11, m['steel'])
@prop
def keep_blindfold(m):
    rig(2.6); tube([(-.62, .3, -.05), (-.72, -.1, .05), (-.35, -.55, .1), (.35, -.55, .08), (.72, -.1, .02), (.62, .3, -.05), (0, .5, 0), (-.62, .3, -.05)], .17, m['cloth']); tube([(.7, 0, 0), (.95, -.1, -.35), (.8, -.2, -.8)], .1, m['cloth'], radii=[.6, 1, .3]); tube([(.68, .05, 0), (.62, -.2, -.45), (.45, -.2, -.95)], .1, m['cloth'], radii=[.6, 1, .3]); ball((.7, -.05, .02), .15, m['cloth'])
@prop
def keep_thimble(m):
    rig(2.4); lathe([(.52, -.72), (.56, -.7), (.56, -.6), (.5, -.58), (.44, .3), (.36, .55), (.2, .66), (0, .68), (0, .62), (.3, .5), (.4, .28), (.46, -.7)], m['silver'])
    for j in range(6):
        for i in range(18): a = (i + j % 2 * .5) * 6.283 / 18; q = .497 - .012 * j; ball((q * math.cos(a), q * math.sin(a), -.42 + j * .13), .028, m['black'])
# --- candles for the three wicks, cursor ------------------------------------
@prop
def wick_lit(m): camera((0, -6, 1), ortho=2.4); light((-4, -4, 5), 300, 2.2, (.86, 1, .9)); light((1, 4, 4), 200, 2, (.55, .75, 1)); lathe([(0, -1.1), (.3, -1.1), (.31, -.2), (.35, -.1), (.27, -.05), (0, -.12)], m['wax']); tube([(.3, -.1, -.1), (.33, -.12, -.5), (.31, -.1, -.62)], .05, m['wax']); tube([(0, 0, -.1), (.01, 0, .08)], .02, m['black']); lathe([(0, 0), (.13, .12), (.15, .28), (.08, .6), (0, .92)], m['flame'], (0, 0, 0), seg=20)
@prop
def wick_out(m): camera((0, -6, 1), ortho=2.4); light((-4, -4, 5), 300, 2.2, (.86, 1, .9)); light((1, 4, 4), 200, 2, (.55, .75, 1)); lathe([(0, -1.1), (.3, -1.1), (.31, -.45), (.36, -.38), (.27, -.33), (0, -.4)], m['wax']); tube([(.3, -.1, -.4), (.35, -.12, -.8), (.33, -.1, -.95)], .05, m['wax']); tube([(0, 0, -.38), (.01, 0, -.2), (.07, 0, -.14)], .022, m['black'])
@prop
def cursor(m):
    camera((0, -6, 0), ortho=2.4); light((-4, -5, 4), 420, 2, (.9, 1, .92)); light((4, -2, 1.5), 130, 1.5, (1, .62, .34))
    for s in (1, -1): tube([(-1.08, 0, 1.08), (-.72 + .10 * s, -.05, .72 + .10 * s), (-.1 + .16 * s, -.05, .1 + .16 * s), (.75 + .02 * s, 0, -.75 + .02 * s), (.98, 0, -.98)], .055, m['steel'], radii=[.25, .8, 1.3, 1, .8])
# --- wardens -----------------------------------------------------------------
@prop
def warden1(m):        # The Lodger: a coat that came to stay. Nobody is in it; it leans to look at your work.
    rig(5.9); m2 = mat('coat', (.035, .040, .036), 0, .85, bump=.55, scale=34, col2=(.012, .014, .014))
    lathe([(1.25, -2.3), (1.12, -1.6), (.86, -.6), (.80, .1), (.98, .8), (.9, 1.12), (.5, 1.36), (.3, 1.5), (.36, 1.74), (.30, 1.76), (.22, 1.52), (0, 1.40)], m2, scale=(1, .62, 1))
    for s in (-1, 1): tube([(.75 * s, 0, 1.02), (1.35 * s, -.1, .4), (1.45 * s, -.35, -.5), (1.15 * s, -.8, -1.15)], .28, m2, radii=[1, 1, .9, 1.02])
    for k in range(5):
        for s in (-1, 1): a = (k - 2) * .16; tube([(1.13 * s, -.82, -1.18), ((1.12 + a) * s, -.95, -1.5), ((1.08 + a * 1.7) * s, -1.05, -1.95 - .16 * (2 - abs(k - 2)))], .036, m['bone'], radii=[1.3, 1.1, .35])
    prism([(-.12, 1.4), (-.62, .9), (-.3, .1), (0, -.5), (0, 1.2)], .06, m2, (0, -.52, 0), (rad(-6), 0, 0)); prism([(.12, 1.4), (.62, .9), (.3, .1), (0, -.5), (0, 1.2)], .06, m2, (0, -.52, 0), (rad(-6), 0, 0))
    for z in (-.7, -1.15, -1.6): ball((.05, -.62 - (.0 - z) * .05, z), .07, m['brass'], (1, .4, 1))
    lathe([(.0, 0), (.95, .0), (.98, .04), (.5, .1), (.46, .62), (.40, .7), (0, .72)], m2, (.06, -.05, 2.05), (rad(14), rad(-9), 0), scale=(1, .9, 1))
    for i in range(3): ball((-.15 + .15 * i, -.36, 1.66 + .05 * (i % 2)), .045, mat('e', (1, .85, .5), 0, .3, emit=14))
@prop
def warden2(m):        # The Nurse: a porcelain bell with too many careful hands
    rig(6.7); cap = m['porcelain']; lathe([(1.35, -2.0), (1.42, -1.9), (1.30, -1.5), (.95, -.4), (.62, .5), (.42, .95), (.34, 1.1), (0, 1.1)], cap); ball((0, 0, 1.55), .56, cap, (.86, .86, 1.05)); lathe([(.60, 0), (.72, .1), (.62, .5), (.3, .78), (0, .8)], m['bone'], (0, .08, 1.62), (rad(-16), 0, 0))
    k = mat('crack', (.03, .02, .02), 0, .6); random.seed(8)
    for i in range(9):
        a = -1.57 + random.uniform(-1.1, 1.1); z = random.uniform(-1.6, .4); p = []; 
        for j in range(5): q = .47 + (.95 - z) * .33; p.append((q * math.cos(a), q * math.sin(a), z)); a += random.uniform(-.14, .14); z += random.uniform(-.24, .1)
        tube(p, .011, k)
    tube([(-.2, -.49, 1.5), (-.0, -.535, 1.47), (.2, -.49, 1.5)], .014, k)
    for i in range(10):
        s = -1 if i % 2 else 1; z = .55 - .42 * (i // 2); l = 1.25 + .22 * (i // 2); sx = .5 + (.95 - z) * .22; e = (s * (sx + l), -.75, z - .15 + .5 * math.sin(i * 1.9)); tube([(s * sx, -.15, z), (s * (sx + l * .5), -.5, z + .42), e], .075, cap, radii=[1, .85, .7]); ball(e, .11, cap, (1, .6, 1))
        for q in range(5): a = -1.2 + q * .55; tube([e, (e[0] + s * .17 * math.cos(a), e[1] - .1, e[2] + .17 * math.sin(a)), (e[0] + s * .30 * math.cos(a), e[1] - .22, e[2] + .30 * math.sin(a) - .05)], .027, cap, radii=[1.2, 1, .5])
@prop
def warden3(m):        # The Tide: a drowned chandelier that breathes
    rig(5.4); g = mat('jelly', (.55, .85, .9), 0, .06, trans=.95, ior=1.2); b = m['brass']
    lathe([(1.7, .35), (1.62, .8), (1.25, 1.35), (.7, 1.72), (.2, 1.86), (0, 1.88), (.0, 1.80), (.65, 1.62), (1.15, 1.25), (1.5, .75), (1.58, .35)], g); lathe([(0, 1.9), (.12, 1.92), (.08, 2.1), (.16, 2.25), (.06, 2.4), (0, 2.42)], b); lathe([(0, .1), (.2, .2), (.14, .5), (.26, .8), (.1, 1.2), (.08, 1.8), (0, 1.8)], b); random.seed(4)
    for i in range(10):
        a = i * 6.283 / 10; c, s = math.cos(a), math.sin(a); tube([(.15 * c, .15 * s, .55), (.7 * c, .7 * s, .15), (1.25 * c, 1.25 * s, .25), (1.35 * c, 1.35 * s, .5)], .045, b); lathe([(0, 0), (.11, .02), (.06, .05), (.05, .3), (0, .3)], m['wax'], (1.35 * c, 1.35 * s, .5), seg=16)
        if i % 3 != 1: lathe([(0, 0), (.05, .05), (.055, .1), (0, .28)], mat('f', (.35, .85, 1), 0, .5, emit=8), (1.35 * c, 1.35 * s, .82), seg=12)
        p = [(1.1 * c, 1.1 * s, .1)]; 
        for j in range(6): p.append((p[-1][0] * .93 + random.uniform(-.22, .22), p[-1][1] * .93 + random.uniform(-.2, .2), p[-1][2] - .42))
        tube(p, .034, m['hair'] if i % 2 else g, radii=[1.4, 1.2, 1, .9, .7, .5, .2])
        for j in range(1, 6): ball(p[j], .055 - .004 * j, m['glass'])
@prop
def warden4(m):        # The Likeness: you, as far as they have got
    rig(5.7); g = mat('dark', (.02, .022, .025), 0, .12, coat=1); from mathutils import Euler
    E = lambda x, y, z: Euler((x, y, z))
    body = meta([dict(c=(0, 0, 1.75), r=.78), dict(c=(0, 0, 1.45), r=.6), dict(c=(0, 0, 1.0), r=.45), dict(c=(-.4, 0, .62), r=.72), dict(c=(.4, 0, .62), r=.72), dict(c=(0, 0, .1), r=.95), dict(c=(0, 0, -.5), r=.88)] + [dict(c=(s * (.95 + .12 * k), -.04 * k * k * .5, .55 - .42 * k), r=.46 - .035 * k) for s in (-1, 1) for k in range(5)] + [dict(c=(s * (.32 + .02 * k), 0, -.9 - .42 * k), r=.55 - .05 * k) for s in (-1, 1) for k in range(5)], g, .06)
    cols = [mat('g%d' % i, c, 0, .12, emit=.06, coat=1) for i, c in enumerate([(.32, .01, .03), (.42, .16, .015), (.01, .22, .13), (.42, .2, .2), (.03, .08, .36), (.18, .22, .02), (.42, .44, .47), (.16, .03, .3)])]
    bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(body.evaluated_get(dg)); random.seed(12); fs = [f for f in me.polygons if f.normal.y < -.15 and f.center.z < 1.5]; random.shuffle(fs); used = []
    for f in fs:
        if len(used) > 420: break
        if any((f.center - u).length < .135 for u in used): continue
        if f.center.z > .9 and random.random() < .5: continue
        used.append(f.center.copy()); bpy.ops.mesh.primitive_cone_add(vertices=3, radius1=.125, radius2=.06, depth=.06, location=f.center + f.normal * .01, rotation=f.normal.to_track_quat('Z', 'Y').to_euler()); o = bpy.context.object; o.rotation_euler.rotate_axis('Z', random.random() * 6); fin(o, random.choice(cols), False, .008)
@prop
def title(m):          # the casket on the green-room table: open, full, and one of the stones is looking
    sc = bpy.context.scene; d = bpy.data.cameras.new('c'); d.lens = 46; o = bpy.data.objects.new('c', d); bpy.context.collection.objects.link(o); o.location = (0, -7.6, 3.5); o.rotation_euler = (Vector((0, 0, .95)) - Vector(o.location)).to_track_quat('-Z', 'Y').to_euler(); sc.camera = o
    d.dof.use_dof = True; d.dof.focus_distance = 7.6; d.dof.aperture_fstop = 1.6
    light((-5, -3, 6), 330, 1.2, (.62, 1, .72)); light((4.5, -3, 2.2), 90, .8, (1, .52, .22)); light((0, 3.5, 5), 210, 2, (.4, .8, .7)); light((0, .3, 2.6), 26, .8, (1, .8, .5), (0, 0, 0))
    box((0, 0, -.55), (14, 9, .3), m['wood'], .02); wall = mat('wall', (.028, .075, .042), 0, .8, bump=.2, scale=5, col2=(.018, .045, .028)); box((0, 3.4, 3), (16, .2, 8), wall, 0)
    w = m['wood']; t = .09; W, D, H = 1.75, 1.05, .95
    for x in (-W, W): box((x, 0, H / 2 - .4), (t, 2 * D, H), w, .02)
    for y in (-D, D): box((0, y, H / 2 - .4), (2 * W, t, H), w, .02)
    box((0, 0, -.36), (2 * W, 2 * D, .06), m['velvet'], 0); box((0, D + .52, H + .42), (2 * W + .1, .12, 1.75), w, .03, (rad(-24), 0, 0)); box((0, D + .43, H + .40), (2 * W - .3, .02, 1.5), m['velvet'], .01, (rad(-24), 0, 0))
    for x in (-W, W):
        for y in (-D, D): tube([(x, y, -.42), (x, y, H - .42)], .06, m['brass']); ball((x, y, H - .36), .10, m['brass'])
    for y in (-D - .05,): tube([(-W, y, H - .42), (W, y, H - .42)], .035, m['brass']); tube([(-W, y, -.36), (W, y, -.36)], .035, m['brass'])
    cols = [mat('gem%d' % i, c, 0, .03, trans=.75, ior=1.7, coat=1, emit=.05) for i, c in enumerate([(.62, .03, .07), (.95, .50, .06), (.05, .62, .38), (.95, .52, .5), (.10, .22, .85), (.5, .6, .06), (.88, .9, .95), (.42, .10, .75)])]
    random.seed(21)
    def gem(loc, s, rot, c, n): 
        bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=s, radius2=s * .55, depth=s * .5, location=loc, rotation=rot); fin(bpy.context.object, c, False, .012)
    for i in range(250):
        x = random.uniform(-W + .25, W - .25); y = random.uniform(-D + .22, D - .2); z = .14 + .42 * math.exp(-(x * x * .55 + y * y * .9)) + random.uniform(-.06, .06); gem((x, y, z), random.uniform(.13, .25), (random.uniform(-.7, .7), random.uniform(-.7, .7), random.random() * 6), random.choice(cols), random.choice([3, 3, 4, 6]))
    for i in range(16): gem((random.choice([-1, 1]) * random.uniform(1.95, 3.9), random.uniform(-2.2, -.2), -.33), random.uniform(.12, .22), (0, 0, random.random() * 6), random.choice(cols), random.choice([3, 4, 6]))
    ball((.42, -.42, .60), .235, m['porcelain']); v = Vector((-.10, -.80, .42)).normalized(); c0 = Vector((.42, -.42, .60)); ball(c0 + v * .170, .115, mat('iris', (.10, .30, .14), 0, .15, coat=1, bump=.2, scale=40, col2=(.3, .42, .12)), (1, 1, 1)); ball(c0 + v * .235, .058, m['black'])
    for s in (1, -1): lathe([(.02, .235), (.10, .225), (.18, .16), (.243, .03), (.250, 0), (.19, .17), (.10, .238), (.02, .25)], mat('lid', (.30, .16, .12), 0, .5, sss=.2), c0, (rad(62 if s > 0 else -166), 0, 0))
@prop
def logo(m):           # brass letters, inlaid
    camera((0, 0, 10), ortho=10.2); light((-5, 4, 6), 900, 2.5, (.85, 1, .9)); light((5, -3, 4), 420, 1.5, (1, .6, .3)); light((0, 6, 3), 420, 3, (.6, .8, 1)); font = bpy.data.fonts.load(ROOT + 'fonts/metamorphous-latin-400-normal.ttf')
    def txt(s, size, loc, off, ext, bev, mt):
        c = bpy.data.curves.new('t', 'FONT'); c.body = s; c.font = font; c.size = size; c.align_x = 'CENTER'; c.offset = off; c.extrude = ext; c.bevel_depth = bev; c.bevel_resolution = 3; c.space_character = 1.04; o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); o.location = loc; c.materials.append(mt)
    g = bpy.data.materials.new('inlay'); g.use_nodes = True; nt = g.node_tree; b = nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = .08; b.inputs['Coat Weight'].default_value = 1; v = nt.nodes.new('ShaderNodeTexVoronoi'); v.inputs['Scale'].default_value = 4.6; co = nt.nodes.new('ShaderNodeTexCoord'); nt.links.new(co.outputs['Object'], v.inputs['Vector']); r = nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.interpolation = 'CONSTANT'; el = r.color_ramp.elements
    pal = [(.36, .012, .03), (.60, .24, .02), (.01, .28, .16), (.52, .25, .24), (.03, .09, .42), (.22, .27, .02), (.5, .52, .55), (.18, .035, .33)]; el[0].color = (*pal[0], 1); el[1].position = .125; el[1].color = (*pal[1], 1)
    for i in range(2, 8): e = el.new(i / 8); e.color = (*pal[i], 1)
    sp = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(v.outputs['Color'], sp.inputs[0]); nt.links.new(sp.outputs[0], r.inputs[0]); nt.links.new(r.outputs[0], b.inputs['Base Color']); nt.links.new(r.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = .30; u = nt.nodes.new('ShaderNodeBump'); u.inputs['Strength'].default_value = .9; u.inputs['Distance'].default_value = .12; u.invert = True; nt.links.new(v.outputs['Distance'], u.inputs['Height']); nt.links.new(u.outputs[0], b.inputs['Normal'])
    txt('Mystic Inlay', 1.62, (0, -.5, 0), .055, .08, .035, m['brass']); txt('Mystic Inlay', 1.62, (0, -.5, .16), .008, .03, .012, g)
def run(names):
    for n in names:
        s = reset(); m = M(); P[n](m); big = n.startswith('warden'); s.render.resolution_x = s.render.resolution_y = 720 if big else 300; s.cycles.samples = 56 if big else 40; s.render.resolution_x, s.render.resolution_y, s.cycles.samples = {'title': (1600, 900, 110), 'logo': (1500, 360, 64)}.get(n, (s.render.resolution_x, s.render.resolution_y, s.cycles.samples)); s.render.filepath = OUT + n + '.png'; bpy.ops.render.render(write_still=True); print('rendered', n, flush=True)
if __name__ == '__main__': run(sys.argv[1:] or list(P))
