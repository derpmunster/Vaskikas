"""Renders the rooms of the Scene (Resources/Look), one for each page, with Blender as a Python module (pip install bpy, 5.3).

    ROOM=synth python3 tools/look/hall.py night synth.png 1 96        room: synth, fx, runs or presets. About four minutes on four cores

    ROOM=synth TAB=bare ... panel_bare.png            only the boards behind the players' controls, for their other tabs: bare, blend or wind

Then each is saved as a JPEG of quality 93 without color subsampling. Frames, knobs and the hearth stand where the pages have them
(units of the 1840 x 880 design, a hundredth of them here): move a control in the code, and its room has to be rendered again."""
import bpy, sys, math, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import kit; from kit import *
import os
mood, out, scale, samples = sys.argv[1], sys.argv[2], float(sys.argv[3]), int(sys.argv[4]); room = os.environ.get('ROOM', 'synth'); TAB = os.environ.get('TAB', 'tone')
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; M = mats(); r = kit.R
P = {'night': dict(fire=1.0, day=.10, dayc='#7f98b8', fill=.05, haze='#2a1710', far=.35),
     'smoke': dict(fire=.75, day=1.0, dayc='#a9bccb', fill=.25, haze='#5b6468', far=1.0),
     'legend': dict(fire=1.5, day=.45, dayc='#6f8fd0', fill=.18, haze='#5a2f2a', far=.7)}[mood]
bold = 1.6 if mood == 'legend' else 1.0

def beam():
    slab(-1.5, 20, -.71, .4, -.35, .5, M['oak'], .05, .035 * bold, .35)
    for x in (4.25, 9.95, 15.32):
        slab(x - .1, x + .1, -.76, .4, -.42, -.3, M['iron'], .02, .012, .2)
        for z in (-.12, -.6): rivet(x, z, -.43, M['iron'], .05 * bold)

def board(x0, x1, z0, z1, n, mat='oakv', straps=True):
    w = (x1 - x0) / n; x = x0
    for i in range(n):
        ww = w * r.uniform(.8, 1.2) if i < n - 1 else x1 - x
        slab(x + .008, x + ww - .008, z0 + r.uniform(-.03, .03), z1, r.uniform(-.02, .02), .15, M[mat], .02, .014 * bold, .4); x += ww

