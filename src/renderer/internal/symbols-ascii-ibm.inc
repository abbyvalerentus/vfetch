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
 * The symbol bitmaps are derived from https://github.com/dhepper/font8x8 by
 * Daniel Hepper <daniel@hepper.net>. Excerpt from the accompanying README:
 *
 * 8x8 monochrome bitmap font for rendering
 * ========================================
 *
 * A collection of header files containing a 8x8 bitmap font.
 *
 * [...]
 *
 * Author: Daniel Hepper <daniel@hepper.net>
 * License: Public Domain
 *
 * Credits
 * =======
 *
 * These header files are directly derived from an assembler file fetched from:
 * http://dimensionalrift.homelinux.net/combuster/mos3/?p=viewsource&file=/modules/gfx/font8_8.asm
 *
 * Original header:
 *
 * ; Summary: font8_8.asm
 * ; 8x8 monochrome bitmap fonts for rendering
 * ;
 * ; Author:
 * ;     Marcel Sondaar
 * ;     International Business Machines (public domain VGA fonts)
 * ;
 * ; License:
 * ;     Public Domain
 */

{SYMBOL_TAG_ASCII | SYMBOL_TAG_SPACE,
 ' ',
 SYMBOL_OUTLINE_8X8("        "
                    "        "
                    "        "
                    "        "
                    "        "
                    "        "
                    "        "
                    "        ")},
    {SYMBOL_TAG_ASCII,
     '!',
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  XXXX  "
                        "  XXXX  "
                        "   XX   "
                        "   XX   "
                        "        "
                        "   XX   "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '"',
     SYMBOL_OUTLINE_8X8(" XX XX  "
                        " XX XX  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '#',
     SYMBOL_OUTLINE_8X8(" XX XX  "
                        " XX XX  "
                        "XXXXXXX "
                        " XX XX  "
                        "XXXXXXX "
                        " XX XX  "
                        " XX XX  "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '$',
     SYMBOL_OUTLINE_8X8("  XX    "
                        " XXXXX  "
                        "XX      "
                        " XXXX   "
                        "    XX  "
                        "XXXXX   "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '%',
     SYMBOL_OUTLINE_8X8("        "
                        "XX   XX "
                        "XX  XX  "
                        "   XX   "
                        "  XX    "
                        " XX  XX "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '&',
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " XX XX  "
                        "  XXX   "
                        " XXX XX "
                        "XX XXX  "
                        "XX  XX  "
                        " XXX XX "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     0x27,
     SYMBOL_OUTLINE_8X8(" XX     "
                        " XX     "
                        "XX      "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '(',
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  XX    "
                        " XX     "
                        " XX     "
                        " XX     "
                        "  XX    "
                        "   XX   "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     ')',
     SYMBOL_OUTLINE_8X8(" XX     "
                        "  XX    "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "  XX    "
                        " XX     "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '*',
     SYMBOL_OUTLINE_8X8("        "
                        " XX  XX "
                        "  XXXX  "
                        "XXXXXXXX"
                        "  XXXX  "
                        " XX  XX "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '+',
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "  XX    "
                        "XXXXXX  "
                        "  XX    "
                        "  XX    "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     ',',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "  XX    "
                        "  XX    "
                        " XX     ")},
    {SYMBOL_TAG_ASCII,
     '-',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXX  "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '.',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "  XX    "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '/',
     SYMBOL_OUTLINE_8X8("     XX "
                        "    XX  "
                        "   XX   "
                        "  XX    "
                        " XX     "
                        "XX      "
                        "X       "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '0',
     SYMBOL_OUTLINE_8X8(" XXXXX  "
                        "XX   XX "
                        "XX  XXX "
                        "XX XXXX "
                        "XXXX XX "
                        "XXX  XX "
                        " XXXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '1',
     SYMBOL_OUTLINE_8X8("  XX    "
                        " XXX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "XXXXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '2',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "    XX  "
                        "  XXX   "
                        " XX     "
                        "XX  XX  "
                        "XXXXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '3',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "    XX  "
                        "  XXX   "
                        "    XX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '4',
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "  XXXX  "
                        " XX XX  "
                        "XX  XX  "
                        "XXXXXXX "
                        "    XX  "
                        "   XXXX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '5',
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        "XX      "
                        "XXXXX   "
                        "    XX  "
                        "    XX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '6',
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " XX     "
                        "XX      "
                        "XXXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '7',
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        "XX  XX  "
                        "    XX  "
                        "   XX   "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '8',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_DIGIT,
     '9',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXXX  "
                        "    XX  "
                        "   XX   "
                        " XXX    "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     ':',
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "  XX    "
                        "        "
                        "        "
                        "  XX    "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     ';',
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "  XX    "
                        "        "
                        "        "
                        "  XX    "
                        "  XX    "
                        " XX     ")},
    {SYMBOL_TAG_ASCII,
     '<',
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  XX    "
                        " XX     "
                        "XX      "
                        " XX     "
                        "  XX    "
                        "   XX   "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '=',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXX  "
                        "        "
                        "        "
                        "XXXXXX  "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '>',
     SYMBOL_OUTLINE_8X8(" XX     "
                        "  XX    "
                        "   XX   "
                        "    XX  "
                        "   XX   "
                        "  XX    "
                        " XX     "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '?',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "    XX  "
                        "   XX   "
                        "  XX    "
                        "        "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '@',
     SYMBOL_OUTLINE_8X8(" XXXXX  "
                        "XX   XX "
                        "XX XXXX "
                        "XX XXXX "
                        "XX XXXX "
                        "XX      "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'A',
     SYMBOL_OUTLINE_8X8("  XX    "
                        " XXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        "XXXXXX  "
                        "XX  XX  "
                        "XX  XX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'B',
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        " XX  XX "
                        " XX  XX "
                        " XXXXX  "
                        " XX  XX "
                        " XX  XX "
                        "XXXXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'C',
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XX  XX "
                        "XX      "
                        "XX      "
                        "XX      "
                        " XX  XX "
                        "  XXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'D',
     SYMBOL_OUTLINE_8X8("XXXXX   "
                        " XX XX  "
                        " XX  XX "
                        " XX  XX "
                        " XX  XX "
                        " XX XX  "
                        "XXXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'E',
     SYMBOL_OUTLINE_8X8("XXXXXXX "
                        " XX   X "
                        " XX X   "
                        " XXXX   "
                        " XX X   "
                        " XX   X "
                        "XXXXXXX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'F',
     SYMBOL_OUTLINE_8X8("XXXXXXX "
                        " XX   X "
                        " XX X   "
                        " XXXX   "
                        " XX X   "
                        " XX     "
                        "XXXX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'G',
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XX  XX "
                        "XX      "
                        "XX      "
                        "XX  XXX "
                        " XX  XX "
                        "  XXXXX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'H',
     SYMBOL_OUTLINE_8X8("XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XXXXXX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'I',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'J',
     SYMBOL_OUTLINE_8X8("   XXXX "
                        "    XX  "
                        "    XX  "
                        "    XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'K',
     SYMBOL_OUTLINE_8X8("XXX  XX "
                        " XX  XX "
                        " XX XX  "
                        " XXXX   "
                        " XX XX  "
                        " XX  XX "
                        "XXX  XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'L',
     SYMBOL_OUTLINE_8X8("XXXX    "
                        " XX     "
                        " XX     "
                        " XX     "
                        " XX   X "
                        " XX  XX "
                        "XXXXXXX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'M',
     SYMBOL_OUTLINE_8X8("XX   XX "
                        "XXX XXX "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XX X XX "
                        "XX   XX "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'N',
     SYMBOL_OUTLINE_8X8("XX   XX "
                        "XXX  XX "
                        "XXXX XX "
                        "XX XXXX "
                        "XX  XXX "
                        "XX   XX "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'O',
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " XX XX  "
                        "XX   XX "
                        "XX   XX "
                        "XX   XX "
                        " XX XX  "
                        "  XXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'P',
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        " XX  XX "
                        " XX  XX "
                        " XXXXX  "
                        " XX     "
                        " XX     "
                        "XXXX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'Q',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX XXX  "
                        " XXXX   "
                        "   XXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'R',
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        " XX  XX "
                        " XX  XX "
                        " XXXXX  "
                        " XX XX  "
                        " XX  XX "
                        "XXX  XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'S',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "XX  XX  "
                        "XXX     "
                        " XXX    "
                        "   XXX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'T',
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        "X XX X  "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'U',
     SYMBOL_OUTLINE_8X8("XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XXXXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'V',
     SYMBOL_OUTLINE_8X8("XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'W',
     SYMBOL_OUTLINE_8X8("XX   XX "
                        "XX   XX "
                        "XX   XX "
                        "XX X XX "
                        "XXXXXXX "
                        "XXX XXX "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'X',
     SYMBOL_OUTLINE_8X8("XX   XX "
                        "XX   XX "
                        " XX XX  "
                        "  XXX   "
                        "  XXX   "
                        " XX XX  "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'Y',
     SYMBOL_OUTLINE_8X8("XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "  XX    "
                        "  XX    "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'Z',
     SYMBOL_OUTLINE_8X8("XXXXXXX "
                        "XX   XX "
                        "X   XX  "
                        "   XX   "
                        "  XX  X "
                        " XX  XX "
                        "XXXXXXX "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '[',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        " XX     "
                        " XX     "
                        " XX     "
                        " XX     "
                        " XX     "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '\\',
     SYMBOL_OUTLINE_8X8("XX      "
                        " XX     "
                        "  XX    "
                        "   XX   "
                        "    XX  "
                        "     XX "
                        "      X "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     ']',
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '^',
     SYMBOL_OUTLINE_8X8("   X    "
                        "  XXX   "
                        " XX XX  "
                        "XX   XX "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '_',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXX "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '`',
     SYMBOL_OUTLINE_8X8("  XX    "
                        "  XX    "
                        "   XX   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'a',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXX   "
                        "    XX  "
                        " XXXXX  "
                        "XX  XX  "
                        " XXX XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'b',
     SYMBOL_OUTLINE_8X8("XXX     "
                        " XX     "
                        " XX     "
                        " XXXXX  "
                        " XX  XX "
                        " XX  XX "
                        "XX XXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'c',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXX   "
                        "XX  XX  "
                        "XX      "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'd',
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "    XX  "
                        "    XX  "
                        " XXXXX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXX XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'e',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXX   "
                        "XX  XX  "
                        "XXXXXX  "
                        "XX      "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'f',
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " XX XX  "
                        " XX     "
                        "XXXX    "
                        " XX     "
                        " XX     "
                        "XXXX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'g',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXX XX "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXXX  "
                        "    XX  "
                        "XXXXX   ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'h',
     SYMBOL_OUTLINE_8X8("XXX     "
                        " XX     "
                        " XX XX  "
                        " XXX XX "
                        " XX  XX "
                        " XX  XX "
                        "XXX  XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'i',
     SYMBOL_OUTLINE_8X8("  XX    "
                        "        "
                        " XXX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'j',
     SYMBOL_OUTLINE_8X8("    XX  "
                        "        "
                        "    XX  "
                        "    XX  "
                        "    XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'k',
     SYMBOL_OUTLINE_8X8("XXX     "
                        " XX     "
                        " XX  XX "
                        " XX XX  "
                        " XXXX   "
                        " XX XX  "
                        "XXX  XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'l',
     SYMBOL_OUTLINE_8X8(" XXX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        "  XX    "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'm',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX  XX  "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XX X XX "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'n',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'o',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXX   "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'p',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX XXX  "
                        " XX  XX "
                        " XX  XX "
                        " XXXXX  "
                        " XX     "
                        "XXXX    ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'q',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXX XX "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXXX  "
                        "    XX  "
                        "   XXXX ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'r',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX XXX  "
                        " XXX XX "
                        " XX  XX "
                        " XX     "
                        "XXXX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     's',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXXX  "
                        "XX      "
                        " XXXX   "
                        "    XX  "
                        "XXXXX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     't',
     SYMBOL_OUTLINE_8X8("   X    "
                        "  XX    "
                        " XXXXX  "
                        "  XX    "
                        "  XX    "
                        "  XX X  "
                        "   XX   "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'u',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXX XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'v',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXX   "
                        "  XX    "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'w',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX   XX "
                        "XX X XX "
                        "XXXXXXX "
                        "XXXXXXX "
                        " XX XX  "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'x',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX   XX "
                        " XX XX  "
                        "  XXX   "
                        " XX XX  "
                        "XX   XX "
                        "        ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'y',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XX  XX  "
                        "XX  XX  "
                        "XX  XX  "
                        " XXXXX  "
                        "    XX  "
                        "XXXXX   ")},
    {SYMBOL_TAG_ASCII | SYMBOL_TAG_ALPHA,
     'z',
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXX  "
                        "X  XX   "
                        "  XX    "
                        " XX  X  "
                        "XXXXXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '{',
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "  XX    "
                        "  XX    "
                        "XXX     "
                        "  XX    "
                        "  XX    "
                        "   XXX  "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '|',
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "        "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '}',
     SYMBOL_OUTLINE_8X8("XXX     "
                        "  XX    "
                        "  XX    "
                        "   XXX  "
                        "  XX    "
                        "  XX    "
                        "XXX     "
                        "        ")},
    {SYMBOL_TAG_ASCII,
     '~',
     SYMBOL_OUTLINE_8X8(" XXX XX "
                        "XX XXX  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
