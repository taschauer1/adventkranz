// Wreath base as a git graph: the main branch runs around the ring, between two candles a feature
// branch forks off and merges back, the candles stand on the tagged commits advent-1 .. advent-4.
//
// Multi-colour: every colour is exported as its own STL with the same origin
//   openscad -D 'part="plate"' ...   graphite  base plate (cable channel, electronics pocket below)
//   openscad -D 'part="white"' ...   white     main line, commits on main, candle sockets, lettering
//   openscad -D 'part="red"'   ...   red       feature branches 1 and 3
//   openscad -D 'part="green"' ...   green     feature branches 2 and 4
// part="all" shows everything in colour (preview only).
// Flatter variant with fewer filament changes (every layer with lines, commits or letters changes colour twice):
//   openscad -D track_h=1.6 -D node_h=2.4 -D 'part="white"' -o stl/wreath_flat_white.stl wreath.scad  (red, green alike)
// Print the plate right side up; the pocket and channel are open to the bed and bridge over.

include <params.scad>

part = "all";

lane_out = 95;          // radius of branches outside main
lane_in  = 65;          // radius of branches inside main
track_w  = 3.2;
track_h  = 2.4;
node_d   = 8;
node_h   = 3.6;
text_size = 3.5;

socket_angles = [0, 90, 180, 270];
pocket_angle  = 45;
collar_d      = candle_d + 2 * (fit_clearance + socket_wall);

// One branch per gap between two candles: [start angle, lane radius, colour, name]
branches = [
    [0,   lane_out, "red",   "feat/lebkuchen"],
    [90,  lane_in,  "green", "fix/lametta"],
    [180, lane_out, "red",   "hotfix/punsch"],
    [270, lane_in,  "green", "chore/kekse"],
];
// Labels on main, on the side without a branch: [angle, text]
main_labels = [[45, "main"], [225, "origin/main"]];

// Angles relative to the candle before the gap.
fork = 24;
lane_start = 33;
lane_end = 57;
merge = 66;
branch_nodes = [40, 50];

function polar(a, r) = [r * cos(a), r * sin(a)];
function smooth(x) = x <= 0 ? 0 : (x >= 1 ? 1 : x * x * (3 - 2 * x));
function lane_r(a, lane) =
    let(t = a < lane_start ? smooth((a - fork) / (lane_start - fork))
          : a > lane_end ? smooth((merge - a) / (merge - lane_end))
          : 1)
    main_r + (lane - main_r) * t;

// --- building blocks ------------------------------------------------------------------------------

module on_top() { translate([0, 0, ring_h]) children(); }

module node(p) {
    translate(p) cylinder(d1 = node_d, d2 = node_d - 2, h = node_h);
}

module track(points) {
    for (i = [0 : len(points) - 2])
        hull() {
            translate(points[i]) cylinder(d = track_w, h = track_h, $fn = 24);
            translate(points[i + 1]) cylinder(d = track_w, h = track_h, $fn = 24);
        }
}

// Letters along an arc, readable for someone standing outside the wreath at that side:
// reading counter-clockwise, tops facing the centre.
module arc_text(s, r, center_angle) {
    step = 0.8 * text_size / r * 180 / PI;   // DejaVu Sans Mono advance is about 0.8 x size
    n = len(s);
    for (i = [0 : n - 1])
        rotate([0, 0, center_angle + (i - (n - 1) / 2) * step])
            translate([r, 0, 0]) rotate([0, 0, 90])
                linear_extrude(inlay) text(s[i], size = text_size, font = font, halign = "center", valign = "center");
}

// Crush ribs inside each socket: they reach rib_interference past the candle wall and give a little when the
// candle is pushed in, so it sits firmly but can still be pulled out (LED access). Bevelled at the top as a
// lead-in. Candle loose: increase rib_interference; too tight: decrease it.
rib_count = 6;
rib_interference = 0.15;   // per side, beyond the candle's outer wall
rib_w = 1.6;
rib_lead_in = 2.5;

