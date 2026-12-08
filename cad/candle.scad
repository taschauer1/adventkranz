// LED candle: open tube with a 45-degree "wax pool" funnel at the top (prints without supports).
// The WS2812 board is glued from below under the hole, the flame diffuser plugs in from above.
// Print in white PLA, 4 perimeters, no top layers needed.
//
// Each candle carries its git tag (advent-1 .. advent-4) as a coloured inlay:
//   openscad -D n=1 -D 'part="body"'  -o stl/candle_1_body.stl  candle.scad
//   openscad -D n=1 -D 'part="label"' -o stl/candle_1_label.stl candle.scad
// Load body and label as parts of one object in the slicer; part="all" is a colour preview.
//
// Alternative with wax drips running down from the rim (different on every candle, seeded by n):
//   openscad -D n=1 -D drips=true -D 'part="body"' -o stl/candle_1_drips_body.stl candle.scad
// The label stays the same file. The drips stand out about 1 mm and print without supports.
//
// Without the inlaid label (label=false) the candle prints in one colour; the tag then is a tag ring (tag.scad):
//   openscad -D label=false -D 'part="body"' -o stl/candle_plain.stl candle.scad
//   openscad -D n=1 -D drips=true -D label=false -D 'part="body"' -o stl/candle_1_drips_plain.stl candle.scad

include <params.scad>

n = 1;              // Advent Sunday, 1..4
part = "all";       // all | body | label
candle_h = 70;      // set per candle if you like them uneven: -D candle_h=60
pool_depth = 5;     // how far the funnel sits below the rim
label_z = 20;       // above the socket collar
label_size = 5;
drips = false;
drip_count = 6;
label = true;       // false: no inlaid tag, use a tag ring

r_out = candle_d / 2;
r_in  = r_out - candle_wall;
funnel_drop = r_in - led_hole_d / 2;   // 45 degrees: drop = horizontal distance

// Ring of "wax" around the wick on the pool floor: without it the flame peg would sit in a hole only one wall
// thick and wobble.
wick_boss_d = led_hole_d + 6;

module tube() {
    difference() {
        union() {
            tube_shell();
            translate([0, 0, candle_h - pool_depth]) cylinder(d = wick_boss_d, h = wick_boss_h);
        }
        // LED / flame hole
        translate([0, 0, candle_h - pool_depth - funnel_drop - candle_wall - 1])
            cylinder(d = led_hole_d, h = funnel_drop + candle_wall + wick_boss_h + 2);
    }
}

module tube_shell() {
    difference() {
        cylinder(r = r_out, h = candle_h);

        // hollow tube below the funnel
        translate([0, 0, -1])
            cylinder(r = r_in, h = candle_h - pool_depth - funnel_drop - candle_wall + 1);

        // underside of the funnel (45 degrees, so it needs no support)
        translate([0, 0, candle_h - pool_depth - funnel_drop - candle_wall])
            cylinder(r1 = r_in, r2 = led_hole_d / 2, h = funnel_drop);

        // wax pool on top
        translate([0, 0, candle_h - pool_depth])
            cylinder(r = r_in, h = pool_depth + 1);
    }
}

// A drip: wide where the wax runs over the rim, narrower further down, a thicker drop at the end, slightly
// wandering sideways. Flattened radially so it stands out only about 1 mm; whatever reaches into the bore is
// cut away. A low bead around the rim is the wax that pooled at the edge.
drip_profile = [1.5, 1.0, 0.75, 0.65, 1.0];   // width factor from the rim down to the drop

module blob(angle, z, w, stretch = 1) {
    rotate([0, 0, angle]) translate([r_out - 0.3, 0, z]) scale([0.5, 1, stretch]) sphere(d = w, $fn = 28);
}

module drip(angle, len, w, seed) {
    k = len(drip_profile) - 1;
    wander = rands(-1.5, 1.5, k + 1, seed);
    // Short drips as one hull: their segments would overlap almost completely and leave sliver faces
    // (non-manifold edges in the STL).
    if (len < 10) hull() for (i = [0 : k])
        blob(angle + wander[i], candle_h - 0.6 - (len - 0.6) * i / k, w * drip_profile[i], i == 0 ? 0.7 : (i == k ? 1.3 : 1));
    else for (i = [0 : k - 1]) hull() {
        blob(angle + wander[i], candle_h - 0.6 - (len - 0.6) * i / k, w * drip_profile[i], i == 0 ? 0.7 : 1);
        blob(angle + wander[i + 1], candle_h - 0.6 - (len - 0.6) * (i + 1) / k, w * drip_profile[i + 1],
             i + 1 == k ? 1.3 : 1);
    }
}

module rim_bead() {
    translate([0, 0, candle_h - 0.9]) rotate_extrude() translate([r_out - 0.4, 0]) scale([0.6, 1]) circle(d = 2.2, $fn = 24);
}

module wax_drips() {
    angles = rands(0, 360, drip_count, n * 17);
    lengths = rands(6, 24, drip_count, n * 31);
    widths = rands(3.2, 5, drip_count, n * 43);
    difference() {
        union() {
            for (i = [0 : drip_count - 1]) drip(angles[i], lengths[i], widths[i], n * 100 + i);
            rim_bead();
        }
        translate([0, 0, -1]) cylinder(r = r_in + 0.01, h = candle_h + 10);
    }
}

module candle_body() {
    if (drips) union() { tube(); wax_drips(); } else tube();
}

// Letters inlaid flush into the wall, reading left to right when seen from +x.
module label() {
    s = str("advent-", n);
    step = 0.8 * label_size / r_out * 180 / PI;
    intersection() {
        cylinder(r = r_out, h = candle_h);
        for (i = [0 : len(s) - 1])
            rotate([0, 0, (i - (len(s) - 1) / 2) * step])
                translate([r_out - inlay, 0, label_z]) rotate([90, 0, 90])
                    linear_extrude(inlay + 1)
                        text(s[i], size = label_size, font = font, halign = "center", valign = "center");
    }
}

if (!label) { if (part != "label") color("ivory") candle_body(); }
else if (part == "body") difference() { candle_body(); label(); }
else if (part == "label") label();
else {
    color("ivory") difference() { candle_body(); label(); }
    color("#c62828") label();
}
