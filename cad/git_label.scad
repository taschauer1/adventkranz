// Outline of a git label (as in a git log graph): a box with a pointed end. Starts at x = 0, pointing to +x,
// centred on y = 0. Used by the HEAD ring and the tag rings.
module git_label(len, w, tip = 4) {
    polygon([[0, -w / 2], [len - tip, -w / 2], [len, 0], [len - tip, w / 2], [0, w / 2]]);
}