module socket_ribs() {
    socket_r = candle_d / 2 + fit_clearance;
    rib_depth = fit_clearance + rib_interference;   // how far a rib stands off the socket wall
    for (i = [0 : rib_count - 1]) rotate([0, 0, 30 + i * 360 / rib_count]) hull() {
        // triangular cross-section (narrow tip crushes easily), full depth up to the lead-in, then back to the
        // wall at the rim
        translate([socket_r - rib_depth, -0.2, 0]) cube([0.01, 0.4, socket_h - rib_lead_in]);
        translate([socket_r - 0.01, -rib_w / 2, 0]) cube([0.21, rib_w, socket_h]);
    }
}

module collar_footprint(d = collar_d) {
    for (a = socket_angles) translate(polar(a, main_r)) cylinder(d = d, h = 50);
}

// --- parts ----------------------------------------------------------------------------------------

module plate() {
    difference() {
        cylinder(r = ring_outer_r, h = ring_h);
        translate([0, 0, -1]) cylinder(r = ring_inner_r, h = ring_h + 2);

        // cable holes from each socket down into the channel
        for (a = socket_angles) translate(concat(polar(a, main_r), -1)) cylinder(d = cable_hole_d, h = ring_h + 2);

        // cable channel under the main line
        translate([0, 0, -1]) difference() {
            cylinder(r = main_r + channel_w / 2, h = channel_depth + 1);
            translate([0, 0, -1]) cylinder(r = main_r - channel_w / 2, h = channel_depth + 3);
        }

        // electronics pocket and USB-C opening
        rotate([0, 0, pocket_angle]) translate([main_r, 0, 0]) {
            translate([-pocket_radial / 2, -pocket_tangential / 2, -1]) cube([pocket_radial, pocket_tangential, pocket_depth + 1]);
            translate([0, -usb_w / 2, 2]) cube([ring_outer_r, usb_w, usb_h]);
        }
    }
}

module white() {
    on_top() {
        // main line
        difference() {
            cylinder(r = main_r + track_w / 2, h = track_h);
            translate([0, 0, -1]) cylinder(r = main_r - track_w / 2, h = track_h + 2);
            // slightly smaller than the collar: the line reaches into the collar wall, so both merge into one
            // solid (cut exactly at the collar they would only touch, which leaves non-manifold edges)
            translate([0, 0, -1]) collar_footprint(collar_d - 0.4);
        }
        // fork and merge commits on main
        for (b = branches) {
            node(polar(b[0] + fork, main_r));
            node(polar(b[0] + merge, main_r));
        }
        // candle sockets = the tagged commits
        for (a = socket_angles) translate(polar(a, main_r)) {
            difference() {
                cylinder(d = collar_d, h = socket_h);
                translate([0, 0, -1]) cylinder(d = candle_d + 2 * fit_clearance, h = socket_h + 2);
            }
            socket_ribs();
        }
        // branch names between main and the branch, labels on main
        for (b = branches) arc_text(b[3], (main_r + b[1]) / 2, b[0] + 45);
        for (l = main_labels) arc_text(l[1], (main_r + lane_in) / 2, l[0]);
    }
}

module branch(b) {
    on_top() difference() {
        union() {
            track([for (a = [fork : 1.5 : merge]) polar(b[0] + a, lane_r(a, b[1]))]);
            for (a = branch_nodes) node(polar(b[0] + a, b[1]));
        }
        // leave the joints on main to the white commits
        translate([0, 0, -1]) {
            node(polar(b[0] + fork, main_r));
            node(polar(b[0] + merge, main_r));
            difference() {
                cylinder(r = main_r + track_w / 2, h = node_h + 2);
                translate([0, 0, -1]) cylinder(r = main_r - track_w / 2, h = node_h + 4);
            }
        }
    }
}

module branches_in(colour) {
    for (b = branches) if (b[2] == colour) branch(b);
}

if (part == "plate") plate();
else if (part == "white") white();
else if (part == "red") branches_in("red");
else if (part == "green") branches_in("green");
else {
    color("#3a3d42") plate();
    color("white") white();
    color("#c62828") branches_in("red");
    color("#2e7d32") branches_in("green");
}
