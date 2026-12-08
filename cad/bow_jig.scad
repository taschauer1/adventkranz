// Bending jig for the bow made of the orange pair of a network cable.
//
//  1. Orange and orange-white core, 30 cm each, twisted into a cord (one end in a drill, the other in a vice).
//  2. Lay the middle of the cord between the two centre pins, run it around the right post back to the
//     centre, around the left post back to the centre, the two ends down along the tail pegs.
//  3. A third core (12 cm) through the slot under the centre, wrap it tightly around the crossing four times.
//  4. Lift the bow off. The two ends of the binding core go into the two bow holes on the greenery ring, either
//     side of the USB gap.
//
// Print flat, one colour, no supports:   openscad -o stl/bow_jig.stl bow_jig.scad

include <params.scad>

$fn = 64;

plate = [100, 80, 3];
post_d = 20;               // loop size
post_h = 12;
post_x = 25;
centre_y = 10;
pin_d = 3.5;
pin_gap = 7;               // channel for the cord bundle between the two centre pins
peg_d = 4;
pegs = [[11, -12], [20, -28]];   // tail guides (mirrored)
slot = [4, 18];            // through the plate under the centre, for the binding core

module rounded_plate() {
    linear_extrude(plate[2]) offset(r = 4) offset(delta = -4) square([plate[0], plate[1]], center = true);
}

difference() {
    union() {
        rounded_plate();
        for (s = [-1, 1]) {
            translate([s * post_x, centre_y + 4, 0]) cylinder(d = post_d, h = post_h);
            translate([s * (pin_gap + pin_d) / 2, centre_y, 0]) cylinder(d = pin_d, h = post_h - 2);
            for (p = pegs) translate([s * p[0], p[1], 0]) cylinder(d = peg_d, h = post_h - 2);
        }
    }
    translate([-slot[0] / 2, centre_y - slot[1] / 2, -1]) cube([slot[0], slot[1], plate[2] + 2]);
    translate([0, -plate[1] / 2 + 5, plate[2] - inlay]) linear_extrude(inlay + 1)
        text("orange + orange/weiss, je 30 cm", size = 3.2, font = font, halign = "center", valign = "center");
}
