#!/bin/sh
# Exports every printable part to stl/, one file per colour.
# Run inside the OpenSCAD container (see README) or anywhere openscad is on the PATH.
set -e
cd "$(dirname "$0")"

for p in plate white red green; do
    openscad -D "part=\"$p\"" -o "stl/wreath_$p.stl" wreath.scad
done
# Flatter relief for the 0.2 mm variant (fewer filament changes); the graphite plate is the same file.
for p in white red green; do
    openscad -D track_h=1.6 -D node_h=2.4 -D "part=\"$p\"" -o "stl/wreath_flat_$p.stl" wreath.scad
done

for n in 1 2 3 4; do
    for p in body label; do
        openscad -D "n=$n" -D "part=\"$p\"" -o "stl/candle_${n}_$p.stl" candle.scad
    done
    openscad -D "n=$n" -D drips=true -D 'part="body"' -o "stl/candle_${n}_drips_body.stl" candle.scad
    # one-colour candles (only the drips differ per n) and the tag rings that go with them
    openscad -D "n=$n" -D drips=true -D label=false -D 'part="body"' -o "stl/candle_${n}_drips_plain.stl" candle.scad
    for p in body text; do
        openscad -D "n=$n" -D "part=\"$p\"" -o "stl/tag_${n}_$p.stl" tag.scad
    done
done

openscad -D label=false -D 'part="body"' -o stl/candle_plain.stl candle.scad

for p in body text; do
    openscad -D "part=\"$p\"" -o "stl/head_$p.stl" head.scad
    openscad -D 'style="flat"' -D "part=\"$p\"" -o "stl/head_flat_$p.stl" head.scad
done

openscad -o stl/flame.stl flame.scad
openscad -o stl/pocket_lid.stl pocket_lid.scad
openscad -o stl/channel_cover.stl channel_cover.scad
openscad -o stl/greenery.stl greenery.scad
openscad -o stl/bow_jig.stl bow_jig.scad
openscad -o stl/lametta_mandrel.stl lametta_mandrel.scad
openscad -o stl/keycap_gift.stl keycap_gift.scad

for p in ball plug; do
    openscad -D "part=\"$p\"" -o "stl/ornament_$p.stl" ornament.scad
done

# Snowflakes: white body plus coloured accents; the hex variant has no green.
for v in hex code git; do
    openscad -D "v=\"$v\"" -D 'part="body"' -o "stl/snowflake_${v}_body.stl" snowflake.scad
    openscad -D "v=\"$v\"" -D 'part="red"' -o "stl/snowflake_${v}_red.stl" snowflake.scad
    if [ "$v" != hex ]; then
        openscad -D "v=\"$v\"" -D 'part="green"' -o "stl/snowflake_${v}_green.stl" snowflake.scad
    fi
done
