// Ring for the greenery: slides over the wreath base from above, a thin flange runs under the base so the ring
// stays put. Tufts of green wire from old network cables go into the slanted holes, like bristles in a brush.
//
// A tuft: two insulated cores of solid Cat 6/7 cable, about 8 cm each, folded in the middle and twisted at the
// fold - that twisted stem goes into a hole, the four ends fan out as needles. Insulated cores are about 1 mm,
// two twisted ones about 2 mm, hence 2.4 mm holes (holes print slightly undersize; adjust hole_d if needed).
// 72 tufts need about 11.5 m of core, i.e. the green and green-white pair of about 6 m of cable.
//
// The gap at the electronics pocket leaves room for the USB-C plug.
// Print as it lies (flange on the bed), one colour, no supports.
//   openscad -o stl/greenery.stl greenery.scad

include <params.scad>

$fn = 192;

clearance = 0.4;           // between base and ring, per side
r_in = ring_outer_r + clearance;
flange_w = 6;              // how far the flange reaches under the base
flange_h = 1.2;
round_c = r_in + 1;        // centre of the quarter-round profile
round_r = 13.5;            // ring top at 13.5 mm, outer radius ~120 mm (fits a 256 mm bed)

hole_d = 2.4;
hole_depth = 8;
rows = [20, 55];           // elevation of the holes above horizontal (degrees)
per_row = 36;              // holes per row, the rows are staggered by half a step

pocket_angle = 45;         // same as in wreath.scad
gap_w = 22;                // opening for the USB-C plug and cable
gap_angle = gap_w / r_in * 180 / PI;

// Two vertical holes either side of the gap for the bow (see bow_jig.scad): the two ends of the core that binds
// the bow go in here, so the bow sits over the gap and hides the USB plug.
bow_hole_d = 1.5;          // one insulated core, about 1 mm
bow_hole_depth = 8;
bow_hole_r = round_c + 1.6;
bow_hole_offset = 15;      // from the middle of the gap, along the ring

module profile() {
    // flange under the base
    translate([r_in - flange_w, 0]) square([flange_w, flange_h]);
    // quarter-round ring
    hull() {
        translate([r_in, 0]) square([round_c - r_in, round_r]);
        intersection() {
            translate([round_c, 0]) circle(r = round_r);
            translate([round_c, 0]) square(round_r);
        }
    }
}

function in_gap(a) = abs(((a - pocket_angle + 540) % 360) - 180) < gap_angle / 2 + 360 / per_row / 2;

module holes() {
    for (j = [0 : len(rows) - 1]) {
        elev = rows[j];
        for (i = [0 : per_row - 1]) {
            a = (i + j / 2) * 360 / per_row;
            if (!in_gap(a))
                rotate([0, 0, a]) translate([round_c, 0, 0]) rotate([0, 90 - elev, 0])
                    translate([0, 0, round_r - hole_depth]) cylinder(d = hole_d, h = hole_depth + 2, $fn = 16);
        }
    }
}

module bow_holes() {
    for (s = [-1, 1])
        rotate([0, 0, pocket_angle + s * bow_hole_offset / bow_hole_r * 180 / PI])
            translate([bow_hole_r, 0, round_r - bow_hole_depth]) cylinder(d = bow_hole_d, h = bow_hole_depth + 1, $fn = 12);
}

module gap() {
    rotate([0, 0, pocket_angle]) translate([0, -gap_w / 2, -1]) cube([ring_outer_r + 2 * round_r, gap_w, round_r + 2]);
}

difference() {
    rotate_extrude() profile();
    holes();
    bow_holes();
    gap();
}

// Preview with the base: openscad -D 'with_base=true' greenery.scad
with_base = false;
if (with_base) %translate([0, 0, flange_h]) cylinder(r = ring_outer_r, h = ring_h);
