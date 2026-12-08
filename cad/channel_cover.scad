// Cover for the cable channel on the underside of the base: four identical arcs that clip into the channel
// with two rails, so the cables cannot fall out when the wreath is lifted. Between the last and the first arc
// the electronics pocket and its lid stay free.
// The flange is as thick as the pocket lid, so the wreath stands evenly on the covers and the lid.
// Print flange down, rails up, no supports. Lay the cables first, then press the arcs in from below.

include <params.scad>

pocket_angle  = 45;      // same as in wreath.scad
lid_overlap   = 3;       // the pocket lid overlaps the pocket by 3 mm on every side (pocket_lid.scad)
end_gap       = 0.4;     // between an arc and the lid, and between two arcs

flange_t      = 1.6;     // as the pocket lid
flange_w      = channel_w + 6;   // 3 mm overlap on each side of the channel
rail_w        = 1.2;
rail_h        = 2;
rail_clearance = 0.15;   // per side against the channel wall; arcs loose: decrease, too tight: increase

arcs = 4;
// The lid edge is straight, so the end angle is set by the inner edge of the flange.
free_angle = 2 * asin((pocket_tangential / 2 + lid_overlap + end_gap) / (main_r - flange_w / 2));
gap_angle  = end_gap / main_r * 180 / PI;
arc_angle  = (360 - free_angle) / arcs - gap_angle;

module ring_arc(r1, r2, h, angle) {
    rotate([0, 0, -angle / 2]) rotate_extrude(angle = angle, $fn = 360) translate([r1, 0]) square([r2 - r1, h]);
}

module cover() {
    ring_arc(main_r - flange_w / 2, main_r + flange_w / 2, flange_t, arc_angle);
    // the rails stop 1 mm short of the ends, so neighbouring arcs and the lid do not collide
    translate([0, 0, flange_t - 0.01]) {
        a = arc_angle - 2 / main_r * 180 / PI;
        ring_arc(main_r - channel_w / 2 + rail_clearance, main_r - channel_w / 2 + rail_clearance + rail_w, rail_h + 0.01, a);
        ring_arc(main_r + channel_w / 2 - rail_clearance - rail_w, main_r + channel_w / 2 - rail_clearance, rail_h + 0.01, a);
    }
}

// Centred on the origin for the slicer; the arc's own centre is main_r away.
translate([-main_r, 0, 0]) cover();
echo(arc_angle = arc_angle, free_angle = free_angle);
