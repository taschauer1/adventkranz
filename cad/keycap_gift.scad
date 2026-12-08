// Base for turning an old keycap (Cherry MX stem) into a little gift box for the greenery.
// The keycap clips onto the cross stem; the "ribbon" is made of network cable cores:
//  1. Two cores, about 20 cm each, crosswise over the top of the keycap, down the four sides and under the base
//     into the four grooves.
//  2. Twist the four ends together in the middle below the base; cut two of them short, the other two twisted
//     form the stem that goes into a hole of the greenery ring.
//  3. Bow: a 6 cm piece of core bent into a small figure eight, tucked under the crossing on top.
// The ribbon also holds the keycap if its socket does not grip the printed stem.
//
// Print flat, stem up, one colour (hidden under the keycap), no supports:
//   openscad -o stl/keycap_gift.stl keycap_gift.scad

$fn = 48;

size_u = 1;                // keycap width in units (1u = 19.05 mm pitch); 1u caps are about 18 mm at the bottom
base = [18.2 * size_u + 0.85 * (size_u - 1), 18.2];   // a little larger than the keycap rim
base_h = 2;
corner_r = 2;

// Cherry MX cross stem; if the keycap is too loose or too tight, change stem_w in steps of 0.05
stem_l = 4.1;
stem_w = 1.25;
stem_h = 3.8;
stem_lift = 0;             // raise the stem if your keycaps sit on the stem before the rim touches the base

groove_w = 1.4;            // insulated core is about 1 mm
groove_depth = 0.8;

module base_plate() {
    linear_extrude(base_h) offset(r = corner_r) offset(delta = -corner_r) square(base, center = true);
}

difference() {
    union() {
        base_plate();
        if (stem_lift > 0) translate([0, 0, base_h]) cylinder(d = 5.5, h = stem_lift);
        translate([0, 0, base_h + stem_lift]) {
            translate([-stem_l / 2, -stem_w / 2, 0]) cube([stem_l, stem_w, stem_h]);
            translate([-stem_w / 2, -stem_l / 2, 0]) cube([stem_w, stem_l, stem_h]);
        }
    }
    // grooves on the underside: from the middle of every edge to the centre
    for (a = [0, 90]) rotate(a) translate([-base[0], -groove_w / 2, -1]) cube([2 * base[0], groove_w, groove_depth + 1]);
    // notches in the middle of every edge, so the core wraps from the keycap side around the edge into the groove
    for (s = [-1, 1]) {
        translate([s * base[0] / 2 - 1, -groove_w / 2, -1]) cube([2, groove_w, base_h + 2]);
        translate([-groove_w / 2, s * base[1] / 2 - 1, -1]) cube([groove_w, 2, base_h + 2]);
    }
}
