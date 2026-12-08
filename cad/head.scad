// HEAD pointer: a ring with a "HEAD" flag that sits on top of a candle's socket collar.
// Move it one candle further every Advent Sunday (git checkout advent-2 ...): lift the ring over the candle and
// its flame and put it over the next one.
// The recess underneath fits over the collar, so the ring is centred by the collar and held by its own weight;
// the bore is wide enough for the candles with wax drips.
//
// Two flag styles:
//   style="upright"  the flag stands up, "HEAD" inlaid on its side; many colour changes (one pair per text layer)
//   style="flat"     the flag is a low block flush with the top of the ring, "HEAD" raised on top; exactly one
//                    colour change, read from above like the branch names on the wreath
//   openscad -D 'style="flat"' -D 'part="body"' -o stl/head_flat_body.stl head.scad
//   openscad -D 'style="flat"' -D 'part="text"' -o stl/head_flat_text.stl head.scad
//   (style="upright" gives stl/head_body.stl and stl/head_text.stl)
// Print lying flat, recess down, no supports.
// With tag rings (tag.scad) on the collars the ring sits on the tag ring instead: same diameter as the collar.

include <params.scad>
use <git_label.scad>

part = "all";       // all | body | text
style = "upright";  // upright | flat

ring_h    = 8;
recess_h  = 3;      // how far the ring reaches down over the collar
flag_len  = 26;
flag_t    = 2.4;    // upright: thickness of the flag
flag_w    = 10;     // flat: width of the flag
text_size = 5;
text_h    = 0.6;    // flat: how far the letters stand up

collar_d  = candle_d + 2 * (fit_clearance + socket_wall);   // as in wreath.scad
recess_r  = collar_d / 2 + 0.3;
bore_r    = candle_d / 2 + 1.8;   // wax drips stand out up to about 1.3 mm
ro        = recess_r + 1.6;
// The recess ends in a 45-degree chamfer instead of a flat ceiling: a flat ceiling leaves the inner perimeters
// hanging 1.3 mm over air, they sag and string. The chamfer starts lower, so the ring still rests on the outer
// edge of the collar (or tag ring) recess_h above its underside.
recess_seat = recess_h - (recess_r - collar_d / 2);

text_x    = ro - 0.5 + (flag_len - 4) / 2 + 1;

// --- upright flag ---------------------------------------------------------------------------------

module upright_flag() {
    // git-style label: box attached to the ring, pointed at the free end
    translate([ro - 0.5, -flag_t / 2, 0])
        rotate([90, 0, 0]) mirror([0, 0, 1])
            linear_extrude(flag_t)
                polygon([[0, 0], [flag_len - 4, 0], [flag_len, ring_h / 2], [flag_len - 4, ring_h], [0, ring_h]]);
}

// Text on the -y face of the flag, readable from that side.
module upright_text() {
    intersection() {
        upright_flag();
        translate([text_x, -flag_t / 2 + inlay, ring_h / 2])
            rotate([90, 0, 0])
                linear_extrude(inlay + 1)
                    text("HEAD", size = text_size, font = font, halign = "center", valign = "center");
    }
}

// --- flat flag ------------------------------------------------------------------------------------

module flat_outline() {
    translate([ro - 0.5, 0]) git_label(flag_len, flag_w);
}

// Block as tall as the ring, open underneath (the top bridges over), so the letters are the only thing above it.
module flat_flag() {
    difference() {
        linear_extrude(ring_h) flat_outline();
        translate([0, 0, -1]) linear_extrude(ring_h - 1.6 + 1) difference() {
            offset(delta = -1.6) flat_outline();
            circle(r = ro + 1);
        }
    }
}

module flat_text() {
    translate([text_x, 0, ring_h]) linear_extrude(text_h)
        text("HEAD", size = text_size, font = font, halign = "center", valign = "center");
}

// --- assembly -------------------------------------------------------------------------------------

module ring() {
    difference() {
        cylinder(r = ro, h = ring_h);
        translate([0, 0, -1]) cylinder(r = bore_r, h = ring_h + 2);
        translate([0, 0, -1]) cylinder(r = recess_r, h = recess_seat + 1);
        translate([0, 0, recess_seat - 0.01]) cylinder(r1 = recess_r, r2 = bore_r, h = recess_r - bore_r + 0.01);
    }
}

module body() {
    if (style == "flat") { ring(); flat_flag(); }
    else difference() { union() { ring(); upright_flag(); } upright_text(); }
}

module letters() {
    if (style == "flat") flat_text(); else upright_text();
}

if (part == "body") body();
else if (part == "text") letters();
else {
    color("#2e7d32") body();
    color("white") letters();
}