def furnace():
    yb = .25; x0, x1, a0, a1 = 4.62, 8.28, 4.8, 8.0; top, bot = -1.36, -4.56
    for q in ((x0 - .1, a0, -4.9, .2), (a1, x1 + .1, -4.9, .2), (a0, a1, top, .2), (a0, a1, -4.9, bot)): slab(*q, yb + .06, yb + .1, M['mortar'], 0, 0, 1)
    h, w = .17, .44; z = -.6; row = 0
    while z > -5.0:
        x = x0 - (w / 2 if row % 2 else 0)
        while x < x1:
            a, b = max(x, x0), min(x + w, x1); c = (a + b) / 2
            inside = a0 - .16 < c < a1 + .16 and bot < z - h / 2 < top + .12
            if not inside and b - a > .1: slab(a + .008, b - .008, z - h + .008, z - .008, yb + r.uniform(-.05, .03) * bold, yb + .5, M['brick'], .022, .012 * bold, .2)
            x += w
        z -= h; row += 1
    # the iron mouth, with its lintel arch of standing bricks
    for a, b, c, d in ((a0 - .16, a0 + .0, bot - .08, top + .1), (a1, a1 + .16, bot - .08, top + .1), (a0 - .22, a1 + .22, bot - .16, bot)):
        slab(a, b, c, d, yb - .16, yb + .3, M['iron'], .03, .012, .3)
    slab(a0 - .1, a1 + .1, top - .06, top + .1, yb - .14, yb + .3, M['iron'], .03, .012, .3)
    n = 15
    for i in range(n):
        x = a0 - .16 + (a1 - a0 + .32) * (i + .5) / n; u = (x - 6.4) / 1.76; o = slab(-.1, .1, -.16, .16, yb - .12, yb + .3, M['brick'], .02, .012, .12); o.location = (x, 0, top + .13 + .07 * (1 - u * u)); o.rotation_euler = (0, u * .32, 0)
    for x in (a0 - .08, a1 + .08):
        for z in (-1.6, -2.95, -4.3): rivet(x, z, yb - .17, M['iron'], .05 * bold)
    # inside: a vault of brick, a bed of coals, the fire
    for (a, b, c, d, e, f) in ((a0 - .3, a0, bot - .3, top + .5, .5, 3.4), (a1, a1 + .3, bot - .3, top + .5, .5, 3.4), (a0 - .3, a1 + .3, top - .16, top + .4, .3, 3.6), (a0 - .3, a1 + .3, bot - .3, bot, .5, 3.4)): slab(a, b, c, d, e, f, M['mortar'], 0, .02, .4)
    h = .2
    for rw in range(17):
        x = a0 - (.2 if rw % 2 else 0)
        while x < a1: slab(x + .01, x + .39, bot + rw * h + .01, bot + (rw + 1) * h - .01, 3.0 + r.uniform(-.06, .03), 3.4, M['brick'], .02, .012, .2); x += .4
    hot = [embers('h1', .5), embers('h2', 1.0), embers('h3', 1.8)]
    for i in range(900):
        x, y = r.uniform(a0 + .02, a1 - .02), r.uniform(.45, 2.9); d = 1 - abs(x - 6.4) / 1.75; z = bot + .02 + .62 * d ** .7 * (.35 + .65 * min(1, (y - .3) / 1.4)) + r.uniform(-.06, .05); q = r.uniform(.04, .1)
        m = M['coal'] if r.random() < .3 else hot[min(2, int(r.random() ** 1.6 * 3.0))]
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=q, location=(x, y, z), rotation=(r.random() * 6, r.random() * 6, 0)); o = bpy.context.object; o.scale = (r.uniform(.7, 1.3), r.uniform(.7, 1.3), r.uniform(.6, 1)); o.data.materials.append(m)
    F = P['fire']
    fm = bpy.data.materials.new('flame'); fm.use_nodes = True; t = fm.node_tree; N = t.nodes; L = t.links; N.clear()
    co = N.new('ShaderNodeTexCoord'); sx = N.new('ShaderNodeSeparateXYZ'); L.new(co.outputs['Generated'], sx.inputs[0]); rp = N.new('ShaderNodeValToRGB'); e = rp.color_ramp.elements; e[0].position = 0; e[0].color = (1, .5, .12, 1); e[1].position = 1; e[1].color = (.6, .03, 0, 1); q = e.new(.45); q.color = (1, .2, .015, 1); L.new(sx.outputs['Z'], rp.inputs['Fac'])
    em = N.new('ShaderNodeEmission'); em.inputs[1].default_value = 2.6; L.new(rp.outputs[0], em.inputs[0]); tr = N.new('ShaderNodeBsdfTransparent'); mx = N.new('ShaderNodeMixShader'); lw = N.new('ShaderNodeLayerWeight'); lw.inputs[0].default_value = .35
    inv = N.new('ShaderNodeMath'); inv.operation = 'MULTIPLY_ADD'; inv.inputs[1].default_value = -.62; inv.inputs[2].default_value = .62; L.new(lw.outputs['Facing'], inv.inputs[0]); fade = N.new('ShaderNodeMapRange'); fade.inputs['From Min'].default_value = 1; fade.inputs['From Max'].default_value = .35; L.new(sx.outputs['Z'], fade.inputs[0]); mu = N.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; L.new(inv.outputs[0], mu.inputs[0]); L.new(fade.outputs[0], mu.inputs[1])
    L.new(mu.outputs[0], mx.inputs[0]); L.new(tr.outputs[0], mx.inputs[1]); L.new(em.outputs[0], mx.inputs[2]); o = N.new('ShaderNodeOutputMaterial'); L.new(mx.outputs[0], o.inputs[0])
    for i in range(0):                                      # (the flames are drawn by the window: they follow the pad)
        x = 6.4 + r.gauss(0, .55); x = min(7.5, max(5.3, x)); hh = (1.5 - .9 * abs(x - 6.4)) * r.uniform(.55, 1.05) * (.7 + .3 * F); wd = r.uniform(.12, .24); ph = r.uniform(0, 6)
        pr = [(wd * math.sin(math.pi * min(1, .12 + u ** .8)) ** .8 * (1 - u * .55) + .002, u * hh) for u in [j / 14 for j in range(15)]]; pr[-1] = (.001, hh)
        o = turned(pr, fm, (x, r.uniform(.9, 2.3), bot + .3), 'z', 24)
        for v in o.data.vertices: u = v.co.z / hh; v.co.x += .16 * u * math.sin(ph + 4.2 * u) ; v.co.y += .1 * u * math.cos(ph + 3 * u)
        o.visible_shadow = False
    light('POINT', (6.4, 1.5, bot + 1.0), '#ff7a26', 260 * F, .6); light('POINT', (5.7, 1.1, bot + .7), '#ff5a14', 20 * F, .3); light('POINT', (7.2, 1.9, bot + .8), '#ffa040', 24 * F, .3)
    light('AREA', (6.4, .1, -3.6), '#ff8433', 700 * F, 2.6, (6.4, -8, -5.2), 1.2)      # what falls out of the mouth, on bench and boards

