// Tag ring: the git tag of a candle (advent-1 .. advent-4) as a flat red label with raised white letters, on a
// thin ring around the candle. Alternative to the label inlaid into the candle wall: the candle prints in one
// colour, and the four tags need a single colour change on their own small plate.
//
// Slide the ring over the candle from below before pushing the candle into its socket; it rests on the socket
// collar. The outside matches the collar, so the HEAD ring sits on top of it with its recess as before.
// The flag is low, so the HEAD ring's skirt clears the letters.
//   openscad -D n=1 -D 'part="body"' -o stl/tag_1_body.stl tag.scad
//   openscad -D n=1 -D 'part="text"' -o stl/tag_1_text.stl tag.scad
// Print lying flat, no supports.

include <params.scad>
use <git_label.scad>

n = 1;              // Advent Sunday, 1..4
part = "all";       // all | body | text

ring_h    = 6;      // HEAD ring recess (3 mm) hangs down to z = 3, above the letters
flag_h    = 2;
flag_len  = 33;   // "advent-n" is about 26 mm long at text_size 4
flag_w    = 9;
text_size = 4;
text_h    = 0.6;

collar_d  = candle_d + 2 * (fit_clearance + socket_wall);   // as in wreath.scad
ro        = collar_d / 2;
ri        = candle_d / 2 + 0.3;   // slides on from the bottom of the candle, where there are no drips
flag_x    = ro - 0.5;
text_x    = ro + 1.2;   // left end of the text, just outside the ring

module body() {
    difference() {
        union() {
            cylinder(r = ro, h = ring_h);
            translate([flag_x, 0, 0]) linear_extrude(flag_h) git_label(flag_len, flag_w);
        }
        translate([0, 0, -1]) cylinder(r = ri, h = ring_h + 2);
    }
}

module letters() {
    translate([text_x, 0, flag_h]) linear_extrude(text_h)
        text(str("advent-", n), size = text_size, font = font, halign = "left", valign = "center");
}

if (part == "body") body();
else if (part == "text") letters();
else {
    color("#c62828") body();
    color("white") letters();
}
