/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2018-2025 Hans Petter Jansson
 *
 * This file is part of Chafa, a program that shows pictures on text terminals.
 *
 * Chafa is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Chafa is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with Chafa.  If not, see <http://www.gnu.org/licenses/>. */

/* This is meant to be #included in the symbol definition table of
 * symbols.c. It's kept in a separate file due to its size.
 *
 * These are 7-bit ASCII symbols. The bitmaps are a close match to the
 * Terminus font (specifically ter-x14n.pcf).
 *
 * ASCII symbols are also "Latin" symbols, loosely corresponding to the
 * symbols you'd find in the European ISO/IEC 8859 charsets.
 */

{/* [ ] */
 SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN | SYMBOL_TAG_SPACE | SYMBOL_TAG_BLOCK |
     SYMBOL_TAG_QUAD | SYMBOL_TAG_SEXTANT | SYMBOL_TAG_OCTANT,
 0x20,
 SYMBOL_OUTLINE_8X8("        "
                    "        "
                    "        "
                    "        "
                    "        "
                    "        "
                    "        "
                    "        ")},
    {/* [!] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x21,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        "
                        "   X    "
                        "        ")},
    {/* ["] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x22,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "  X  X  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [#] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x23,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "  X  X  "
                        " XXX XX "
                        " XX XXX "
                        "  X  X  "
                        "  X  X  "
                        "        ")},
    {/* [$] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x24,
     SYMBOL_OUTLINE_8X8("   X    "
                        "   X    "
                        " XXXXX  "
                        "X  X    "
                        " XXXXXX "
                        "   X  X "
                        " XXXXX  "
                        "   X    ")},
    {/* [%] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x25,
     SYMBOL_OUTLINE_8X8("        "
                        " XX  X  "
                        " XX X   "
                        "   XX   "
                        "  XX    "
                        "  X XX  "
                        " X  XX  "
                        "        ")},
    {/* [&] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x26,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        "  XXX   "
                        " X  X X "
                        " X   X  "
                        "  XXX X "
                        "        ")},
    {/* ['] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x27,
     SYMBOL_OUTLINE_8X8("   X    "
                        "   X    "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [(] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x28,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  X     "
                        "   XX   "
                        "        ")},
    {/* [)] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x29,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "  XX    "
                        "        ")},
    {/* [*] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x2a,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XXXX  "
                        " XXXXXX "
                        "  X  X  "
                        "        "
                        "        ")},
    {/* [+] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x2b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "        "
                        "        ")},
    {/* [,] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x2c,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "   X    "
                        "  X     ")},
    {/* [-] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x2d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        " XXXXXX "
                        "        "
                        "        "
                        "        ")},
    {/* [.] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x2e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "   X    "
                        "        ")},
    {/* [/] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x2f,
     SYMBOL_OUTLINE_8X8("        "
                        "     X  "
                        "    X   "
                        "   XX   "
                        "  XX    "
                        "  X     "
                        " X      "
                        "        ")},
    {/* [0] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x30,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X  XXX "
                        " XXX  X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [1] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x31,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "  XXXXX "
                        "        ")},
    {/* [2] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x32,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        "     XX "
                        "   XX   "
                        "  X     "
                        " XXXXXX "
                        "        ")},
    {/* [3] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x33,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        "   XXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [4] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x34,
     SYMBOL_OUTLINE_8X8("        "
                        "     XX "
                        "   XX X "
                        "  X   X "
                        " XXXXXX "
                        "      X "
                        "      X "
                        "        ")},
    {/* [5] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x35,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X      "
                        " XXXXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [6] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x36,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X      "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [7] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x37,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "      X "
                        "     X  "
                        "    X   "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [8] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x38,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [9] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x39,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "      X "
                        "  XXXX  "
                        "        ")},
    {/* [:] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x3a,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   X    "
                        "        "
                        "        "
                        "   X    "
                        "        ")},
    {/* [;] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x3b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   X    "
                        "        "
                        "        "
                        "   X    "
                        "  X     ")},
    {/* [<] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x3c,
     SYMBOL_OUTLINE_8X8("        "
                        "     X  "
                        "    X   "
                        "  XX    "
                        " XX     "
                        "   XX   "
                        "     X  "
                        "        ")},
    {/* [=] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x3d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXXXXX "
                        "        "
                        "        "
                        "        ")},
    {/* [>] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x3e,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        "  X     "
                        "   XX   "
                        "    XX  "
                        "  XX    "
                        " X      "
                        "        ")},
    {/* [?] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x3f,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X   XX "
                        "    X   "
                        "        "
                        "    X   "
                        "        ")},
    {/* [@] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x40,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        "X     X "
                        "X XXX X "
                        "X X  XX "
                        "X  XX   "
                        " XXXXXX "
                        "        ")},
    {/* [A] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x41,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [B] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x42,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [C] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x43,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [D] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x44,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [E] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x45,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [F] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x46,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " X      "
                        "        ")},
    {/* [G] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x47,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [H] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x48,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [I] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x49,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [J] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x4a,
     SYMBOL_OUTLINE_8X8("        "
                        "    XXX "
                        "     X  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   "
                        "        ")},
    {/* [K] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x4b,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X  XX  "
                        " XXX    "
                        " XXX    "
                        " X  XX  "
                        " X    X "
                        "        ")},
    {/* [L] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x4c,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [M] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x4d,
     SYMBOL_OUTLINE_8X8("        "
                        "XX   XX "
                        "X X X X "
                        "X  X  X "
                        "X     X "
                        "X     X "
                        "X     X "
                        "        ")},
    {/* [N] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x4e,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " XX   X "
                        " X X  X "
                        " X  X X "
                        " X   XX "
                        " X    X "
                        "        ")},
    {/* [O] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x4f,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [P] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x50,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      "
                        " X      "
                        "        ")},
    {/* [Q] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x51,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "      X ")},
    {/* [R] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x52,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X  XX  "
                        " X    X "
                        "        ")},
    {/* [S] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x53,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " XXXXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [T] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x54,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXX "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [U] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x55,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [V] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x56,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  X  X  "
                        "  X  X  "
                        "   XX   "
                        "        ")},
    {/* [W] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x57,
     SYMBOL_OUTLINE_8X8("        "
                        "X     X "
                        "X     X "
                        "X     X "
                        "X  X  X "
                        "X X X X "
                        "XX   XX "
                        "        ")},
    {/* [X] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x58,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        "  X  X  "
                        "   XX   "
                        "   XX   "
                        "  X  X  "
                        " X    X "
                        "        ")},
    {/* [Y] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x59,
     SYMBOL_OUTLINE_8X8("        "
                        "X     X "
                        " X   X  "
                        " XX XX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Z] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x5a,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "      X "
                        "    XX  "
                        "  XX    "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [[] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x5b,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  XXX   "
                        "        ")},
    {/* [\] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x5c,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        "  X     "
                        "  XX    "
                        "   XX   "
                        "    X   "
                        "     X  "
                        "        ")},
    {/* []] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x5d,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "  XXX   "
                        "        ")},
    {/* [^] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x5e,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  X X   "
                        " X   X  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [_] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x5f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        " XXXXXX ")},
    {/* [`] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x60,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [a] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x61,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [b] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x62,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [c] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x63,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [d] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x64,
     SYMBOL_OUTLINE_8X8("        "
                        "      X "
                        "      X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [e] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x65,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [f] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x66,
     SYMBOL_OUTLINE_8X8("        "
                        "    XXX "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [g] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x67,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [h] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x68,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [i] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x69,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [j] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x6a,
     SYMBOL_OUTLINE_8X8("        "
                        "     X  "
                        "        "
                        "    XX  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   ")},
    {/* [k] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x6b,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " X   XX "
                        " XXXX   "
                        " X  X   "
                        " X   XX "
                        "        ")},
    {/* [l] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x6c,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [m] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x6d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXX "
                        "X  X  X "
                        "X  X  X "
                        "X  X  X "
                        "        ")},
    {/* [n] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x6e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [o] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x6f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [p] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x70,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      ")},
    {/* [q] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x71,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "      X ")},
    {/* [r] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x72,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " X      "
                        "        ")},
    {/* [s] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x73,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXXXX  "
                        "      X "
                        " XXXXX  "
                        "        ")},
    {/* [t] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x74,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "    XXX "
                        "        ")},
    {/* [u] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x75,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [v] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x76,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " XX  XX "
                        "  X  X  "
                        "   XX   "
                        "        ")},
    {/* [w] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x77,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "X     X "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "        ")},
    {/* [x] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x78,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        "  XXXX  "
                        "  X  X  "
                        " X    X "
                        "        ")},
    {/* [y] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x79,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [z] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x7a,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        "    XX  "
                        "  XX    "
                        " XXXXXX "
                        "        ")},
    {/* [{] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x7b,
     SYMBOL_OUTLINE_8X8("        "
                        "    XX  "
                        "   X    "
                        "  X     "
                        "   X    "
                        "   X    "
                        "    XX  "
                        "        ")},
    {/* [|] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x7c,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [}] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x7d,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "    X   "
                        "     X  "
                        "    X   "
                        "    X   "
                        "  XX    "
                        "        ")},
    {/* [~] */
     SYMBOL_TAG_ASCII | SYMBOL_TAG_LATIN,
     0x7e,
     SYMBOL_OUTLINE_8X8(" XX   X "
                        "X  XXX  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