def hammer(x, y, s=1):
    """A tilt hammer: a tree for a helve, an iron head as large as a person, a cast block under it."""
    slab(x - 1.6 * s, x + 1.5 * s, -1.62 * s - 0, -1.38 * s, y - .13, y + .13, M['oak'], .04, .03, .3).rotation_euler = (0, 0, 0)
    slab(x + 1.1 * s, x + 1.55 * s, -2.05 * s, -1.05 * s, y - .25, y + .25, M['iron'], .05, .03, .25)
    slab(x + .95 * s, x + 1.7 * s, -2.9 * s, -2.2 * s, y - .4, y + .4, M['iron'], .06, .03, .3)
    for a in (-.45,): slab(x + a * s, x + (a + .22) * s, -3.2 * s, -.6 * s, y - .3, y - .08, M['oakv'], .03, .03, .3)

def hall():
    W = 26
    slab(8.0, 26, -4.4, -4.1, 2, 60, M['stone'], .02, .05, .9)                                     # floor
    for i in range(2):                                                                              # posts and trusses, going back
        y = 16 + i * 12
        for x in (6.2, 14.3, 22.4): slab(x - .2, x + .2, -4.2, 3, y - .2, y + .2, M['oakv'], .04, .05, .5)
        slab(4, 30, .55, 1.0, y - .22, y + .22, M['oak'], .05, .06, .6)
    y = 44; slab(-8, 40, -5, -1.2, y, y + .5, M['stone'], .02, .05, 1.5)                            # far wall, with arched windows
    pane = glow('pane', P['dayc'], 1.3 * P['far'] + .14)
    for x in range(-4, 40, 5):
        mesh('win', [(x, y - .1, -1), (x + 3.2, y - .1, -1), (x + 3.2, y - .1, 3.4), (x + 1.6, y - .1, 5), (x, y - .1, 3.4)], [(0, 1, 2, 3, 4)], pane)
        for k in range(1, 4): slab(x + k * .8 - .05, x + k * .8 + .05, -1, 5, y - .3, y - .2, M['iron'], 0, .02, 1)
        for z in (.4, 1.8, 3.2): slab(x, x + 3.2, z - .05, z + .05, y - .3, y - .2, M['iron'], 0, .02, 1)
        slab(x + 3.2, x + 5, -1.3, 7, y - .4, y, M['stone'], .05, .05, 1.2)
    for i, (x, y) in enumerate(()): hammer(x, y, 1.0 + .012 * y)
    for x, y, q in ():                          # kettles on hooks
        turned([(.001, -.95 * q), (.6 * q, -.85 * q), (.95 * q, -.4 * q), (q, .1 * q), (.92 * q, .5 * q), (1.02 * q, .56 * q), (.9 * q, .5 * q), (.9 * q, 0)], M['copper'], (x, y, -.95), 'z', dent=.05)
        tube([(x - q * .9, y, -.95 + .5 * q), (x - q * .7, y, -.95 + 1.5 * q), (x + q * .7, y, -.95 + 1.5 * q), (x + q * .9, y, -.95 + .5 * q)], .02, M['iron']); tube([(x, y, -.95 + 1.3 * q), (x, y, 0), (x, y, 1), (x, y, 2)], .015, M['iron'])
    D = P['day']
    light('AREA', (22, 16, 9), P['dayc'], 9000 * D, 8, (12, 8, -3)); light('AREA', (13, 34, 5), P['dayc'], 9000 * D, 12, (13, 10, -3))
    light('POINT', (15, 24, -3.2), '#ff7a26', 1500 * P['fire'], 1)   # fires further in

