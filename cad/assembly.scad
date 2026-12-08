// Preview of the assembled wreath from the exported STLs (run export.sh first). Not for printing.
// From the repo root (Git Bash), renders docs/preview.png:
//   MSYS_NO_PATHCONV=1 docker run --rm -v "$(pwd -W):/repo" -w /repo/cad openscad/openscad:2021.01 sh -c \
//     'xvfb-run -a openscad -o ../docs/preview.png --imgsize=1400,1000 --camera=0,0,22,55,0,25,620 assembly.scad'
// One-colour candles with tag rings, the flat HEAD ring on the first candle, greenery ring with wire tufts.
include <params.scad>

candle_h = 70;
pool_depth = 5;

// tag.scad / head.scad / greenery.scad
tag_ring_h = 6;
head_recess_seat = 2.7;
green_flange_h = 1.2;
green_round_c = ring_outer_r + 0.4 + 1;
green_round_r = 13.5;
green_rows = [20, 55];
green_per_row = 36;
gap_angle = 22 / (ring_outer_r + 0.4) * 180 / PI;

green = "#2e7d32";
red = "#c62828";

color("#3a3d42") import("stl/wreath_plate.stl");
color("white") import("stl/wreath_white.stl");
color(red) import("stl/wreath_red.stl");
color(green) import("stl/wreath_green.stl");

for (n = [1 : 4]) {
    a = (n - 1) * 90;
    rotate([0, 0, a]) translate([main_r, 0, ring_h]) {
        color("ivory") import("stl/candle_plain.stl");
        translate([0, 0, socket_h]) {
            color(red) import(str("stl/tag_", n, "_body.stl"));
            color("white") import(str("stl/tag_", n, "_text.stl"));
        }
        translate([0, 0, candle_h - pool_depth - flame_peg_h])
            color("#ffb347", 0.9) import("stl/flame.stl");
        if (n == 1) translate([0, 0, socket_h + tag_ring_h - head_recess_seat]) rotate([0, 0, -55]) {
            color(green) import("stl/head_flat_body.stl");
            color("white") import("stl/head_flat_text.stl");
        }
    }
}

// Greenery ring with tufts of green network-cable cores (two cores folded = four needles per hole).
function in_gap(a) = abs(((a - 45 + 540) % 360) - 180) < gap_angle / 2 + 360 / green_per_row / 2;

module tuft(i) {
    for (k = [0 : 3]) rotate([0, 0, k * 90 + 45 + i * 17]) rotate([18 + 14 * (k % 2), 0, 0])
        color(k % 2 ? "#43a047" : "#c8e6c9") cylinder(d = 1.3, h = 28 + 4 * ((i + k) % 3), $fn = 8);
}

translate([0, 0, -green_flange_h]) {
    color(green) import("stl/greenery.stl");
    for (j = [0 : len(green_rows) - 1], i = [0 : green_per_row - 1]) {
        a = (i + j / 2) * 360 / green_per_row;
        if (!in_gap(a))
            rotate([0, 0, a]) translate([green_round_c, 0, 0]) rotate([0, 90 - green_rows[j], 0])
                translate([0, 0, green_round_r - 2]) tuft(i + j * 7);
    }
}
