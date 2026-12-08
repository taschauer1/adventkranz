// Flame diffuser: a teardrop on a peg that plugs into the candle's LED hole.
// Print standing on the peg in transparent PETG (or white PLA), 100 % infill; own plate in the 3MF (filament 5).
//
// The peg has four crush ribs that reach rib_interference past the hole wall, so the flame sits firmly but can
// still be pulled out. Flame loose: increase rib_interference; too tight: decrease it.

include <params.scad>

flame_r = 7;
flame_h = 26;   // tip above the peg

peg_d = led_hole_d - 2 * fit_clearance;

rib_count = 4;
rib_interference = 0.15;   // per side, beyond the hole wall
rib_w = 1.4;
rib_lead_in = 1.2;         // bevel at the lower end, so the peg finds the hole

module peg_ribs() {
    for (i = [0 : rib_count - 1]) rotate([0, 0, 45 + i * 360 / rib_count]) hull() {
        // triangular cross-section, the narrow tip crushes easily
        // the inner face sits 0.3 mm inside the peg, so rib and peg overlap instead of touching at the peg's corners
        translate([peg_d / 2 - 0.3, -rib_w / 2, rib_lead_in]) cube([0.01, rib_w, flame_peg_h - rib_lead_in]);
        translate([led_hole_d / 2 + rib_interference, -0.2, rib_lead_in]) cube([0.01, 0.4, flame_peg_h - rib_lead_in]);
        translate([peg_d / 2 - 0.3, -rib_w / 2, 0]) cube([0.01, rib_w, 0.01]);
    }
}

// peg
cylinder(d = peg_d, h = flame_peg_h);
peg_ribs();

// teardrop
translate([0, 0, flame_peg_h])
    hull() {
        translate([0, 0, flame_r]) sphere(r = flame_r);
        translate([0, 0, flame_h]) sphere(r = 0.6);
        cylinder(d = led_hole_d + 1.6, h = 0.1);   // shoulder that rests on the wick ring (0.8 mm overhang)
    }