def horn(at, s):
    """A wound natural horn on its peg."""
    pts, tp = [], []; n = 40
    for i in range(n):
        u = i / (n - 1); a = 2 * math.pi * 1.75 * u + 1.2; q = 1 - .05 * u; pts.append((at[0] + s * q * math.cos(a), at[1] - .12 * u, at[2] + s * q * math.sin(a))); tp.append(.55 + 1.2 * u ** 3)
    tube(pts, .045 * s / .62, M['brass'], tp)

def bench():
    slab(-1.5, 20, -4.93, -4.8, -.62, .4, M['oak'], .05, .03 * bold, .3)                             # the top: a plank with a worn edge
    slab(-1.5, 20, -9.6, -4.9, .12, .3, M['mortar'], 0, 0, 2)
    def drawer(x0, x1, y0, y1):
        a, b, c, d = x0 / 100 - .13, x1 / 100 + .13, -y1 / 100, -y0 / 100
        slab(a, b, c, d, -.08 + r.uniform(-.02, .02), .1, M['drawer'], .035, .012 * bold, .35)
        for x in (a, b):
            for z, k in ((d, -1), (c, 1)): 
                g = 1 if x == a else -1; slab(min(x, x + g * .16), max(x, x + g * .16), min(z, z + k * .1), max(z, z + k * .1), -.13, -.05, M['iron'], .012, .006, .1)
    for q in ((40, 520), (560, 1040), (1080, 1320), (1360, 1520), (1560, 1800)): drawer(*q, 498, 634)
    for q in ((40, 200), (240, 400), (440, 840), (880, 1120), (1160, 1520), (1560, 1800)): drawer(*q, 645, 874)
    slab(-1.5, 20, -9.6, -8.77, -.2, .2, M['oak'], .04, .02, .4)

def slate():
    x0, x1, z0, z1 = 8.42, 18.16, -4.8, -2.68
    slab(x0, x1, z0, z1, .02, .1, M['slate'], .01, .008, .4)
    for a, b, c, d in ((x0 - .1, x1 + .1, z1 - .02, z1 + .08), (x0 - .1, x0 + .03, z0, z1), (x1 - .03, x1 + .1, z0, z1)): slab(a, b, c, d, -.12, .1, M['oak'], .025, .012 * bold, .3)

KN = [('L', x, 146) for x in range(900, 1741, 120)] + [('S', x, y) for y in (202, 303, 404) for x in (80, 160, 240, 320, 400) if not (y == 404 and x > 240)] + [('S', x, 564) for x in (80, 160, 240, 320, 400, 480, 760, 840, 920, 1000, 1120, 1200, 1280, 1400, 1480, 1600, 1680, 1760)] + [('S', 72, 768), ('S', 272, 768)]
def knob(kind, px, py):
    """Four castings, none quite round, none set quite straight."""
    q = .41 if kind == 'L' else .225; c = 3 if kind == 'L' else r.randrange(4); y0 = -.1 if py > 490 else -.05 if kind == 'S' else -.05
    prof = [[(1, 0), (1, -.42), (.93, -.55), (.8, -.6), (.74, -.5), (.4, -.46), (.0001, -.47)],
            [(1.02, 0), (.98, -.3), (.9, -.55), (.84, -.62), (.78, -.55), (.5, -.62), (.0001, -.66)],
            [(1, 0), (1, -.2), (.88, -.28), (.86, -.55), (.78, -.63), (.6, -.58), (.0001, -.52)],
            [(.98, 0), (1.02, -.25), (.95, -.5), (.82, -.6), (.6, -.63), (.3, -.61), (.0001, -.6)]][c]
    turned([(1.13, .06), (1.13, -.05), (1.02, -.07)], M['iron'], (px / 100, y0 + .03, -py / 100), scale=q, dent=.02)
    turned(prof, M['brass'], (px / 100, y0, -py / 100), scale=q, dent=r.uniform(.006, .014), tilt=(r.uniform(-.03, .03), r.uniform(0, 6.28), r.uniform(-.03, .03)))
    if False:
        n = 26
        for i in range(n): a = 2 * math.pi * i / n; o = slab(-.018, .018, -.03, .03, -.17, 0, M['brass'], .008, .003, .2); o.location = (px / 100 + math.cos(a) * q * 1.0, y0, -py / 100 + math.sin(a) * q * 1.0); o.rotation_euler = (0, -a, 0)

