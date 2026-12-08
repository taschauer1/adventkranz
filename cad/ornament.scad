// Christmas bauble with an RJ45 plug as its cap: latch, contact slots and strain-relief boot.
// The boot takes a short stub of real network cable (glue it in) - or hang the bauble by a core through the
// cross hole and bend it into a hook for the greenery.
//
// Two parts with the same origin, load them as one object with two parts:
//   openscad -D 'part="ball"' -o stl/ornament_ball.stl ornament.scad   red or green
//   openscad -D 'part="plug"' -o stl/ornament_plug.stl ornament.scad   white (like a clear plug)
// part="all" is a colour preview.
//
// Printed standing: below the equator the ball turns into a 45-degree cone with a small flat foot, so it needs
// no supports. The plug sits on a flat cut on top of the ball, so the colour changes only once per print.

include <params.scad>

$fn = 96;

part = "all";

ball_r = 16;
top_cut = 2;               // flat on top of the ball for the plug
foot_r = 4;                // flat foot at the tip of the cone

// RJ45 (8P8C) plug body, real size
plug_w = 11.7;
plug_t = 6.0;
plug_h = 13;
latch_w = 5.5;
latch_out = 2.2;           // how far the latch tip stands off the body
contact_pitch = 1.2;       // slightly wider than the real 1.02 mm so the slots print with a 0.4 mm nozzle
contact_slot = 0.6;
contact_len = 4.5;

boot_d = 8.8;
boot_h = 8;
cable_d = 6.4;             // stub of Cat 5e/6 cable; measure yours
cable_depth = 4;
hook_hole = 1.8;           // for a single insulated core as hanger

// 45-degree tangent at latitude -45 degrees, down to the foot
tangent = ball_r * cos(45);
foot_z = -tangent - (tangent - foot_r);
ball_bottom = foot_z;
z_plug = -ball_bottom + ball_r - top_cut;   // top of the ball = bottom of the plug

module ball() {
    translate([0, 0, -ball_bottom]) hull() {
        intersection() {
            sphere(r = ball_r);
            translate([-ball_r, -ball_r, -2 * ball_r]) cube([2 * ball_r, 2 * ball_r, 3 * ball_r - top_cut]);
        }
        translate([0, 0, foot_z]) cylinder(r = foot_r, h = 0.01);
    }
}

module plug() {
    translate([0, 0, z_plug]) difference() {
        union() {
            // body
            translate([-plug_w / 2, -plug_t / 2, 0]) cube([plug_w, plug_t, plug_h]);
            // latch on +y: rooted at the contact end, rising away from the body
            hull() {
                translate([-latch_w / 2, plug_t / 2 - 0.1, 0.8]) cube([latch_w, 1.3, 1.2]);
                translate([-latch_w / 2, plug_t / 2 + latch_out - 1.2, plug_h - 2.5]) cube([latch_w, 1.2, 1.2]);
            }
            // boot: from the rectangular body to a round strain relief
            hull() {
                translate([-plug_w / 2, -plug_t / 2, plug_h - 0.01]) cube([plug_w, plug_t, 0.01]);
                translate([0, 0, plug_h + 3]) cylinder(d = boot_d, h = 0.01);
            }
            translate([0, 0, plug_h + 3]) cylinder(d = boot_d, h = boot_h - 3);
        }
        // eight contact slots on the face opposite the latch, at the contact end
        for (i = [0 : 7])
            translate([(i - 3.5) * contact_pitch - contact_slot / 2, -plug_t / 2 - 1, -1])
                cube([contact_slot, 1 + 0.6, contact_len + 1]);
        // cable stub and hook hole
        translate([0, 0, plug_h + boot_h - cable_depth]) cylinder(d = cable_d, h = cable_depth + 1);
        translate([-boot_d, 0, plug_h + 1.6]) rotate([0, 90, 0]) cylinder(d = hook_hole, h = 2 * boot_d, $fn = 16);
    }
}

if (part == "ball") ball();
else if (part == "plug") plug();
else {
    color("#c62828") ball();
    color("white") plug();
}
