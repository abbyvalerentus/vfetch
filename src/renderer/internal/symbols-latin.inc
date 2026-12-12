/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2024-2025 Hans Petter Jansson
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
 * These are Latin symbols not in the ASCII 7-bit range. The bitmaps are a
 * close match to the Terminus font (specifically ter-x14n.pcf).
 */

{/* [¡] */
 SYMBOL_TAG_LATIN,
 0xa1,
 SYMBOL_OUTLINE_8X8("        "
                    "   X    "
                    "        "
                    "   X    "
                    "   X    "
                    "   X    "
                    "   X    "
                    "        ")},
    {/* [¢] */
     SYMBOL_TAG_LATIN,
     0xa2,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "   X    "
                        "XXXXXXX "
                        "X  X    "
                        "X  X  X "
                        " XXXXX  "
                        "   X    ")},
    {/* [£] */
     SYMBOL_TAG_LATIN,
     0xa3,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        " XXXX   "
                        "  X     "
                        "  X     "
                        " XXXXXX "
                        "        ")},
    {/* [¤] */
     SYMBOL_TAG_LATIN,
     0xa4,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " X   X  "
                        " XXXXX  "
                        " X   X  "
                        "  XXX   "
                        " X   X  "
                        "        ")},
    {/* [¥] */
     SYMBOL_TAG_LATIN,
     0xa5,
     SYMBOL_OUTLINE_8X8("        "
                        "X     X "
                        " X   X  "
                        "  XXX   "
                        " XXXXX  "
                        " XXXXX  "
                        "   X    "
                        "        ")},
    {/* [¦] */
     SYMBOL_TAG_LATIN,
     0xa6,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [§] */
     SYMBOL_TAG_LATIN,
     0xa7,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " X   X  "
                        "  XX    "
                        " X  XX  "
                        " XX  X  "
                        "   XX   "
                        " X   X  "
                        "  XXX   ")},
    {/* [¨] */
     SYMBOL_TAG_LATIN,
     0xa8,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [©] */
     SYMBOL_TAG_LATIN,
     0xa9,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXXXX"
                        "X XXXX X"
                        "X X    X"
                        "X  XXX X"
                        " XXXXXX "
                        "        ")},
    {/* [ª] */
     SYMBOL_TAG_LATIN,
     0xaa,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        "     X  "
                        " XX  X  "
                        "  XXX   "
                        " XXXXX  "
                        "        "
                        "        "
                        "        ")},
    {/* [«] */
     SYMBOL_TAG_LATIN,
     0xab,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XX XX "
                        "XX XX   "
                        " XX XX  "
                        "   X  X "
                        "        ")},
    {/* [¬] */
     SYMBOL_TAG_LATIN,
     0xac,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        "      X "
                        "        "
                        "        "
                        "        ")},
    {/* [®] */
     SYMBOL_TAG_LATIN,
     0xae,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXXXX"
                        "X X  X X"
                        "X XXX  X"
                        "X X  X X"
                        " XXXXXX "
                        "        ")},
    {/* [¯] */
     SYMBOL_TAG_LATIN,
     0xaf,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [°] */
     SYMBOL_TAG_LATIN,
     0xb0,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        "   XX   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [±] */
     SYMBOL_TAG_LATIN,
     0xb1,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        " XXXXX  "
                        "        ")},
    {/* [²] */
     SYMBOL_TAG_LATIN,
     0xb2,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        "    X   "
                        "  XXXX  "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [³] */
     SYMBOL_TAG_LATIN,
     0xb3,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        "    XX  "
                        "     X  "
                        "  XXXX  "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [´] */
     SYMBOL_TAG_LATIN,
     0xb4,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [µ] */
     SYMBOL_TAG_LATIN,
     0xb5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " X    X "
                        " X   XX "
                        " XXXX X "
                        " X      ")},
    {/* [¶] */
     SYMBOL_TAG_LATIN,
     0xb6,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "X  X  X "
                        "X  X  X "
                        " XXX  X "
                        "   X  X "
                        "   X  X "
                        "        ")},
    {/* [·] */
     SYMBOL_TAG_LATIN,
     0xb7,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   X    "
                        "   X    "
                        "        "
                        "        "
                        "        ")},
    {/* [¸] */
     SYMBOL_TAG_LATIN,
     0xb8,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "   X    "
                        "  X     ")},
    {/* [¹] */
     SYMBOL_TAG_LATIN,
     0xb9,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  XX    "
                        "   X    "
                        "  XXX   "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [º] */
     SYMBOL_TAG_LATIN,
     0xba,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " X   X  "
                        " X   X  "
                        "  XXX   "
                        " XXXXX  "
                        "        "
                        "        "
                        "        ")},
    {/* [»] */
     SYMBOL_TAG_LATIN,
     0xbb,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XX XX   "
                        "  XX XX "
                        " XX XX  "
                        "X  X    "
                        "        ")},
    {/* [¼] */
     SYMBOL_TAG_LATIN,
     0xbc,
     SYMBOL_OUTLINE_8X8(" XX     "
                        "  X   X "
                        "  X  X  "
                        "   XX   "
                        " XX  XX "
                        "X   X X "
                        "    XXX "
                        "      X ")},
    {/* [½] */
     SYMBOL_TAG_LATIN,
     0xbd,
     SYMBOL_OUTLINE_8X8(" XX     "
                        "  X   X "
                        "  X  X  "
                        "   XX   "
                        " XX XX  "
                        "X  X  X "
                        "    X   "
                        "   XXXX ")},
    {/* [¾] */
     SYMBOL_TAG_LATIN,
     0xbe,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        " XX   X "
                        "XXX  X  "
                        "   XX   "
                        " XX  XX "
                        "X   X X "
                        "    XXX "
                        "      X ")},
    {/* [¿] */
     SYMBOL_TAG_LATIN,
     0xbf,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "        "
                        "   X    "
                        " XX   X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [À] */
     SYMBOL_TAG_LATIN,
     0xc0,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Á] */
     SYMBOL_TAG_LATIN,
     0xc1,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Â] */
     SYMBOL_TAG_LATIN,
     0xc2,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ã] */
     SYMBOL_TAG_LATIN,
     0xc3,
     SYMBOL_OUTLINE_8X8(" XXXXXX "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ä] */
     SYMBOL_TAG_LATIN,
     0xc4,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Å] */
     SYMBOL_TAG_LATIN,
     0xc5,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Æ] */
     SYMBOL_TAG_LATIN,
     0xc6,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "X  X    "
                        "XXXXXX  "
                        "X  X    "
                        "X  X    "
                        "X  XXXX "
                        "        ")},
    {/* [Ç] */
     SYMBOL_TAG_LATIN,
     0xc7,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "  X     ")},
    {/* [È] */
     SYMBOL_TAG_LATIN,
     0xc8,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " XXXX   "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [É] */
     SYMBOL_TAG_LATIN,
     0xc9,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " XXXX   "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [Ê] */
     SYMBOL_TAG_LATIN,
     0xca,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " XXXX   "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [Ë] */
     SYMBOL_TAG_LATIN,
     0xcb,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " XXXX   "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [Ì] */
     SYMBOL_TAG_LATIN,
     0xcc,
     SYMBOL_OUTLINE_8X8("  XX    "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Í] */
     SYMBOL_TAG_LATIN,
     0xcd,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Î] */
     SYMBOL_TAG_LATIN,
     0xce,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ï] */
     SYMBOL_TAG_LATIN,
     0xcf,
     SYMBOL_OUTLINE_8X8(" X   X  "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ð] */
     SYMBOL_TAG_LATIN,
     0xd0,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        "XXXX  X "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [Ñ] */
     SYMBOL_TAG_LATIN,
     0xd1,
     SYMBOL_OUTLINE_8X8(" XXXXXX "
                        " X    X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ò] */
     SYMBOL_TAG_LATIN,
     0xd2,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ó] */
     SYMBOL_TAG_LATIN,
     0xd3,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ô] */
     SYMBOL_TAG_LATIN,
     0xd4,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Õ] */
     SYMBOL_TAG_LATIN,
     0xd5,
     SYMBOL_OUTLINE_8X8(" XXXXXX "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ö] */
     SYMBOL_TAG_LATIN,
     0xd6,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [×] */
     SYMBOL_TAG_LATIN,
     0xd7,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XX  XX "
                        "   XX   "
                        "  X  X  "
                        " X    X "
                        "        ")},
    {/* [Ø] */
     SYMBOL_TAG_LATIN,
     0xd8,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    XX"
                        " X  XXX "
                        " XXX  X "
                        "XX    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ù] */
     SYMBOL_TAG_LATIN,
     0xd9,
     SYMBOL_OUTLINE_8X8("  XXX   "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ú] */
     SYMBOL_TAG_LATIN,
     0xda,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Û] */
     SYMBOL_TAG_LATIN,
     0xdb,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ü] */
     SYMBOL_TAG_LATIN,
     0xdc,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ý] */
     SYMBOL_TAG_LATIN,
     0xdd,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "X     X "
                        " X   X  "
                        " XX XX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Þ] */
     SYMBOL_TAG_LATIN,
     0xde,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      "
                        "        ")},
    {/* [ß] */
     SYMBOL_TAG_LATIN,
     0xdf,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        " X   X  "
                        " XXXXX  "
                        " X    X "
                        " XX   X "
                        " X XXX  "
                        "        ")},
    {/* [à] */
     SYMBOL_TAG_LATIN,
     0xe0,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "    X   "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [á] */
     SYMBOL_TAG_LATIN,
     0xe1,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [â] */
     SYMBOL_TAG_LATIN,
     0xe2,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "        "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [ã] */
     SYMBOL_TAG_LATIN,
     0xe3,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX  X "
                        " X  XX  "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [ä] */
     SYMBOL_TAG_LATIN,
     0xe4,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [å] */
     SYMBOL_TAG_LATIN,
     0xe5,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "   XX   "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [æ] */
     SYMBOL_TAG_LATIN,
     0xe6,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXX  X "
                        "X  XXXX "
                        " XX XX  "
                        "        ")},
    {/* [ç] */
     SYMBOL_TAG_LATIN,
     0xe7,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "  X     ")},
    {/* [è] */
     SYMBOL_TAG_LATIN,
     0xe8,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "    X   "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [é] */
     SYMBOL_TAG_LATIN,
     0xe9,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [ê] */
     SYMBOL_TAG_LATIN,
     0xea,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "        "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [ë] */
     SYMBOL_TAG_LATIN,
     0xeb,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [ì] */
     SYMBOL_TAG_LATIN,
     0xec,
     SYMBOL_OUTLINE_8X8("        "
                        "  X     "
                        "   X    "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [í] */
     SYMBOL_TAG_LATIN,
     0xed,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [î] */
     SYMBOL_TAG_LATIN,
     0xee,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        " X  X   "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ï] */
     SYMBOL_TAG_LATIN,
     0xef,
     SYMBOL_OUTLINE_8X8("        "
                        " X  X   "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ð] */
     SYMBOL_TAG_LATIN,
     0xf0,
     SYMBOL_OUTLINE_8X8("        "
                        "  X X   "
                        "  X XX  "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ñ] */
     SYMBOL_TAG_LATIN,
     0xf1,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX  X "
                        " X  XX  "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ò] */
     SYMBOL_TAG_LATIN,
     0xf2,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "    X   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ó] */
     SYMBOL_TAG_LATIN,
     0xf3,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ô] */
     SYMBOL_TAG_LATIN,
     0xf4,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [õ] */
     SYMBOL_TAG_LATIN,
     0xf5,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX  X "
                        " X  XX  "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ö] */
     SYMBOL_TAG_LATIN,
     0xf6,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [÷] */
     SYMBOL_TAG_LATIN,
     0xf7,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "   X    "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "        "
                        "        ")},
    {/* [ø] */
     SYMBOL_TAG_LATIN,
     0xf8,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "      X "
                        " XXXXXX "
                        " X XX X "
                        " XX   X "
                        "X XXXX  "
                        "        ")},
    {/* [ù] */
     SYMBOL_TAG_LATIN,
     0xf9,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "    X   "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [ú] */
     SYMBOL_TAG_LATIN,
     0xfa,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [û] */
     SYMBOL_TAG_LATIN,
     0xfb,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [ü] */
     SYMBOL_TAG_LATIN,
     0xfc,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [ý] */
     SYMBOL_TAG_LATIN,
     0xfd,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [þ] */
     SYMBOL_TAG_LATIN,
     0xfe,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      ")},
    {/* [ÿ] */
     SYMBOL_TAG_LATIN,
     0xff,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ā] */
     SYMBOL_TAG_LATIN,
     0x100,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ā] */
     SYMBOL_TAG_LATIN,
     0x101,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "   XX   "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ă] */
     SYMBOL_TAG_LATIN,
     0x102,
     SYMBOL_OUTLINE_8X8("  X XX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ă] */
     SYMBOL_TAG_LATIN,
     0x103,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ą] */
     SYMBOL_TAG_LATIN,
     0x104,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "     XXX")},
    {/* [ą] */
     SYMBOL_TAG_LATIN,
     0x105,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "      XX")},
    {/* [Ć] */
     SYMBOL_TAG_LATIN,
     0x106,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ć] */
     SYMBOL_TAG_LATIN,
     0x107,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ĉ] */
     SYMBOL_TAG_LATIN,
     0x108,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ĉ] */
     SYMBOL_TAG_LATIN,
     0x109,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ċ] */
     SYMBOL_TAG_LATIN,
     0x10a,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ċ] */
     SYMBOL_TAG_LATIN,
     0x10b,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Č] */
     SYMBOL_TAG_LATIN,
     0x10c,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [č] */
     SYMBOL_TAG_LATIN,
     0x10d,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ď] */
     SYMBOL_TAG_LATIN,
     0x10e,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [ď] */
     SYMBOL_TAG_LATIN,
     0x10f,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "   XX X "
                        "      X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Đ] */
     SYMBOL_TAG_LATIN,
     0x110,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        "XXXX  X "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [đ] */
     SYMBOL_TAG_LATIN,
     0x111,
     SYMBOL_OUTLINE_8X8("        "
                        "      X "
                        "    XXX "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ē] */
     SYMBOL_TAG_LATIN,
     0x112,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ē] */
     SYMBOL_TAG_LATIN,
     0x113,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXX   "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [Ĕ] */
     SYMBOL_TAG_LATIN,
     0x114,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ĕ] */
     SYMBOL_TAG_LATIN,
     0x115,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [Ė] */
     SYMBOL_TAG_LATIN,
     0x116,
     SYMBOL_OUTLINE_8X8("   X    "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ė] */
     SYMBOL_TAG_LATIN,
     0x117,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "        "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [Ę] */
     SYMBOL_TAG_LATIN,
     0x118,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "      XX")},
    {/* [ę] */
     SYMBOL_TAG_LATIN,
     0x119,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "     XX ")},
    {/* [Ě] */
     SYMBOL_TAG_LATIN,
     0x11a,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ě] */
     SYMBOL_TAG_LATIN,
     0x11b,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X XX X "
                        " X      "
                        "  XXXX  "
                        "        ")},
    {/* [Ĝ] */
     SYMBOL_TAG_LATIN,
     0x11c,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ĝ] */
     SYMBOL_TAG_LATIN,
     0x11d,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ğ] */
     SYMBOL_TAG_LATIN,
     0x11e,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ğ] */
     SYMBOL_TAG_LATIN,
     0x11f,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ġ] */
     SYMBOL_TAG_LATIN,
     0x120,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ġ] */
     SYMBOL_TAG_LATIN,
     0x121,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ģ] */
     SYMBOL_TAG_LATIN,
     0x122,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "  X     ")},
    {/* [ģ] */
     SYMBOL_TAG_LATIN,
     0x123,
     SYMBOL_OUTLINE_8X8("     X  "
                        "    X   "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ĥ] */
     SYMBOL_TAG_LATIN,
     0x124,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "        "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ĥ] */
     SYMBOL_TAG_LATIN,
     0x125,
     SYMBOL_OUTLINE_8X8("   XXXX "
                        " X      "
                        " X      "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ħ] */
     SYMBOL_TAG_LATIN,
     0x126,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        "XXX  XXX"
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ħ] */
     SYMBOL_TAG_LATIN,
     0x127,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " XXX    "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ĩ] */
     SYMBOL_TAG_LATIN,
     0x128,
     SYMBOL_OUTLINE_8X8(" XXXXXX "
                        "        "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ĩ] */
     SYMBOL_TAG_LATIN,
     0x129,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX XX "
                        " X  X   "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ī] */
     SYMBOL_TAG_LATIN,
     0x12a,
     SYMBOL_OUTLINE_8X8(" XXXXX  "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ī] */
     SYMBOL_TAG_LATIN,
     0x12b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXX   "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ĭ] */
     SYMBOL_TAG_LATIN,
     0x12c,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ĭ] */
     SYMBOL_TAG_LATIN,
     0x12d,
     SYMBOL_OUTLINE_8X8("        "
                        " X  X   "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Į] */
     SYMBOL_TAG_LATIN,
     0x12e,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "    XX  ")},
    {/* [į] */
     SYMBOL_TAG_LATIN,
     0x12f,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "    XX  ")},
    {/* [İ] */
     SYMBOL_TAG_LATIN,
     0x130,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ı] */
     SYMBOL_TAG_LATIN,
     0x131,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ĳ] */
     SYMBOL_TAG_LATIN,
     0x132,
     SYMBOL_OUTLINE_8X8("        "
                        "XXX  XXX"
                        " X    X "
                        " X    X "
                        " X    X "
                        " X X  X "
                        "XXX XX  "
                        "        ")},
    {/* [ĳ] */
     SYMBOL_TAG_LATIN,
     0x133,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        "        "
                        "XX   XX "
                        " X    X "
                        " X    X "
                        "XXXX  X "
                        "    XX  ")},
    {/* [Ĵ] */
     SYMBOL_TAG_LATIN,
     0x134,
     SYMBOL_OUTLINE_8X8("    XX  "
                        "   X  X "
                        "     X  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   "
                        "        ")},
    {/* [ĵ] */
     SYMBOL_TAG_LATIN,
     0x135,
     SYMBOL_OUTLINE_8X8("        "
                        "    XX  "
                        "   X  X "
                        "    XX  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   ")},
    {/* [Ķ] */
     SYMBOL_TAG_LATIN,
     0x136,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X  XX  "
                        " XXX    "
                        " XXX    "
                        " X  XX  "
                        " X X  X "
                        "  X     ")},
    {/* [ķ] */
     SYMBOL_TAG_LATIN,
     0x137,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " X   XX "
                        " XXXX   "
                        " X  XX  "
                        " X X  X "
                        "  X     ")},
    {/* [ĸ] */
     SYMBOL_TAG_LATIN,
     0x138,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X   XX "
                        " XXXX   "
                        " X  XX  "
                        " X    X "
                        "        ")},
    {/* [Ĺ] */
     SYMBOL_TAG_LATIN,
     0x139,
     SYMBOL_OUTLINE_8X8(" XX     "
                        "        "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ĺ] */
     SYMBOL_TAG_LATIN,
     0x13a,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ļ] */
     SYMBOL_TAG_LATIN,
     0x13b,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "  X     ")},
    {/* [ļ] */
     SYMBOL_TAG_LATIN,
     0x13c,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "  X     ")},
    {/* [Ľ] */
     SYMBOL_TAG_LATIN,
     0x13d,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        " X XX   "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ľ] */
     SYMBOL_TAG_LATIN,
     0x13e,
     SYMBOL_OUTLINE_8X8(" XXXX   "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ŀ] */
     SYMBOL_TAG_LATIN,
     0x13f,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " X   X  "
                        " X   X  "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ŀ] */
     SYMBOL_TAG_LATIN,
     0x140,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "   X    "
                        "   X   X"
                        "   X   X"
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ł] */
     SYMBOL_TAG_LATIN,
     0x141,
     SYMBOL_OUTLINE_8X8("        "
                        " X      "
                        " X      "
                        " XX     "
                        "XX      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ł] */
     SYMBOL_TAG_LATIN,
     0x142,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX    "
                        "   X    "
                        "   XX   "
                        "  XX    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ń] */
     SYMBOL_TAG_LATIN,
     0x143,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        " X    X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ń] */
     SYMBOL_TAG_LATIN,
     0x144,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ņ] */
     SYMBOL_TAG_LATIN,
     0x145,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X X  X "
                        "  X     ")},
    {/* [ņ] */
     SYMBOL_TAG_LATIN,
     0x146,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X X  X "
                        "  X     ")},
    {/* [Ň] */
     SYMBOL_TAG_LATIN,
     0x147,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        " X XX X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ň] */
     SYMBOL_TAG_LATIN,
     0x148,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ŉ] */
     SYMBOL_TAG_LATIN,
     0x149,
     SYMBOL_OUTLINE_8X8(" X      "
                        " X      "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ŋ] */
     SYMBOL_TAG_LATIN,
     0x14a,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X    X "
                        "    XX  ")},
    {/* [ŋ] */
     SYMBOL_TAG_LATIN,
     0x14b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "    XX  ")},
    {/* [Ō] */
     SYMBOL_TAG_LATIN,
     0x14c,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ō] */
     SYMBOL_TAG_LATIN,
     0x14d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "   XX   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ŏ] */
     SYMBOL_TAG_LATIN,
     0x14e,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "   XX   "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ŏ] */
     SYMBOL_TAG_LATIN,
     0x14f,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ő] */
     SYMBOL_TAG_LATIN,
     0x150,
     SYMBOL_OUTLINE_8X8("  XX XX "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ő] */
     SYMBOL_TAG_LATIN,
     0x151,
     SYMBOL_OUTLINE_8X8("        "
                        "   X  X "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Œ] */
     SYMBOL_TAG_LATIN,
     0x152,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "X  X    "
                        "X  XXX  "
                        "X  X    "
                        "X  X    "
                        " XXXXXX "
                        "        ")},
    {/* [œ] */
     SYMBOL_TAG_LATIN,
     0x153,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXX "
                        "X  XXXX "
                        "X  X    "
                        " XXXXXX "
                        "        ")},
    {/* [Ŕ] */
     SYMBOL_TAG_LATIN,
     0x154,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X  X   "
                        " X   XX "
                        "        ")},
    {/* [ŕ] */
     SYMBOL_TAG_LATIN,
     0x155,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " X      "
                        "        ")},
    {/* [Ŗ] */
     SYMBOL_TAG_LATIN,
     0x156,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X  X   "
                        " X X XX "
                        "  X     ")},
    {/* [ŗ] */
     SYMBOL_TAG_LATIN,
     0x157,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " XX     "
                        " X      ")},
    {/* [Ř] */
     SYMBOL_TAG_LATIN,
     0x158,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X  X   "
                        " X   XX "
                        "        ")},
    {/* [ř] */
     SYMBOL_TAG_LATIN,
     0x159,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " X      "
                        "        ")},
    {/* [Ś] */
     SYMBOL_TAG_LATIN,
     0x15a,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        "  XXXXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ś] */
     SYMBOL_TAG_LATIN,
     0x15b,
     SYMBOL_OUTLINE_8X8("        "
                        "     X  "
                        "    X   "
                        " XXXXXX "
                        " XXXXX  "
                        "      X "
                        " XXXXX  "
                        "        ")},
    {/* [Ŝ] */
     SYMBOL_TAG_LATIN,
     0x15c,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        "  XXXXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ŝ] */
     SYMBOL_TAG_LATIN,
     0x15d,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        " XXXXXX "
                        " XXXXX  "
                        "      X "
                        " XXXXX  "
                        "        ")},
    {/* [Ş] */
     SYMBOL_TAG_LATIN,
     0x15e,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " XXXXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "  X     ")},
    {/* [ş] */
     SYMBOL_TAG_LATIN,
     0x15f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXXXX  "
                        "      X "
                        " XXXXX  "
                        "  X     ")},
    {/* [Š] */
     SYMBOL_TAG_LATIN,
     0x160,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        "  XXXXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [š] */
     SYMBOL_TAG_LATIN,
     0x161,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " XXXXX  "
                        "      X "
                        " XXXXX  "
                        "        ")},
    {/* [Ţ] */
     SYMBOL_TAG_LATIN,
     0x162,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXX "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   XX   "
                        "   X    ")},
    {/* [ţ] */
     SYMBOL_TAG_LATIN,
     0x163,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "    XXX "
                        "    X   ")},
    {/* [Ť] */
     SYMBOL_TAG_LATIN,
     0x164,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "        "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [ť] */
     SYMBOL_TAG_LATIN,
     0x165,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "        "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "    XXX "
                        "        ")},
    {/* [Ŧ] */
     SYMBOL_TAG_LATIN,
     0x166,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXX "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [ŧ] */
     SYMBOL_TAG_LATIN,
     0x167,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        " XXXXX  "
                        "  XXX   "
                        "   X    "
                        "    XXX "
                        "        ")},
    {/* [Ũ] */
     SYMBOL_TAG_LATIN,
     0x168,
     SYMBOL_OUTLINE_8X8("  XX  X "
                        " X  XX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ũ] */
     SYMBOL_TAG_LATIN,
     0x169,
     SYMBOL_OUTLINE_8X8("        "
                        "  XX  X "
                        "    XX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ū] */
     SYMBOL_TAG_LATIN,
     0x16a,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ū] */
     SYMBOL_TAG_LATIN,
     0x16b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ŭ] */
     SYMBOL_TAG_LATIN,
     0x16c,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        " X XX X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ŭ] */
     SYMBOL_TAG_LATIN,
     0x16d,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ů] */
     SYMBOL_TAG_LATIN,
     0x16e,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "   XX   "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ů] */
     SYMBOL_TAG_LATIN,
     0x16f,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "   XX   "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ű] */
     SYMBOL_TAG_LATIN,
     0x170,
     SYMBOL_OUTLINE_8X8("  XX XX "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ű] */
     SYMBOL_TAG_LATIN,
     0x171,
     SYMBOL_OUTLINE_8X8("        "
                        "   X  X "
                        "  X  X  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ų] */
     SYMBOL_TAG_LATIN,
     0x172,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "     XX ")},
    {/* [ų] */
     SYMBOL_TAG_LATIN,
     0x173,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "      XX")},
    {/* [Ŵ] */
     SYMBOL_TAG_LATIN,
     0x174,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "        "
                        "X     X "
                        "X     X "
                        "X  X  X "
                        "X X X X "
                        "XX   XX "
                        "        ")},
    {/* [ŵ] */
     SYMBOL_TAG_LATIN,
     0x175,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        "X     X "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "        ")},
    {/* [Ŷ] */
     SYMBOL_TAG_LATIN,
     0x176,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "        "
                        "X     X "
                        " X   X  "
                        "  X X   "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [ŷ] */
     SYMBOL_TAG_LATIN,
     0x177,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  X  X  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ÿ] */
     SYMBOL_TAG_LATIN,
     0x178,
     SYMBOL_OUTLINE_8X8(" X   X  "
                        "        "
                        "X     X "
                        " X   X  "
                        "  X X   "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Ź] */
     SYMBOL_TAG_LATIN,
     0x179,
     SYMBOL_OUTLINE_8X8("   XX   "
                        " XXXXXX "
                        "      X "
                        "    XX  "
                        "  XX    "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ź] */
     SYMBOL_TAG_LATIN,
     0x17a,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        "   XX   "
                        "  X     "
                        " XXXXXX "
                        "        ")},
    {/* [Ż] */
     SYMBOL_TAG_LATIN,
     0x17b,
     SYMBOL_OUTLINE_8X8("   X    "
                        " XXXXXX "
                        "      X "
                        "    XX  "
                        "  XX    "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ż] */
     SYMBOL_TAG_LATIN,
     0x17c,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "        "
                        " XXXXXX "
                        "   XX   "
                        "  X     "
                        " XXXXXX "
                        "        ")},
    {/* [Ž] */
     SYMBOL_TAG_LATIN,
     0x17d,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " XXXXXX "
                        "      X "
                        "    XX  "
                        "  XX    "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ž] */
     SYMBOL_TAG_LATIN,
     0x17e,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        "   XX   "
                        "  X     "
                        " XXXXXX "
                        "        ")},
    {/* [ſ] */
     SYMBOL_TAG_LATIN,
     0x17f,
     SYMBOL_OUTLINE_8X8("        "
                        "    XXX "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Ɔ] */
     SYMBOL_TAG_LATIN,
     0x186,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        "      X "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ǝ] */
     SYMBOL_TAG_LATIN,
     0x18e,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "      X "
                        "   XXXX "
                        "      X "
                        "      X "
                        " XXXXXX "
                        "        ")},
    {/* [Ə] */
     SYMBOL_TAG_LATIN,
     0x18f,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        "      X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ɛ] */
     SYMBOL_TAG_LATIN,
     0x190,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        "  XXX   "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ƒ] */
     SYMBOL_TAG_LATIN,
     0x192,
     SYMBOL_OUTLINE_8X8("        "
                        "    XX  "
                        "   X  X "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "XXX     ")},
    {/* [Ɲ] */
     SYMBOL_TAG_LATIN,
     0x19d,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X    X "
                        "X       ")},
    {/* [ƞ] */
     SYMBOL_TAG_LATIN,
     0x19e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "      X ")},
    {/* [Ƶ] */
     SYMBOL_TAG_LATIN,
     0x1b5,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "     X  "
                        " XXXXXX "
                        "  XX    "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [ƶ] */
     SYMBOL_TAG_LATIN,
     0x1b6,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        "  XXXX  "
                        "   X    "
                        " XXXXXX "
                        "        ")},
    {/* [Ʒ] */
     SYMBOL_TAG_LATIN,
     0x1b7,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "     X  "
                        "   XXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ǎ] */
     SYMBOL_TAG_LATIN,
     0x1cd,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ǎ] */
     SYMBOL_TAG_LATIN,
     0x1ce,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        "  XXXXX "
                        " XXXXXX "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ǐ] */
     SYMBOL_TAG_LATIN,
     0x1cf,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [ǐ] */
     SYMBOL_TAG_LATIN,
     0x1d0,
     SYMBOL_OUTLINE_8X8("        "
                        " X  X   "
                        "  XX    "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ǒ] */
     SYMBOL_TAG_LATIN,
     0x1d1,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ǒ] */
     SYMBOL_TAG_LATIN,
     0x1d2,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ǔ] */
     SYMBOL_TAG_LATIN,
     0x1d3,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ǔ] */
     SYMBOL_TAG_LATIN,
     0x1d4,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "        ")},
    {/* [Ǣ] */
     SYMBOL_TAG_LATIN,
     0x1e2,
     SYMBOL_OUTLINE_8X8(" XXXXX  "
                        " XXXXXX "
                        "X  X    "
                        "XXXXXX  "
                        "X  X    "
                        "X  X    "
                        "X  XXXX "
                        "        ")},
    {/* [ǣ] */
     SYMBOL_TAG_LATIN,
     0x1e3,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "   XX   "
                        " XXXXXX "
                        " XXXXXX "
                        "X  X    "
                        " XX XX  "
                        "        ")},
    {/* [Ǥ] */
     SYMBOL_TAG_LATIN,
     0x1e4,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X  XXXX"
                        "  XXXX  "
                        "        ")},
    {/* [ǥ] */
     SYMBOL_TAG_LATIN,
     0x1e5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X  XXXX"
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ǧ] */
     SYMBOL_TAG_LATIN,
     0x1e6,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ǧ] */
     SYMBOL_TAG_LATIN,
     0x1e7,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ǩ] */
     SYMBOL_TAG_LATIN,
     0x1e8,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " X    X "
                        " X  XX  "
                        " XXX    "
                        " XXX    "
                        " X  XX  "
                        " X    X "
                        "        ")},
    {/* [ǩ] */
     SYMBOL_TAG_LATIN,
     0x1e9,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        " X      "
                        " X      "
                        " X   XX "
                        " XXXX   "
                        " X  XX  "
                        " X    X "
                        "        ")},
    {/* [Ǫ] */
     SYMBOL_TAG_LATIN,
     0x1ea,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "     XX ")},
    {/* [ǫ] */
     SYMBOL_TAG_LATIN,
     0x1eb,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "     XX ")},
    {/* [Ǭ] */
     SYMBOL_TAG_LATIN,
     0x1ec,
     SYMBOL_OUTLINE_8X8("  XXXX  "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "     XX ")},
    {/* [ǭ] */
     SYMBOL_TAG_LATIN,
     0x1ed,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXX   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "     XX ")},
    {/* [Ǯ] */
     SYMBOL_TAG_LATIN,
     0x1ee,
     SYMBOL_OUTLINE_8X8("   XXX  "
                        "  XXXXX "
                        "     X  "
                        "   XXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ǯ] */
     SYMBOL_TAG_LATIN,
     0x1ef,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "   XX   "
                        " XXXXXX "
                        "     X  "
                        "   XXX  "
                        "      X "
                        " XXXXX  ")},
    {/* [ǰ] */
     SYMBOL_TAG_LATIN,
     0x1f0,
     SYMBOL_OUTLINE_8X8("        "
                        "   X  X "
                        "        "
                        "    XX  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   ")},
    {/* [Ǵ] */
     SYMBOL_TAG_LATIN,
     0x1f4,
     SYMBOL_OUTLINE_8X8("    XX  "
                        "  XXXX  "
                        " X    X "
                        " X      "
                        " X  XXX "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ǵ] */
     SYMBOL_TAG_LATIN,
     0x1f5,
     SYMBOL_OUTLINE_8X8("        "
                        "     X  "
                        "    X   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [Ǽ] */
     SYMBOL_TAG_LATIN,
     0x1fc,
     SYMBOL_OUTLINE_8X8("    XX  "
                        " XXXXXX "
                        "X  X    "
                        "X  X    "
                        "XXXXXX  "
                        "X  X    "
                        "X  XXXX "
                        "        ")},
    {/* [ǽ] */
     SYMBOL_TAG_LATIN,
     0x1fd,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        " XXXXXX "
                        "X  X    "
                        " XX XX  "
                        "        ")},
    {/* [Ǿ] */
     SYMBOL_TAG_LATIN,
     0x1fe,
     SYMBOL_OUTLINE_8X8("    XX  "
                        "  XXXX  "
                        " X   XXX"
                        " X  X X "
                        " XXX  X "
                        "XX    X "
                        "  XXXX  "
                        "        ")},
    {/* [ǿ] */
     SYMBOL_TAG_LATIN,
     0x1ff,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X  X "
                        " XXXXXX "
                        " X XX X "
                        " XX   X "
                        "X XXXX  "
                        "        ")},
    {/* [Ș] */
     SYMBOL_TAG_LATIN,
     0x218,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " XXXXX  "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "  X     ")},
    {/* [ș] */
     SYMBOL_TAG_LATIN,
     0x219,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXXXX  "
                        "      X "
                        " XXXXX  "
                        "  X     ")},
    {/* [Ț] */
     SYMBOL_TAG_LATIN,
     0x21a,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXX "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   XX   "
                        "   X    ")},
    {/* [ț] */
     SYMBOL_TAG_LATIN,
     0x21b,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "    XXX "
                        "     X  ")},
    {/* [Ȳ] */
     SYMBOL_TAG_LATIN,
     0x232,
     SYMBOL_OUTLINE_8X8(" XXXXX  "
                        "X     X "
                        " X   X  "
                        " XX XX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [ȳ] */
     SYMBOL_TAG_LATIN,
     0x233,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXXX "
                        "  XXXX  ")},
    {/* [ȷ] */
     SYMBOL_TAG_LATIN,
     0x237,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "    XX  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   ")},
    {/* [ɔ] */
     SYMBOL_TAG_LATIN,
     0x254,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        "      X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ɘ] */
     SYMBOL_TAG_LATIN,
     0x258,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X XX X "
                        "      X "
                        "  XXXX  "
                        "        ")},
    {/* [ə] */
     SYMBOL_TAG_LATIN,
     0x259,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XXXXX "
                        " XXXX X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ɛ] */
     SYMBOL_TAG_LATIN,
     0x25b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXXX   "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ɲ] */
     SYMBOL_TAG_LATIN,
     0x272,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "X       ")},
    {/* [ʒ] */
     SYMBOL_TAG_LATIN,
     0x292,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        "     X  "
                        "   XXX  "
                        "      X "
                        " XXXXX  ")},
    {/* [ʻ] */
     SYMBOL_TAG_LATIN,
     0x2bb,
     SYMBOL_OUTLINE_8X8("    X   "
                        "   X    "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [ʼ] */
     SYMBOL_TAG_LATIN,
     0x2bc,
     SYMBOL_OUTLINE_8X8("    X   "
                        "   X    "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [ʽ] */
     SYMBOL_TAG_LATIN,
     0x2bd,
     SYMBOL_OUTLINE_8X8("   X    "
                        "    X   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [ˆ] */
     SYMBOL_TAG_LATIN,
     0x2c6,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [ˇ] */
     SYMBOL_TAG_LATIN,
     0x2c7,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "   XX   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [˘] */
     SYMBOL_TAG_LATIN,
     0x2d8,
     SYMBOL_OUTLINE_8X8("  X  X  "
                        "   XX   "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [˙] */
     SYMBOL_TAG_LATIN,
     0x2d9,
     SYMBOL_OUTLINE_8X8("   X    "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [˛] */
     SYMBOL_TAG_LATIN,
     0x2db,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "     X  "
                        "    XXX ")},
    {/* [˜] */
     SYMBOL_TAG_LATIN,
     0x2dc,
     SYMBOL_OUTLINE_8X8("  XX  X "
                        " X  XX  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [˝] */
     SYMBOL_TAG_LATIN,
     0x2dd,
     SYMBOL_OUTLINE_8X8("  XX XX "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [΄] */
     SYMBOL_TAG_LATIN,
     0x384,
     SYMBOL_OUTLINE_8X8("XX      "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [΅] */
     SYMBOL_TAG_LATIN,
     0x385,
     SYMBOL_OUTLINE_8X8("    X   "
                        "  XX X  "
                        "  X  X  "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [Ά] */
     SYMBOL_TAG_LATIN,
     0x386,
     SYMBOL_OUTLINE_8X8("XX      "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [·] */
     SYMBOL_TAG_LATIN,
     0x387,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   X    "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* [Έ] */
     SYMBOL_TAG_LATIN,
     0x388,
     SYMBOL_OUTLINE_8X8("XX      "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [Ή] */
     SYMBOL_TAG_LATIN,
     0x389,
     SYMBOL_OUTLINE_8X8("XX      "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ί] */
     SYMBOL_TAG_LATIN,
     0x38a,
     SYMBOL_OUTLINE_8X8("XX      "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ό] */
     SYMBOL_TAG_LATIN,
     0x38c,
     SYMBOL_OUTLINE_8X8("XX      "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ύ] */
     SYMBOL_TAG_LATIN,
     0x38e,
     SYMBOL_OUTLINE_8X8("XX      "
                        "        "
                        "X     X "
                        " X   X  "
                        "  X X   "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Ώ] */
     SYMBOL_TAG_LATIN,
     0x38f,
     SYMBOL_OUTLINE_8X8("XX      "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  X  X  "
                        " XX  XX "
                        "        ")},
    {/* [ΐ] */
     SYMBOL_TAG_LATIN,
     0x390,
     SYMBOL_OUTLINE_8X8("   X    "
                        " XX X   "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "    XX  "
                        "        ")},
    {/* [Α] */
     SYMBOL_TAG_LATIN,
     0x391,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Β] */
     SYMBOL_TAG_LATIN,
     0x392,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "        ")},
    {/* [Γ] */
     SYMBOL_TAG_LATIN,
     0x393,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        "        ")},
    {/* [Δ] */
     SYMBOL_TAG_LATIN,
     0x394,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "  X X   "
                        " XX XX  "
                        " X   X  "
                        "X     X "
                        "XXXXXXX "
                        "        ")},
    {/* [Ε] */
     SYMBOL_TAG_LATIN,
     0x395,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X      "
                        " XXXX   "
                        " X      "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [Ζ] */
     SYMBOL_TAG_LATIN,
     0x396,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "      X "
                        "    XX  "
                        "  XX    "
                        " X      "
                        " XXXXXX "
                        "        ")},
    {/* [Η] */
     SYMBOL_TAG_LATIN,
     0x397,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Θ] */
     SYMBOL_TAG_LATIN,
     0x398,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X XX X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Ι] */
     SYMBOL_TAG_LATIN,
     0x399,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Κ] */
     SYMBOL_TAG_LATIN,
     0x39a,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X  XX  "
                        " XXX    "
                        " XXX    "
                        " X  XX  "
                        " X    X "
                        "        ")},
    {/* [Λ] */
     SYMBOL_TAG_LATIN,
     0x39b,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "  X X   "
                        " XX XX  "
                        " X   X  "
                        "X     X "
                        "X     X "
                        "        ")},
    {/* [Μ] */
     SYMBOL_TAG_LATIN,
     0x39c,
     SYMBOL_OUTLINE_8X8("        "
                        "XX   XX "
                        "X X X X "
                        "X  X  X "
                        "X     X "
                        "X     X "
                        "X     X "
                        "        ")},
    {/* [Ν] */
     SYMBOL_TAG_LATIN,
     0x39d,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        " X    X "
                        " XXX  X "
                        " X  XXX "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ξ] */
     SYMBOL_TAG_LATIN | SYMBOL_TAG_EXTRA,
     0x39e,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "        "
                        "  XXXX  "
                        "        "
                        "        "
                        " XXXXXX "
                        "        ")},
    {/* [Ο] */
     SYMBOL_TAG_LATIN,
     0x39f,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [Π] */
     SYMBOL_TAG_LATIN,
     0x3a0,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [Ρ] */
     SYMBOL_TAG_LATIN,
     0x3a1,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      "
                        " X      "
                        "        ")},
    {/* [Σ] */
     SYMBOL_TAG_LATIN,
     0x3a3,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "  X     "
                        "   XX   "
                        "   XX   "
                        "  X     "
                        " XXXXXX "
                        "        ")},
    {/* [Τ] */
     SYMBOL_TAG_LATIN,
     0x3a4,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXX "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Υ] */
     SYMBOL_TAG_LATIN,
     0x3a5,
     SYMBOL_OUTLINE_8X8("        "
                        "X     X "
                        " X   X  "
                        " XX XX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [Φ] */
     SYMBOL_TAG_LATIN,
     0x3a6,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXX  "
                        "X  X  X "
                        "X  X  X "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "        ")},
    {/* [Χ] */
     SYMBOL_TAG_LATIN,
     0x3a7,
     SYMBOL_OUTLINE_8X8("        "
                        " X    X "
                        "  X  X  "
                        "   XX   "
                        "   XX   "
                        "  X  X  "
                        " X    X "
                        "        ")},
    {/* [Ψ] */
     SYMBOL_TAG_LATIN,
     0x3a8,
     SYMBOL_OUTLINE_8X8("        "
                        "X  X  X "
                        "X  X  X "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "   X    "
                        "        ")},
    {/* [Ω] */
     SYMBOL_TAG_LATIN,
     0x3a9,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  X  X  "
                        " XX  XX "
                        "        ")},
    {/* [Ϊ] */
     SYMBOL_TAG_LATIN,
     0x3aa,
     SYMBOL_OUTLINE_8X8(" X   X  "
                        "  XXX   "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "  XXX   "
                        "        ")},
    {/* [Ϋ] */
     SYMBOL_TAG_LATIN,
     0x3ab,
     SYMBOL_OUTLINE_8X8(" X   X  "
                        "        "
                        "X     X "
                        " X   X  "
                        "  X X   "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* [ά] */
     SYMBOL_TAG_LATIN,
     0x3ac,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        " X   X  "
                        " X   X  "
                        "  XXX X "
                        "        ")},
    {/* [έ] */
     SYMBOL_TAG_LATIN,
     0x3ad,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        " XXXX   "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ή] */
     SYMBOL_TAG_LATIN,
     0x3ae,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "      X ")},
    {/* [ί] */
     SYMBOL_TAG_LATIN,
     0x3af,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "    XX  "
                        "        ")},
    {/* [ΰ] */
     SYMBOL_TAG_LATIN,
     0x3b0,
     SYMBOL_OUTLINE_8X8("    X   "
                        "  XX X  "
                        "  X  X  "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [α] */
     SYMBOL_TAG_LATIN,
     0x3b1,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X   X  "
                        " X   X  "
                        "  XXX X "
                        "        ")},
    {/* [β] */
     SYMBOL_TAG_LATIN,
     0x3b2,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        " X   X  "
                        " XXXXX  "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      ")},
    {/* [γ] */
     SYMBOL_TAG_LATIN,
     0x3b3,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "X     X "
                        " X   X  "
                        "  X X   "
                        "   X    "
                        "   X    ")},
    {/* [δ] */
     SYMBOL_TAG_LATIN,
     0x3b4,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXXX "
                        "    X   "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ε] */
     SYMBOL_TAG_LATIN,
     0x3b5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " XXXX   "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ζ] */
     SYMBOL_TAG_LATIN,
     0x3b6,
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        "    X   "
                        "  XX    "
                        " X      "
                        " X      "
                        "  XXXX  "
                        "     XX ")},
    {/* [η] */
     SYMBOL_TAG_LATIN,
     0x3b7,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "      X ")},
    {/* [θ] */
     SYMBOL_TAG_LATIN,
     0x3b8,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        " X   X  "
                        " XXXXX  "
                        " X   X  "
                        " X   X  "
                        "  XXX   "
                        "        ")},
    {/* [ι] */
     SYMBOL_TAG_LATIN,
     0x3b9,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "    XX  "
                        "        ")},
    {/* [κ] */
     SYMBOL_TAG_LATIN,
     0x3ba,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X   XX "
                        " XXXX   "
                        " X  X   "
                        " X    X "
                        "        ")},
    {/* [λ] */
     SYMBOL_TAG_LATIN,
     0x3bb,
     SYMBOL_OUTLINE_8X8("        "
                        "  X     "
                        "   X    "
                        "  X X   "
                        " XX XX  "
                        " X   X  "
                        "X     X "
                        "        ")},
    {/* [μ] */
     SYMBOL_TAG_LATIN,
     0x3bc,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " X    X "
                        " X   XX "
                        " XXXX X "
                        " X      ")},
    {/* [ν] */
     SYMBOL_TAG_LATIN,
     0x3bd,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " XX  XX "
                        "  X  X  "
                        "   XX   "
                        "        ")},
    {/* [ξ] */
     SYMBOL_TAG_LATIN,
     0x3be,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXXX "
                        " X      "
                        "  XXXX  "
                        " X      "
                        " X      "
                        "  XXXX  "
                        "     XX ")},
    {/* [ο] */
     SYMBOL_TAG_LATIN,
     0x3bf,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [π] */
     SYMBOL_TAG_LATIN,
     0x3c0,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " X    X "
                        "        ")},
    {/* [ρ] */
     SYMBOL_TAG_LATIN,
     0x3c1,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        " X      ")},
    {/* [ς] */
     SYMBOL_TAG_LATIN,
     0x3c2,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X      "
                        "  XXXX  "
                        "     XX ")},
    {/* [σ] */
     SYMBOL_TAG_LATIN,
     0x3c3,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X   X  "
                        " X   X  "
                        "  XXX   "
                        "        ")},
    {/* [τ] */
     SYMBOL_TAG_LATIN,
     0x3c4,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXX "
                        "   X    "
                        "   X    "
                        "    XX  "
                        "        ")},
    {/* [υ] */
     SYMBOL_TAG_LATIN,
     0x3c5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [φ] */
     SYMBOL_TAG_LATIN,
     0x3c6,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XX XXXX "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "   X    ")},
    {/* [χ] */
     SYMBOL_TAG_LATIN,
     0x3c7,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " X    X "
                        "  X  X  "
                        "   XX   "
                        "  X  X  "
                        " X    X ")},
    {/* [ψ] */
     SYMBOL_TAG_LATIN,
     0x3c8,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "X  X  X "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "   X    ")},
    {/* [ω] */
     SYMBOL_TAG_LATIN,
     0x3c9,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XX   XX "
                        "X  X  X "
                        "X  X  X "
                        " XX XX  "
                        "        ")},
    {/* [ϊ] */
     SYMBOL_TAG_LATIN,
     0x3ca,
     SYMBOL_OUTLINE_8X8("        "
                        " X  X   "
                        "        "
                        "  XX    "
                        "   X    "
                        "   X    "
                        "    XX  "
                        "        ")},
    {/* [ϋ] */
     SYMBOL_TAG_LATIN,
     0x3cb,
     SYMBOL_OUTLINE_8X8("        "
                        "  X  X  "
                        "        "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ό] */
     SYMBOL_TAG_LATIN,
     0x3cc,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ύ] */
     SYMBOL_TAG_LATIN,
     0x3cd,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        " X    X "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ώ] */
     SYMBOL_TAG_LATIN,
     0x3ce,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "   X    "
                        "XX   XX "
                        "X  X  X "
                        "X  X  X "
                        " XX XX  "
                        "        ")},
    {/* [ϑ] */
     SYMBOL_TAG_LATIN,
     0x3d1,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXX   "
                        " X   X  "
                        "  XXXXX "
                        "X    X  "
                        " X   X  "
                        "  XXX   "
                        "        ")},
    {/* [ϕ] */
     SYMBOL_TAG_LATIN,
     0x3d5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "   X    "
                        "XXXXXXX "
                        "X  X  X "
                        "X  X  X "
                        " XXXXX  "
                        "   X    ")},
    {/* [ϰ] */
     SYMBOL_TAG_LATIN,
     0x3f0,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXX  XX "
                        "   XX   "
                        "  XX    "
                        "X    XX "
                        "        ")},
    {/* [ϱ] */
     SYMBOL_TAG_LATIN,
     0x3f1,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        " XXXXX  "
                        "  XXXX  ")},
    {/* [ϲ] */
     SYMBOL_TAG_LATIN,
     0x3f2,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXXX "
                        " X      "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ϳ] */
     SYMBOL_TAG_LATIN,
     0x3f3,
     SYMBOL_OUTLINE_8X8("        "
                        "     X  "
                        "        "
                        "    XX  "
                        "     X  "
                        "     X  "
                        " X   X  "
                        "  XXX   ")},
    {/* [ϴ] */
     SYMBOL_TAG_LATIN,
     0x3f4,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " X    X "
                        " XXXXXX "
                        " X    X "
                        " X    X "
                        "  XXXX  "
                        "        ")},
    {/* [ϵ] */
     SYMBOL_TAG_LATIN,
     0x3f5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "  XXXXX "
                        " XXXXX  "
                        " X      "
                        "  XXXXX "
                        "        ")},
    {/* [϶] */
     SYMBOL_TAG_LATIN,
     0x3f6,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        " XXXXX  "
                        "  XXXXX "
                        "      X "
                        " XXXXX  "
                        "        ")},