M['matte'] = material('matte', '#2c260d', '#352e11', '#3e3616', (.72, .82), .55, (1, 1, 1), 1.2, .05, seedy=False)
def plate(x0, y0, x1, y1, studs=True):
    """A plate of matte, dark brass, in the units of the design."""
    slab(x0 / 100, x1 / 100, -y1 / 100, -y0 / 100, .06, .2, M['matte'], .02, .008, .4)
    for x in (x0 / 100 + .12, x1 / 100 - .12):
        for y in (y0 / 100 + .12, y1 / 100 - .12):
            if studs: rivet(x, -y, .05, M['matte'], .035)

def framed(x0, y0, x1, y1):
    """A slate in a wooden frame."""
    a, b, c, d = x0 / 100, x1 / 100, -y1 / 100, -y0 / 100; slab(a, b, c, d, .02, .1, M['slate'], .01, .008, .4)
    for q in ((a - .11, b + .11, d - .01, d + .1), (a - .11, b + .11, c - .1, c + .01), (a - .11, a + .01, c, d), (b - .01, b + .11, c, d)): slab(*q, -.1, .12, M['oak'], .025, .012, .3)

def wall():
    slab(-1.5, 20, -9.6, -.6, .5, .6, M['mortar'], 0, 0, 2)
    w, z = .92, -.66; n = 0
    while z > -9.4: slab(-1.5, 20, z - w + .015, z, .2 + r.uniform(-.015, .015), .4, M['drawer'], .03, .012, .4); z -= w; n += 1

if room == 'synth':
    beam(); board(.22, 4.56, -4.85, -.66, 5); furnace(); hall(); slate(); bench()
    for a, b in ((.22, 4.56),):
        for z in (-1.0,): pass
    for k in KN[:8]: knob(*k)
    fixed = set(bpy.data.objects)
    for k in KN[8:21]: knob(*k)                                                                         # the Tone tab of the players
    if TAB != 'tone':
        for o in set(bpy.data.objects) - fixed: bpy.data.objects.remove(o)
    for k in KN[21:]: knob(*k)
    for k in {'blend': [('S', x, 256) for x in range(80, 401, 80)], 'wind': [('S', x, y) for y in (202, 303) for x in range(80, 401, 80)]}.get(TAB, []): knob(*k)
    # behind the eight large knobs: one plate of matte, dark brass, so that nothing but the knobs shines there
    M['matte'] = material('matte', '#2c260d', '#352e11', '#3e3616', (.72, .82), .55, (1, 1, 1), 1.2, .05, seedy=False)
    slab(8.36, 18.26, -2.64, -.62, .1, .2, M['matte'], .02, .008, .4)
    for x in (8.56, 18.06):
        for z in (-.9, -2.42): rivet(x, z, .09, M['matte'], .045)
elif room == 'fx':
    beam(); wall()
    slab(.22, 18.18, -1.36, -.8, .06, .2, M['iron'], .02, .008, .4)                                     # the bar that the chain of effects hangs on
    for q in ((24, 142, 376, 418), (386, 142, 656, 418), (666, 142, 936, 418), (946, 142, 1456, 418), (1466, 142, 1816, 418), (946, 428, 1816, 868)): plate(*q)
    framed(34, 432, 926, 862)
    for y, xs in ((232, (440, 520, 600, 720, 800, 880, 1520, 1600, 1680, 1760)), (344, (80, 160, 240, 320, 440, 520, 720, 1000, 1080, 1160, 1240, 1320, 1400, 1520)), (508, (1000, 1080, 1160))):
        for x in xs: knob('S', x, y)
