// Shared dimensions (mm). Change here, then re-export all STLs (see README).

$fn = 96;

candle_d        = 40;    // outer diameter of a candle
candle_wall     = 1.6;   // 4 perimeters at 0.4 mm
fit_clearance   = 0.4;   // per side, between candle and socket / flame peg and hole

ring_outer_r    = 105;   // wreath base, 210 mm fits a 220 x 220 bed
ring_inner_r    = 55;
ring_h          = 13;
main_r          = 80;    // radius of the main branch line and the candle sockets

font            = "DejaVu Sans Mono:style=Bold";
inlay           = 0.8;   // depth of coloured lettering

socket_h        = 10;    // how deep a candle sits in the base
socket_wall     = 2.4;

cable_hole_d    = 8;     // through the socket floor into the cable channel
channel_w       = 7;
channel_depth   = 6;     // from the underside

// Electronics pocket (ESP32-C3 SuperMini 22.5 x 18 mm, capacitor, resistor)
pocket_tangential = 40;
pocket_radial     = 28;
pocket_depth      = 10;  // from the underside
usb_w             = 11;  // USB-C plug body
usb_h             = 7;

led_hole_d      = 12;    // top of the candle, flame diffuser plugs in here
wick_boss_h     = 2.4;   // ring around the hole on the pool floor, lengthens the hole the flame peg sits in
flame_peg_h     = candle_wall + wick_boss_h;   // ends flush with the underside, clear of the LED board
