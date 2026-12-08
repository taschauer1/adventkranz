// Winding mandrel for the tinsel made of the blue and brown cores of a network cable.
//
// Lower part (36 mm, two-start helical groove): a blue and a brown core wound side by side give a candy-cane
// spiral with alternating stripes. Copper springs back a little, so the spiral grips a 40 mm candle when pushed
// over it. Per candle about 25 cm of each colour.
//  1. Push the start of both cores through the two holes in the flange from below, bend them into the grooves.
//  2. Wind both cores along their grooves up to the length you want, cut, pull the spiral off the top.
//  3. Push it over the candle from above, above the advent-n tag.
// Upper pin (6 mm): tight curls for loose tinsel hanging from the greenery - wind densely, pull it off, stretch.
//
// Print standing on the flange, one colour, no supports:   openscad -o stl/lametta_mandrel.stl lametta_mandrel.scad

$fn = 72;

core_d = 36;               // winding diameter for the candle spiral (candle is 40 mm)
core_h = 60;
pitch = 24;                // per core; two cores side by side give a stripe every 12 mm
groove_d = 1.4;            // insulated core is about 1 mm
groove_depth = 0.6;
flange_d = 44;
flange_h = 3;
pin_d = 6;
pin_h = 35;

module grooved_core() {
    linear_extrude(height = core_h, twist = -360 * core_h / pitch, slices = core_h * 2)
        difference() {
            circle(d = core_d);
            for (a = [0, 180]) rotate(a) translate([core_d / 2 + groove_d / 2 - groove_depth, 0]) circle(d = groove_d, $fn = 16);
        }
}

difference() {
    union() {
        cylinder(d = flange_d, h = flange_h);
        translate([0, 0, flange_h]) grooved_core();
        // short taper so the curls slide off the pin
        translate([0, 0, flange_h + core_h]) cylinder(d1 = core_d - 4, d2 = pin_d, h = 6);
        translate([0, 0, flange_h + core_h]) cylinder(d = pin_d, h = 6 + pin_h);
    }
    // start holes for the two cores, right below where the grooves begin
    for (a = [0, 180]) rotate(a) translate([core_d / 2 + groove_d / 2 - groove_depth, 0, -1])
        cylinder(d = groove_d + 0.2, h = flange_h + 2, $fn = 16);
}
