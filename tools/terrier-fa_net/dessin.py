# Vignette de fa_link pour Le Terrier (144 x 80) : la tour, les ondes du réseau, l Amiga.
import cairocffi as cairo, random
W, H = 144, 80
s = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H); c = cairo.Context(s)
g = cairo.LinearGradient(0, 0, 0, H); g.add_color_stop_rgb(0, .05, .06, .18); g.add_color_stop_rgb(1, .16, .10, .26)
c.set_source(g); c.paint()
random.seed(3)
for _ in range(25):
    c.set_source_rgb(.7, .7, .9); c.rectangle(random.randint(0, W), random.randint(0, 34), 1, 1); c.fill()
# la tour (PC)
c.set_source_rgb(.62, .64, .70); c.rectangle(8, 22, 26, 44); c.fill()
c.set_source_rgb(.38, .40, .46); c.rectangle(11, 27, 20, 3); c.fill(); c.rectangle(11, 33, 20, 3); c.fill()
c.set_source_rgb(.3, 1, .4); c.rectangle(13, 58, 3, 2); c.fill()
# l'Amiga 1200 : un coin beige avec clavier
c.set_source_rgb(.85, .82, .72)
c.move_to(84, 66); c.line_to(138, 66); c.line_to(136, 54); c.line_to(90, 50); c.close_path(); c.fill()
c.set_source_rgb(.55, .53, .47)
for r in range(3):
    for k in range(9):
        c.rectangle(92 + k * 5 + r, 54 + r * 3.5, 4, 2.6); c.fill()
c.set_source_rgb(.85, .25, .25); c.rectangle(130, 62, 3, 2); c.fill()
# le réseau : des arcs, comme des ondes
import math
c.set_line_width(2)
for k, r in enumerate((10, 17, 24)):
    c.set_source_rgb(.35 + .2 * k, .75, 1.0)
    c.arc(61, 60, r, math.pi * 1.15, math.pi * 1.85); c.stroke()
c.set_source_rgb(.3, .8, 1); c.arc(61, 60, 2.5, 0, 2 * math.pi); c.fill()
for x, y in ((40, 58), (82, 54)):
    c.set_source_rgb(1, .85, .4); c.rectangle(x - 2, y - 2, 4, 4); c.fill()
# le titre
c.select_font_face("DejaVu Sans Mono", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD); c.set_font_size(17)
c.set_source_rgb(.05, .03, .1); c.move_to(45, 21); c.show_text("fa_net")
c.set_source_rgb(1, .80, .30); c.move_to(44, 20); c.show_text("fa_net")
c.set_font_size(8); c.set_source_rgb(.75, .75, .9); c.move_to(48, 31); c.show_text("PC ~> THEA1200")
s.write_to_png("vignette.png")
