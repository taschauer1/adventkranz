// Lid for the electronics pocket on the underside of the base. Press fit, or a drop of glue.

include <params.scad>

lid_t = 1.6;

difference() {
    union() {
        // plate covering the pocket with 3 mm overlap
        cube([pocket_radial + 6, pocket_tangential + 6, lid_t]);
        // plug that sits in the pocket
        translate([3 + fit_clearance, 3 + fit_clearance, lid_t])
            cube([pocket_radial - 2 * fit_clearance, pocket_tangential - 2 * fit_clearance, 2]);
    }
    // keep the hollow so the plug does not press on the board
    translate([5, 5, lid_t])
        cube([pocket_radial - 4, pocket_tangential - 4, 3]);
}
