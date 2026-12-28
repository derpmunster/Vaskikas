"""Renders the sign, a brass horn on the boards of the brassworks, for the icon and the installers' pictures.

    python3 tools/look/sign.py icon Resources/Brand/icon.png 1 128                square, 1024 pixels
    python3 tools/look/sign.py side installer/pictures/side-250.png 1 128         tall, 534 x 1022
    python3 tools/make_brand.py                                                   all the other sizes, from these two

The last two arguments are the scale and the samples. Half a minute each."""
import bpy, sys, math, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from kit import *
what, out, scale, samples = sys.argv[1], sys.argv[2], float(sys.argv[3]), int(sys.argv[4])
bpy.ops.wm.read_factory_settings(use_empty=True); S = bpy.context.scene; M = mats()
W, H = (1024, 1024) if what == 'icon' else (534, 1022); w, h = 10.0, 10.0 * H / W                                       # the picture is ten units wide; its middle is at 0, 0
horn = 7.6 if what == 'icon' else 7.4; mid = 0.0 if what == 'icon' else 1.6

# the boards, and what holds them
x = -w / 2 - .6
for ww in ((2.3, 2.5, 2.2, 2.4, 2.6) if what == 'icon' else (2.4, 2.1, 2.5, 2.3, 2.5)):
    slab(x + .02, x + ww - .02, -h / 2 - 1, h / 2 + 1, 0, .5, M['oakv'], .05, .03, .5); x += ww
if what == 'side':
    for z in (h / 2 - 1.5, -h / 2 + 1.5):
        slab(-6, 6, z - .42, z + .42, -.16, .1, M['iron'], .04, .02, .4)
        for q in (-3.9, -1.3, 1.3, 3.9): rivet(q, z, -.17, M['iron'], .17)

# the horn: turned on a lathe, hollow, with a rolled rim, rings, and a mouthpiece
def bell(t): return .040 + .012 * t + .20 * max(0, (t - .60) / .40) ** 2.6 + .012 * max(0, (t - .3) / .7)
L = 1.0; outer = [(bell(t), t) for t in [i / 60 for i in range(6, 61)]]
rim = [(bell(1) + .010 * math.cos(a), 1.0 + .010 * math.sin(a)) for a in [-.8 + i * .5 for i in range(9)]]
inner = [(bell(t) - .010, t) for t in [i / 60 for i in range(59, 30, -1)]] + [(.0001, .5)]
cup = [(.0001, -.02), (.030, -.02), (.046, -.012), (.060, -.004), (.064, .004), (.060, .012), (.048, .022), (.036, .05), (.030, .085), (.034, .098)]
brass = material('horn', '#c8882e', '#e6aa4a', '#f8cc72', (.24, .40), 1, (1, 1, 1), 1.6, .05, '#ffe9b4', .5, .5, seedy=False)
parts = [turned(outer + rim + inner, brass, seg=128, dent=.012), turned(cup, brass, seg=96)]
def ring(t, r, k): parts.append(turned([(bell(t) - .002 + r * math.cos(a), t + k * math.sin(a)) for a in [-math.pi / 2 + i * math.pi / 10 for i in range(11)]], brass, seg=96))
for t in (.115, .135, .155): ring(t, .012, .009)
for t in (.42, .445): ring(t, .011, .010)
ring(.60, .012, .012)
hold = bpy.data.objects.new('horn', None); S.collection.objects.link(hold)
for p in parts: p.parent = hold; p.location = (0, -.5, 0)
hold.scale = (horn,) * 3; hold.location = (-.75, -1.55, mid - .78)
from mathutils import Matrix
turn = Matrix.Rotation(math.radians(45), 4, 'Y') @ Matrix.Rotation(math.radians(26), 4, 'X')                            # up to the right, and its mouth a little towards us
hold.rotation_euler = (turn @ Matrix.Rotation(math.radians(90), 4, 'X')).to_euler()

# light: the fire from below, a cooler evening from above, and something for the brass to shine back
light('AREA', (-5, -9, -9), '#ff8a3a', 1300, 6, (0, 0, -1)); light('AREA', (-8, -9, 9), '#ffdcae', 2600, 6, (0, 0, 0)); light('AREA', (9, -7, 7), '#b9c8e0', 700, 6, (1, 0, 1)); light('AREA', (2, -18, 1), '#ffdcb0', 1500, 14, (0, 0, 0))
world = bpy.data.worlds.new('w'); S.world = world; world.use_nodes = True; world.node_tree.nodes['Background'].inputs[0].default_value = rgb('#5b4632'); world.node_tree.nodes['Background'].inputs[1].default_value = .10
cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; D = 34
co.location = (0, -D, 0); co.rotation_euler = (math.pi / 2, 0, 0); cam.sensor_fit = 'HORIZONTAL'; cam.lens = 36 * D / w; cam.clip_end = 200
S.render.engine = 'CYCLES'; S.cycles.samples = samples; S.cycles.use_denoising = True; S.cycles.use_adaptive_sampling = True; S.cycles.device = 'CPU'; S.cycles.max_bounces = 6; S.cycles.sample_clamp_indirect = 4
S.render.resolution_x, S.render.resolution_y = int(W * scale), int(H * scale); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - High Contrast'; S.view_settings.exposure = .25
S.render.image_settings.file_format = 'PNG'; S.render.image_settings.color_mode = 'RGB'; S.render.filepath = str(pathlib.Path(out).resolve()); bpy.ops.render.render(write_still=True)
