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

/* Miscellaneous single-cell symbols
 * ---------------------------------
 *
 * This is meant to be #included in the symbol definition table of
 * symbols.c. It's kept in a separate file due to its size. */

{/* Leftwards arrow */
 SYMBOL_TAG_TECHNICAL,
 0x2190,
 SYMBOL_OUTLINE_8X8("        "
                    "   X    "
                    "  XX    "
                    " XXXXXX "
                    "  XX    "
                    "   X    "
                    "        "
                    "        ")},
    {/* Upwards arrow */
     SYMBOL_TAG_TECHNICAL,
     0x2191,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "  XXX   "
                        " XXXXX  "
                        "   X    "
                        "   X    "
                        "   X    "
                        "        ")},
    {/* Rightwards arrow */
     SYMBOL_TAG_TECHNICAL,
     0x2192,
     SYMBOL_OUTLINE_8X8("        "
                        "    X   "
                        "    XX  "
                        " XXXXXX "
                        "    XX  "
                        "    X   "
                        "        "
                        "        ")},
    {/* Downwards arrow */
     SYMBOL_TAG_TECHNICAL,
     0x2193,
     SYMBOL_OUTLINE_8X8("        "
                        "   X    "
                        "   X    "
                        "   X    "
                        " XXXXX  "
                        "  XXX   "
                        "   X    "
                        "        ")},
    {/* Horizontal Scan Line 1 */
     SYMBOL_TAG_TECHNICAL,
     0x23ba,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* Horizontal Scan Line 3 */
     SYMBOL_TAG_TECHNICAL,
     0x23bb,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        ")},
    {/* Horizontal Scan Line 7 */
     SYMBOL_TAG_TECHNICAL,
     0x23bc,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {/* Horizontal Scan Line 9 */
     SYMBOL_TAG_TECHNICAL,
     0x23bd,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        ")},
    /* Begin dot characters */
    {SYMBOL_TAG_DOT,
     0x25ae, /* Black vertical rectangle */
     SYMBOL_OUTLINE_8X8("        "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        "        ")},
    {SYMBOL_TAG_DOT,
     0x25a0, /* Black square */
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        "        "
                        "        ")},
    {/* Has an emoji variant that may show up unbidden */
     SYMBOL_TAG_DOT | SYMBOL_TAG_AMBIGUOUS,
     0x25aa, /* Black small square */
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXXX  "
                        "  XXXX  "
                        "  XXXX  "
                        "  XXXX  "
                        "        "
                        "        ")},
    {/* Black up-pointing triangle */
     SYMBOL_TAG_GEOMETRIC,
     0x25b2,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  XXXX  "
                        " XXXXXX "
                        " XXXXXX "
                        "XXXXXXXX"
                        "        "
                        "        ")},
    {/* Black right-pointing triangle */
     /* Has an emoji variant that may show up unbidden */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25b6,
     SYMBOL_OUTLINE_8X8(" X      "
                        " XXX    "
                        " XXXX   "
                        " XXXXXX "
                        " XXXX   "
                        " XXX    "
                        " X      "
                        "        ")},
    {/* Black down-pointing triangle */
     SYMBOL_TAG_GEOMETRIC,
     0x25bc,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXXX"
                        " XXXXXX "
                        " XXXXXX "
                        "  XXXX  "
                        "   XX   "
                        "        "
                        "        ")},
    {/* Black left-pointing triangle */
     /* Has an emoji variant that may show up unbidden */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25c0,
     SYMBOL_OUTLINE_8X8("      X "
                        "    XXX "
                        "   XXXX "
                        " XXXXXX "
                        "   XXXX "
                        "    XXX "
                        "      X "
                        "        ")},
    {/* Black diamond */
     /* Depending on font, may exceed cell boundaries on VTE */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25c6,
     SYMBOL_OUTLINE_8X8("        "
                        "   XX   "
                        "  XXXX  "
                        " XXXXXX "
                        "  XXXX  "
                        "   XX   "
                        "        "
                        "        ")},
    {/* Black Circle */
     SYMBOL_TAG_GEOMETRIC,
     0x25cf,
     SYMBOL_OUTLINE_8X8("        "
                        "  XXXX  "
                        " XXXXXX "
                        " XXXXXX "
                        " XXXXXX "
                        "  XXXX  "
                        "        "
                        "        ")},
    {/* Black Lower Right Triangle */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25e2,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "     XX "
                        "    XXX "
                        "   XXXX "
                        " XXXXXX "
                        "        "
                        "        ")},
    {/* Black Lower Left Triangle */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25e3,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XX     "
                        " XXX    "
                        " XXXX   "
                        " XXXXXX "
                        "        "
                        "        ")},
    {/* Black Upper Left Triangle */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25e4,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXXXX "
                        " XXXX   "
                        " XXX    "
                        " XX     "
                        "        "
                        "        ")},
    {/* Black Upper Right Triangle */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25e5,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        " XXXXXX "
                        "   XXXX "
                        "    XXX "
                        "     XX "
                        "        "
                        "        ")},
    {/* Black Medium Square */
     /* Has en emoji variant that may show up unbidden. See:
      * https://github.com/hpjansson/chafa/issues/52 */
     SYMBOL_TAG_GEOMETRIC | SYMBOL_TAG_AMBIGUOUS,
     0x25fc,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "  XXXX  "
                        "  XXXX  "
                        "  XXXX  "
                        "  XXXX  "
                        "        "
                        "        ")},
    {SYMBOL_TAG_DOT,
     0x00b7, /* Middle dot */
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   XX   "
                        "   XX   "
                        "        "
                        "        "
                        "        ")},
