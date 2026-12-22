# The Previous Inlayer. Sculpted by function: a face that has been taken apart along the lattice and not all put back.
import bpy, math, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from props import *
def g(x, y, cx, cy, sx, sy): return math.exp(-((x - cx) / sx) ** 2 - ((y - cy) / sy) ** 2)
def build(open_, tilt, zoom, seed):
    s = reset(); random.seed(seed); m = M(); sc = bpy.context.scene; sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.004, .006, .006, 1)
    skin = bpy.data.materials.new('skin'); skin.use_nodes = True; nt = skin.node_tree; b = nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = .36; b.inputs['Subsurface Weight'].default_value = .22; b.inputs['Subsurface Radius'].default_value = (.16, .06, .05); b.inputs['Coat Weight'].default_value = .35; b.inputs['Coat Roughness'].default_value = .2
    at = nt.nodes.new('ShaderNodeVertexColor'); at.layer_name = 'c'; n1 = nt.nodes.new('ShaderNodeTexNoise'); n1.inputs['Scale'].default_value = 7; n1.inputs['Detail'].default_value = 9; n1.inputs['Distortion'].default_value = 1.6
    mx = nt.nodes.new('ShaderNodeMixRGB'); mx.blend_type = 'MULTIPLY'; mx.inputs[0].default_value = .85; r = nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = .36; r.color_ramp.elements[0].color = (.24, .20, .20, 1); r.color_ramp.elements[1].position = .60
    nt.links.new(n1.outputs[0], r.inputs[0]); nt.links.new(at.outputs[0], mx.inputs[1]); nt.links.new(r.outputs[0], mx.inputs[2]); nt.links.new(mx.outputs[0], b.inputs['Base Color'])
    n2 = nt.nodes.new('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value = 26; n2.inputs['Detail'].default_value = 8; bu = nt.nodes.new('ShaderNodeBump'); bu.inputs['Strength'].default_value = .5; bu.inputs['Distance'].default_value = .05; nt.links.new(n2.outputs[0], bu.inputs['Height']); nt.links.new(bu.outputs[0], b.inputs['Normal'])
    NU, NV = 260, 260; V = []; F = []; col = []; my = -.62 - .30 * open_; mh = .10 + .56 * open_; mw = .40 + .06 * open_
    for j in range(NV + 1):
        ph = math.pi * j / NV
        for i in range(NU):
            th = 2 * math.pi * i / NU; x = math.sin(ph) * math.sin(th); y = -math.sin(ph) * math.cos(th); z = math.cos(ph); front = max(0., -y)
            X = x * .84; Z = z * 1.30 if z > 0 else z * (1.35 + .42 * open_); Y = y * .92; ax = abs(X); f = front ** .5; d = 0.
            d += .10 * g(ax, Z, .30, .50, .26, .10) * f                                   # brow
            d -= .52 * g(ax, Z, .335, .17, .20, .20) * f                                   # sockets
            d += .13 * g(ax, Z, .50, -.12, .15, .12) * f - .24 * g(ax, Z, .50, -.50, .17, .34) * f   # cheekbone, hollow
            d += .15 * g(X, Z, 0, .02, .07, .22) * f - .16 * g(ax, Z, .055, -.18, .045, .07) * f      # bridge, slits
            q = (X / mw) ** 2 + ((Z - my) / mh) ** 2; hole = 1 / (1 + math.exp(min(60., (q - 1) * 9))); d -= (.62 * open_ + .10) * hole * f; d += .06 * math.exp(-((q - 1.25) / .3) ** 2) * f
            for k in range(5): d -= .022 * math.exp(-((ax - .10 - .09 * k - .05 * math.sin(5 * Z + k)) / .012) ** 2) * g(0, Z, 0, .80, 1, .16) * f
            nx, ny, nz = x, y, z; V.append((X + nx * d * .35, Y + ny * d, Z + nz * d * .2)); sh = g(ax, Z, .335, .17, .25, .25) + .8 * math.exp(-((q - 1.0) / .7) ** 2) * (Z < -.2)
            c = Vector((.62, .60, .53)).lerp(Vector((.10, .05, .055)), min(1, sh * f)); c = c.lerp(Vector((.008, .003, .004)), min(1, hole * 1.25 * f)); col.append((*c, 1))
    for j in range(NV):
        for i in range(NU): k = (i + 1) % NU; F.append((j * NU + i, j * NU + k, (j + 1) * NU + k, (j + 1) * NU + i))
    tri = []; keep = []                                                                  # lattice cells that were taken out of her
    def cell(X, Z): s_ = .17; b_ = Z / (s_ * .866); a_ = X / s_ - b_ * .5; ia, ib = math.floor(a_), math.floor(b_); return (ia, ib, 1 if (a_ - ia) + (b_ - ib) > 1 else 0)
    gone = set(); rr = random.Random(77)
    for _ in range(26): gone.add(cell(rr.uniform(.12, .78), rr.uniform(-.1, 1.0)))
    for _ in range(9): gone.add(cell(rr.uniform(-.8, -.45), rr.uniform(-.7, .1)))
    for f in F:
        cx = sum(V[i][0] for i in f) / 4; cy = sum(V[i][1] for i in f) / 4; cz = sum(V[i][2] for i in f) / 4
        if cy < -.05 and cell(cx, cz) in gone and not (abs(abs(cx) - .335) < .17 and abs(cz - .17) < .17): continue
        keep.append(f)
    me = bpy.data.meshes.new('h'); me.from_pydata(V, [], keep); me.update(); ca = me.color_attributes.new('c', 'FLOAT_COLOR', 'POINT')
    for i, c in enumerate(col): ca.data[i].color = c
    o = bpy.data.objects.new('h', me); bpy.context.collection.objects.link(o); fin(o, skin); so = o.modifiers.new('s', 'SOLIDIFY'); so.thickness = .03; parts = [o]
    void = mat('void', (.001, .0008, .0008), 0, 1.0, ior=1.0); parts.append(ball((0, .16, .05), .70, void, (.98, .92, 1.42)))
    for k in range(13):                                                                  # a few stones have been put where they do not go
        X = rr.uniform(.12, .7); Z = rr.uniform(-.05, .95); parts.append(prism([(0, 0), (.13, 0), (.065, .112)], .05, m[rr.choice(['teal', 'red', 'brass', 'porcelain'])], (X, -.92 * math.sqrt(max(.05, 1 - (X / .84) ** 2 - (Z / 1.3) ** 2)) + .06, Z), (0, rr.random() * 6, rad(38) * X), .01))
    for sx in (-1, 1):                                                                   # eyes: too deep, too small, wet
        e = (sx * .335, -.42, .17); parts.append(ball(e, .115, mat('e', (.50, .47, .40), 0, .06, coat=1, sss=.1, bump=.1, col2=(.35, .10, .08)))); parts.append(ball((e[0] - sx * .012, e[1] - .102, e[2] + .004), .026, m['black'], (1, .5, 1))); parts.append(ball((e[0] - sx * .004, e[1] - .117, e[2] + .012), .007, mat('gl', (1, 1, .9), 0, .3, emit=22)))
    t = mat('t', (.50, .42, .24), 0, .22, coat=.7, bump=.2, scale=26, col2=(.22, .13, .06))
    for row, (sg, n) in enumerate(((1, 17), (-1, 15))):                                  # teeth, more than there is room for
        for k in range(n):
            u = (k - (n - 1) / 2) / ((n - 1) / 2); X = mw * .90 * math.sin(u * 1.42); Z = my + sg * mh * .90 * math.cos(u * 1.35); L = random.uniform(.13, .25) * (.55 + .55 * open_); y0 = -.80 + .30 * u * u + (.06 if sg < 0 else 0); w = random.uniform(.028, .042)
            parts.append(tube([(X, y0 + .05, Z + sg * .05), (X * .97, y0 - .015, Z - sg * L * .5), (X * .93 + random.uniform(-.02, .02), y0 + .01, Z - sg * L)], w, t, radii=[1.1, 1, .28]))
    for k in range(120):                                                                 # hair, soaked
        a = random.uniform(-2.5, 2.5); r0 = .80; x0 = r0 * math.sin(a) * .9; y0 = -.25 * math.cos(a) + .12; pts = [(x0 * .3, y0 * .4, 1.26), (x0 * .8, y0 - .12, 1.12), (x0 * 1.10, y0 - .20, .55)]; z = .55
        for q in range(4): z -= random.uniform(.38, .6); pts.append((pts[-1][0] * random.uniform(.96, 1.10) + random.uniform(-.05, .05), pts[-1][1] + random.uniform(-.07, .07), z))
        parts.append(tube(pts, random.uniform(.007, .017), m['hair'], radii=[1, 1.2, 1.2, 1, .8, .6, .2]))
    for k in range(9): x = random.uniform(-.42, .42); parts.append(tube([(x * .4, -.62, 1.22), (x, -.93, .8), (x * 1.1 + .03, -1.0, .2), (x * 1.05, -.98, -.35 - random.random() * .5)], .009, m['hair'], radii=[1, 1.2, 1, .2]))
    parts.append(tube([(0, .25, -1.0), (0, .35, -1.9), (0, .5, -3.2)], .34, skin, radii=[1.0, .8, 1.4]))
    root = bpy.data.objects.new('r', None); bpy.context.collection.objects.link(root)
    for p in parts: p.parent = root
    root.rotation_euler = (rad(-7), rad(tilt), rad(tilt * .3))
    for sx in (-1, 1):                                                                   # hands on your side of the glass
        px, pz = sx * (1.20 - .12 * open_), -.55 + .15 * sx; b0 = Vector((px, -1.5, pz)); tube([(px * 1.35, .8, -2.6), (px * 1.25, -.5, -1.6), b0], .13, skin, radii=[1.3, 1, .9]); ball(b0, .19, skin, (1, .5, 1.15))
        for q in range(5): a = 1.57 + sx * (q - 1.8) * -.36; l = .74 - .07 * abs(q - 2) - (.26 if q == 4 else 0); d = Vector((math.cos(a), 0, math.sin(a))); tube([b0 + d * .1, b0 + d * (l * .45) + Vector((0, -.17, 0)), b0 + d * (l * .8) + Vector((0, -.15, 0)), b0 + d * l + Vector((0, -.02, 0))], .05, skin, radii=[1.25, 1.05, .95, .55]); ball(b0 + d * (l * .47) + Vector((0, -.15, 0)), .056, skin); ball(b0 + d * l + Vector((0, -.06, 0)), .034, m['black'], (1, .5, 1.6))
    d = bpy.data.cameras.new('c'); d.lens = 30; c = bpy.data.objects.new('c', d); bpy.context.collection.objects.link(c); c.location = (.05, -4.5 + zoom, -.30); c.rotation_euler = (Vector((0, 0, -.18)) - Vector(c.location)).to_track_quat('-Z', 'Y').to_euler(); sc.camera = c
    light((-.5, -3.0, -2.6), 95, .5, (.80, 1, .86), (0, 0, 0)); light((3.0, 1.0, 1.8), 170, .7, (1, .42, .22)); light((-3, .8, 2.4), 120, .8, (.35, .75, .85)); light((.3, -3.4, 1.8), 16, .4, (.8, .95, .9)); return s
if __name__ == '__main__':
    fr = [(0.0, 3, 0.0), (0.12, -6, .3), (0.45, 9, .8), (0.85, -12, 1.25), (1.0, 15, 1.6), (0.92, -17, 1.8)]
    for i in (map(int, sys.argv[1:]) if len(sys.argv) > 1 else range(len(fr))):
        s = build(*fr[i], 100 + i); s.render.resolution_x = 960; s.render.resolution_y = 860; s.cycles.samples = 40; s.render.filepath = OUT + 'prev%d.png' % i; bpy.ops.render.render(write_still=True); print('rendered prev', i, flush=True)
