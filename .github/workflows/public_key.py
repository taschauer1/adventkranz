"""Prints the PEM public key from firmware/include/firmware_key.h (the C string literals joined)."""
import re
import sys

with open(sys.argv[1], encoding="utf-8") as f:
    text = f.read()
parts = re.findall(r'"([^"]*)"', text[text.index("#define FIRMWARE_PUBLIC_KEY"):])
sys.stdout.write("".join(parts).replace("\\n", "\n"))
