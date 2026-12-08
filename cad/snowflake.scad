// Snowflakes to tuck into the greenery, three nerdy variants:
//   v="hex"   classic flake, the hexagon in the middle says 0x2744 (the Unicode code point of the snowflake)
//   v="code"  arms made of ">" chevrons, "{*}" in the middle - the asterisk is a snowflake anyway
//   v="git"   every arm is a little git graph: main with commits, a branch forks off and merges back
// Each flake is a flat white part with coloured accents inlaid flush into the top:
//   openscad -D 'v="hex"' -D 'part="body"' -o stl/snowflake_hex_body.stl snowflake.scad
//   part = body (white) | red | green | all (colour preview)
// Not every variant has both accent colours (hex: red only), see accents below.
// A small eye at one arm tip takes a copper wire from a network cable to hang or stick the flake.
// Print lying flat, no supports.

include <params.scad>

$fn = 48;

v = "hex";
part = "all";

thick = 2.0;        // whole flake
accent = 0.6;       // depth of the coloured inlay (5 layers at 0.12 mm)
arm_len = 24;       // centre to arm tip
eye_d = 5;
eye_hole = 1.6;     // solid core of Cat 6/7 is about 0.55 mm, two wires fit

// Which accent colours a variant has, so export.sh only writes STLs that are not empty.
accents = v == "hex" ? ["red"] : ["red", "green"];

module bar(a, b, w) {
    hull() {
        translate(a) circle(d = w);
        translate(b) circle(d = w);
    }
}

module six() { for (i = [0 : 5]) rotate(i * 60) children(); }

// Twig pair at radius r along the arm (+x), pointing outward like a ">" seen from the tip.
module chevron(r, len, w) {
    for (s = [-1, 1]) bar([r, 0], [r - len * cos(60), s * len * sin(60)], w);
}

module label(s, size) {
    text(s, size = size, font = font, halign = "center", valign = "center");
}

// Eye at the tip of the arm along +x.
eye_x = arm_len + 3.5;
module eye_outline() { bar([arm_len - 1, 0], [eye_x, 0], 1.8); translate([eye_x, 0]) circle(d = eye_d); }
module eye_hole_2d() { translate([eye_x, 0]) circle(d = eye_hole); }

// --- variants: structure (white), red and green accents, all 2D -------------------------------------

module hex_structure() {
    circle(r = 12, $fn = 6);
    six() {
        bar([10, 0], [arm_len, 0], 2.4);
        translate([15, 0]) rotate(180) chevron(0, 7, 1.8);   // twigs pointing outward
        translate([20.5, 0]) rotate(180) chevron(0, 4.5, 1.6);
        translate([arm_len, 0]) circle(d = 3.6, $fn = 6);
    }
}
module hex_red() { label("0x2744", 3.2); }
module hex_green() {}

module code_structure() {
    circle(d = 17);
    six() {
        bar([7, 0], [arm_len, 0], 1.8);
        for (r = [13, 18, 23]) chevron(r, r == 23 ? 3.5 : 5, 1.8);
    }
}
module code_red() { label("{*}", 4.2); }
module code_green() {
    six() for (r = [13, 18, 23]) chevron(r, r == 23 ? 3.5 : 5, 0.9);
}

// fork on main at 9, the branch runs on a lane 4.5 mm beside main and merges back at 18.
git_lane = [[9, 0], [11.5, 4.5], [15.5, 4.5], [18, 0]];
git_main_commits = [9, 18, arm_len - 1];
module git_structure() {
    circle(d = 11);
    six() {
        bar([5, 0], [arm_len, 0], 1.8);
        for (s = [-1, 1]) {
            for (i = [0 : 2]) bar([git_lane[i][0], s * git_lane[i][1]], [git_lane[i + 1][0], s * git_lane[i + 1][1]], 1.5);
            translate([13.5, s * 4.5]) circle(d = 3.2);
        }
        for (r = git_main_commits) translate([r, 0]) circle(d = 4.2);
    }
}
module git_red() { circle(d = 7); }
module git_green() {
    six() {
        for (r = git_main_commits) translate([r, 0]) circle(d = 2.4);
        for (s = [-1, 1]) translate([13.5, s * 4.5]) circle(d = 1.6);
    }
}

module structure2d() {
    difference() {
        union() {
            if (v == "hex") hex_structure();
            else if (v == "code") code_structure();
            else git_structure();
            eye_outline();
        }
        eye_hole_2d();
    }
}
module red2d() {
    if (v == "hex") hex_red(); else if (v == "code") code_red(); else git_red();
}
module green2d() {
    if (v == "hex") hex_green(); else if (v == "code") code_green(); else git_green();
}

// --- parts ----------------------------------------------------------------------------------------

module inlay_of() {
    translate([0, 0, thick - accent]) linear_extrude(accent + 0.01) intersection() {
        structure2d();
        children();
    }
}

module body() {
    difference() {
        linear_extrude(thick) structure2d();
        translate([0, 0, thick - accent]) linear_extrude(accent + 1) union() { red2d(); green2d(); }
    }
}

if (part == "body") body();
else if (part == "red") inlay_of() red2d();
else if (part == "green") inlay_of() green2d();
else {
    color("white") body();
    color("#c62828") inlay_of() red2d();
    color("#2e7d32") inlay_of() green2d();
}