elif room == 'runs':
    beam(); wall(); framed(34, 86, 686, 866); framed(714, 163, 1806, 436); plate(708, 448, 1816, 566); plate(708, 576, 1136, 868); plate(1146, 576, 1816, 868)
    for x in (760, 840, 920, 1000): knob('S', x, 744)
else:
    beam(); wall(); framed(24, 86, 446, 866); framed(474, 86, 1326, 866)
    plate(1350, 86, 1816, 246); plate(1350, 256, 1816, 606); plate(1350, 616, 1816, 868)
slab(-3, .2, -9, .5, .6, .7, M['stone'], 0, .02, .5); slab(18.2, 21, -9, -2.6, .3, .4, M['stone'], 0, .02, .5)
# light
light('AREA', (9.2, -14, 3.0), '#ffd9b0', {'night': 500, 'smoke': 1500, 'legend': 1300}[mood], 9, (9.2, 0, -4.4))          # so that brass has something to shine back
for y, k in ((9, .10), (18, .22), (30, .4)):                                                                                  # smoke, thicker the further in
    m = bpy.data.materials.new('haze'); m.use_nodes = True; N = m.node_tree.nodes; N.clear(); t = N.new('ShaderNodeBsdfTransparent'); e = N.new('ShaderNodeEmission'); e.inputs[0].default_value = rgb(P['haze']); e.inputs[1].default_value = {'night': .35, 'smoke': 1.0, 'legend': .9}[mood]; x = N.new('ShaderNodeMixShader'); x.inputs[0].default_value = k * {'night': .6, 'smoke': 1.5, 'legend': 1.2}[mood]
    o = N.new('ShaderNodeOutputMaterial'); L = m.node_tree.links; L.new(t.outputs[0], x.inputs[1]); L.new(e.outputs[0], x.inputs[2]); L.new(x.outputs[0], o.inputs[0]); q = mesh('haze', [(6, y, -5), (50, y, -5), (50, y, 12), (6, y, 12)], [(0, 1, 2, 3)], m); q.visible_shadow = False; q.visible_diffuse = False; q.visible_glossy = False
w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = rgb(P['dayc']); w.node_tree.nodes['Background'].inputs[1].default_value = P['fill'] * 1.6
light('AREA', (20, -9, 5), P['dayc'], 5200 * (P['day'] * .7 + .12), 6, (12, 0, -4)); light('AREA', (4.4, -7, .5), '#ffb06a', 2600 * P['fire'], 3, (7, 0, -5.0))
# the camera: what stands at y = 0 lies exactly on the design's grid
D = 24; cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co
CZ = -2.0; co.location = (9.2, -D, CZ); co.rotation_euler = (math.pi / 2, 0, 0); cam.lens = 36 * D / 18.4; cam.shift_y = (-4.4 - CZ) / 18.4; cam.clip_end = 300; cam.dof.use_dof = True; cam.dof.focus_distance = D; cam.dof.aperture_fstop = cam.lens / 1000 / .32      # what is far in is soft
S.render.engine = 'CYCLES'; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.max_bounces = 5; S.cycles.use_adaptive_sampling = True; S.cycles.sample_clamp_indirect = 4; S.cycles.device = 'CPU'
S.render.resolution_x = int(1840 * scale); S.render.resolution_y = int(880 * scale); S.view_settings.view_transform = 'AgX'; S.view_settings.look = {'night': 'AgX - High Contrast', 'smoke': 'AgX - Medium High Contrast', 'legend': 'AgX - Punchy'}[mood] ; S.view_settings.exposure = {'night': .1, 'smoke': .15, 'legend': .4}[mood]
bpy.ops.wm.save_as_mainfile(filepath="/tmp/hall.blend") if len(sys.argv) > 5 else None; S.render.filepath = out
if TAB != 'tone':                                                                                        # only the boards of the players: PANEL in the units of the design
    x0, y0, x1, y1 = 24, 156, 456, 476; S.render.use_border = S.render.use_crop_to_border = True
    S.render.border_min_x, S.render.border_max_x, S.render.border_min_y, S.render.border_max_y = x0 / 1840, x1 / 1840, 1 - y1 / 880, 1 - y0 / 880
S.render.image_settings.file_format = 'PNG'; bpy.ops.render.render(write_still=True)
