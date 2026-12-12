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

/* Block and border characters
 * ---------------------------
 *
 * This is meant to be #included in the symbol definition table of
 * symbols.c. It's kept in a separate file due to its size. */

/* Begin box drawing characters */
{SYMBOL_TAG_BORDER,
 0x2500,
 SYMBOL_OUTLINE_8X8("        "
                    "        "
                    "        "
                    "        "
                    "XXXXXXXX"
                    "        "
                    "        "
                    "        ")},
    {SYMBOL_TAG_BORDER,
     0x2501,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2502,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2503,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2504,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XX XX XX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2505,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XX XX XX"
                        "XX XX XX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2506,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "        "
                        "    X   "
                        "    X   "
                        "        "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2507,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "        "
                        "   XX   "
                        "   XX   "
                        "        "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2508,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "X X X X "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2509,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "X X X X "
                        "X X X X "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x250a,
     SYMBOL_OUTLINE_8X8("    X   "
                        "        "
                        "    X   "
                        "        "
                        "    X   "
                        "        "
                        "    X   "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x250b,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "        "
                        "   XX   "
                        "        "
                        "   XX   "
                        "        "
                        "   XX   "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x250c,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "    XXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x250d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "    XXXX"
                        "    XXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x250e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "   XXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x250f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   XXXXX"
                        "   XXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2510,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXX   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2511,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXX   "
                        "XXXXX   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2512,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2513,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXX   "
                        "XXXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2514,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    XXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2515,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    XXXX"
                        "    XXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2516,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2517,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "   XXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2518,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2519,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "XXXXX   "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x251a,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x251b,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "XXXXX   "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x251c,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    XXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x251d,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    XXXX"
                        "    XXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x251e,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x251f,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "   XXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2520,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2521,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "   XXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2522,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "   XXXXX"
                        "   XXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2523,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "   XXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2524,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2525,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "XXXXX   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2526,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2527,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2528,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2529,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "XXXXX   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x252a,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "XXXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x252b,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "XXXXX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x252c,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x252d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXX   "
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x252e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "    XXXX"
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x252f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2530,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2531,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXX   "
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2532,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "   XXXXX"
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2533,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2534,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2535,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2536,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    XXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2537,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2538,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x2539,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x253a,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x253b,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x253c,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x253d,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x253e,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    XXXX"
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x253f,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2540,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2541,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2542,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2543,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2544,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2545,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXX   "
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2546,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "   XXXXX"
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2547,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER,
     0x2548,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x2549,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXX   "
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x254a,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XXXXX"
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x254b,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x254c,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXX  XXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x254d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXX  XXX"
                        "XXX  XXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x254e,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "        "
                        "        "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x254f,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "        "
                        "        "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DIAGONAL,
     0x2571,
     SYMBOL_OUTLINE_8X8("       X"
                        "      X "
                        "     X  "
                        "    X   "
                        "   X    "
                        "  X     "
                        " X      "
                        "X       ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DIAGONAL,
     0x2572,
     SYMBOL_OUTLINE_8X8("X       "
                        " X      "
                        "  X     "
                        "   X    "
                        "    X   "
                        "     X  "
                        "      X "
                        "       X")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DIAGONAL,
     0x2573,
     SYMBOL_OUTLINE_8X8("X      X"
                        " X    X "
                        "  X  X  "
                        "   XX   "
                        "   XX   "
                        "  X  X  "
                        " X    X "
                        "X      X")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2574,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXX    "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2575,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2576,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "    XXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2577,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2578,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXX    "
                        "XXXX    "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x2579,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x257a,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "    XXXX"
                        "    XXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER | SYMBOL_TAG_DOT,
     0x257b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x257c,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "    XXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x257d,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   ")},
    {SYMBOL_TAG_BORDER,
     0x257e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXX    "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BORDER,
     0x257f,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "   XX   "
                        "   XX   "
                        "   XX   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_VHALF | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT |
         SYMBOL_TAG_INVERTED,
     0x2580,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BLOCK,
     0x2581,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_OCTANT,
     0x2582,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK,
     0x2583,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_VHALF | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT,
     0x2584,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK,
     0x2585,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_OCTANT,
     0x2586,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK,
     0x2587,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {/* Full block */
     SYMBOL_TAG_BLOCK | SYMBOL_TAG_SOLID | SYMBOL_TAG_QUAD |
         SYMBOL_TAG_SEXTANT | SYMBOL_TAG_OCTANT,
     0x2588,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK,
     0x2589,
     SYMBOL_OUTLINE_8X8("XXXXXXX "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XXXXXXX "
                        "XXXXXXX ")},
    {SYMBOL_TAG_BLOCK,
     0x258a,
     SYMBOL_OUTLINE_8X8("XXXXXX  "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXX  ")},
    {SYMBOL_TAG_BLOCK,
     0x258b,
     SYMBOL_OUTLINE_8X8("XXXXX   "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXXX   ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_HHALF | SYMBOL_TAG_QUAD |
         SYMBOL_TAG_SEXTANT | SYMBOL_TAG_OCTANT,
     0x258c,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    ")},
    {SYMBOL_TAG_BLOCK,
     0x258d,
     SYMBOL_OUTLINE_8X8("XXX     "
                        "XXX     "
                        "XXX     "
                        "XXX     "
                        "XXX     "
                        "XXX     "
                        "XXX     "
                        "XXX     ")},
    {SYMBOL_TAG_BLOCK,
     0x258e,
     SYMBOL_OUTLINE_8X8("XX      "
                        "XX      "
                        "XX      "
                        "XX      "
                        "XX      "
                        "XX      "
                        "XX      "
                        "XX      ")},
    {SYMBOL_TAG_BLOCK,
     0x258f,
     SYMBOL_OUTLINE_8X8("X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_HHALF | SYMBOL_TAG_QUAD |
         SYMBOL_TAG_SEXTANT | SYMBOL_TAG_OCTANT | SYMBOL_TAG_INVERTED,
     0x2590,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX")},
    {SYMBOL_TAG_STIPPLE,
     0x2591,
     SYMBOL_OUTLINE_8X8("X   X   "
                        "  X   X "
                        "X   X   "
                        "  X   X "
                        "X   X   "
                        "  X   X "
                        "X   X   "
                        "  X   X ")},
    {SYMBOL_TAG_STIPPLE,
     0x2592,
     SYMBOL_OUTLINE_8X8("X X X X "
                        " X X X X"
                        "X X X X "
                        " X X X X"
                        "X X X X "
                        " X X X X"
                        "X X X X "
                        " X X X X")},
    {SYMBOL_TAG_STIPPLE,
     0x2593,
     SYMBOL_OUTLINE_8X8(" XXX XXX"
                        "XX XXX X"
                        " XXX XXX"
                        "XX XXX X"
                        " XXX XXX"
                        "XX XXX X"
                        " XXX XXX"
                        "XX XXX X")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_INVERTED,
     0x2594,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_INVERTED,
     0x2595,
     SYMBOL_OUTLINE_8X8("       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT,
     0x2596,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT,
     0x2597,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT,
     0x2598,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT |
         SYMBOL_TAG_INVERTED,
     0x2599,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT,
     0x259a,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT |
         SYMBOL_TAG_INVERTED,
     0x259b,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT |
         SYMBOL_TAG_INVERTED,
     0x259c,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT,
     0x259d,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT |
         SYMBOL_TAG_INVERTED,
     0x259e,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "XXXX    "
                        "XXXX    "
                        "XXXX    "
                        "XXXX    ")},
    {SYMBOL_TAG_BLOCK | SYMBOL_TAG_QUAD | SYMBOL_TAG_OCTANT |
         SYMBOL_TAG_INVERTED,
     0x259f,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "    XXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb3c,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "X       "
                        "XXX     "
                        "XXXX    ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb3d,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XX      "
                        "XXXXX   "
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb3e,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "X       "
                        "XX      "
                        "XX      "
                        "XXX     "
                        "XXXX    ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb3f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XX      "
                        "XXX     "
                        "XXXXX   "
                        "XXXXXXX "
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb40,
     SYMBOL_OUTLINE_8X8("        "
                        "X       "
                        "X       "
                        "XX      "
                        "XX      "
                        "XXX     "
                        "XXX     "
                        "XXXX    ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb41,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "   XXXXX"
                        " XXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb42,
     SYMBOL_OUTLINE_8X8("        "
                        "     XXX"
                        "  XXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},

    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb43,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "  XXXXXX"
                        " XXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb44,
     SYMBOL_OUTLINE_8X8("        "
                        "       X"
                        "      XX"
                        "    XXXX"
                        "  XXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb45,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "    XXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        " XXXXXXX"
                        " XXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb46,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "     XXX"
                        "   XXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb47,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "       X"
                        "     XXX"
                        "    XXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb48,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "      XX"
                        "   XXXXX"
                        " XXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb49,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "       X"
                        "      XX"
                        "      XX"
                        "     XXX"
                        "    XXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb4a,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "       X"
                        "     XXX"
                        "   XXXXX"
                        " XXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb4b,
     SYMBOL_OUTLINE_8X8("       X"
                        "       X"
                        "      XX"
                        "      XX"
                        "     XXX"
                        "     XXX"
                        "    XXXX"
                        "    XXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb4c,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXXXX  "
                        "XXXXXXX "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb4d,
     SYMBOL_OUTLINE_8X8("X       "
                        "XXX     "
                        "XXXXXX  "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb4e,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXXX   "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXXX "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb4f,
     SYMBOL_OUTLINE_8X8("X       "
                        "XX      "
                        "XXXX    "
                        "XXXXXX  "
                        "XXXXXXX "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb50,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXX    "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXXXX "
                        "XXXXXXX ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb51,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXX     "
                        "XXXXX   "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb52,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        " XXXXXXX"
                        "   XXXXX"
                        "    XXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb53,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "  XXXXXX"
                        "     XXX"
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb54,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        " XXXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "   XXXXX"
                        "   XXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb55,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        " XXXXXXX"
                        "  XXXXXX"
                        "    XXXX"
                        "     XXX"
                        "       X")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb56,
     SYMBOL_OUTLINE_8X8(" XXXXXXX"
                        " XXXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "    XXXX"
                        "    XXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb57,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXX     "
                        "X       "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb58,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXX   "
                        "XXX     "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb59,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXX     "
                        "XXX     "
                        "X       "
                        "X       "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb5a,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXX "
                        "XXXXX   "
                        "XXX     "
                        "XX      "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb5b,
     SYMBOL_OUTLINE_8X8("XXXX    "
                        "XXXX    "
                        "XXX     "
                        "XXX     "
                        "XX      "
                        "X       "
                        "X       "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb5c,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXX   "
                        "XXX     "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb5d,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXX "
                        "XXXXXX  "
                        "XXXX    ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb5e,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXX  "
                        "XXX     "
                        "X       ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb5f,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXX "
                        "XXXXXXX "
                        "XXXXXX  "
                        "XXXXX   "
                        "XXXX    ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb60,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXX "
                        "XXXXXX  "
                        "XXXX    "
                        "XXX     "
                        "X       ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb61,
     SYMBOL_OUTLINE_8X8("XXXXXXX "
                        "XXXXXXX "
                        "XXXXXX  "
                        "XXXXXX  "
                        "XXXXX   "
                        "XXXXX   "
                        "XXXX    "
                        "XXXX    ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb62,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "      XX"
                        "       X"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb63,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "   XXXXX"
                        "      XX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb64,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "     XXX"
                        "      XX"
                        "      XX"
                        "       X"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb65,
     SYMBOL_OUTLINE_8X8(" XXXXXXX"
                        "  XXXXXX"
                        "    XXXX"
                        "     XXX"
                        "       X"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb66,
     SYMBOL_OUTLINE_8X8("    XXXX"
                        "    XXXX"
                        "     XXX"
                        "     XXX"
                        "      XX"
                        "      XX"
                        "       X"
                        "       X")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb67,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "   XXXXX"
                        "     XXX"
                        "        "
                        "        "
                        "        ")},

    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb68,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        " XXXXXXX"
                        "  XXXXXX"
                        "   XXXXX"
                        "    XXXX"
                        "   XXXXX"
                        "  XXXXXX"
                        " XXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb69,
     SYMBOL_OUTLINE_8X8("        "
                        "X      X"
                        "XX    XX"
                        "XXX  XXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb6a,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXX "
                        "XXXXXX  "
                        "XXXXX   "
                        "XXXX    "
                        "XXXXX   "
                        "XXXXXX  "
                        "XXXXXXX ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb6b,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXX  XXX"
                        "XX    XX"
                        "X      X"
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb6c,
     SYMBOL_OUTLINE_8X8("        "
                        "X       "
                        "XX      "
                        "XXX     "
                        "XXXX    "
                        "XXX     "
                        "XX      "
                        "X       ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb6d,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        " XXXXXX "
                        "  XXXX  "
                        "   XX   "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb6e,
     SYMBOL_OUTLINE_8X8("        "
                        "       X"
                        "      XX"
                        "     XXX"
                        "    XXXX"
                        "     XXX"
                        "      XX"
                        "       X")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb6f,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "   XX   "
                        "  XXXX  "
                        " XXXXXX "
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb7c,
     SYMBOL_OUTLINE_8X8("X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb7d,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       "
                        "X       ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb7e,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X")},
    {SYMBOL_TAG_LEGACY,
     0x1fb7f,
     SYMBOL_OUTLINE_8X8("       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "       X"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb70,
     SYMBOL_OUTLINE_8X8(" X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      "
                        " X      ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb71,
     SYMBOL_OUTLINE_8X8("  X     "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  X     "
                        "  X     ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb72,
     SYMBOL_OUTLINE_8X8("   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    "
                        "   X    ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb73,
     SYMBOL_OUTLINE_8X8("    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   "
                        "    X   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb74,
     SYMBOL_OUTLINE_8X8("     X  "
                        "     X  "
                        "     X  "
                        "     X  "
                        "     X  "
                        "     X  "
                        "     X  "
                        "     X  ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb75,
     SYMBOL_OUTLINE_8X8("      X "
                        "      X "
                        "      X "
                        "      X "
                        "      X "
                        "      X "
                        "      X "
                        "      X ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb76,
     SYMBOL_OUTLINE_8X8("        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb77,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb78,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb79,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb7a,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb7b,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX"
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb80,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb81,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "        "
                        "XXXXXXXX"
                        "        "
                        "XXXXXXXX"
                        "        "
                        "        "
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_OCTANT | SYMBOL_TAG_INVERTED,
     0x1fb82,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb83,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb84,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_OCTANT | SYMBOL_TAG_INVERTED,
     0x1fb85,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb86,
     SYMBOL_OUTLINE_8X8("XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb87,
     SYMBOL_OUTLINE_8X8("      XX"
                        "      XX"
                        "      XX"
                        "      XX"
                        "      XX"
                        "      XX"
                        "      XX"
                        "      XX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb88,
     SYMBOL_OUTLINE_8X8("     XXX"
                        "     XXX"
                        "     XXX"
                        "     XXX"
                        "     XXX"
                        "     XXX"
                        "     XXX"
                        "     XXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb89,
     SYMBOL_OUTLINE_8X8("   XXXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "   XXXXX"
                        "   XXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb8a,
     SYMBOL_OUTLINE_8X8("  XXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "  XXXXXX"
                        "  XXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_INVERTED,
     0x1fb8b,
     SYMBOL_OUTLINE_8X8(" XXXXXXX"
                        " XXXXXXX"
                        " XXXXXXX"
                        " XXXXXXX"
                        " XXXXXXX"
                        " XXXXXXX"
                        " XXXXXXX"
                        " XXXXXXX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb95,
     SYMBOL_OUTLINE_8X8("XX  XX  "
                        "XX  XX  "
                        "  XX  XX"
                        "  XX  XX"
                        "XX  XX  "
                        "XX  XX  "
                        "  XX  XX"
                        "  XX  XX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb96,
     SYMBOL_OUTLINE_8X8("  XX  XX"
                        "  XX  XX"
                        "XX  XX  "
                        "XX  XX  "
                        "  XX  XX"
                        "  XX  XX"
                        "XX  XX  "
                        "XX  XX  ")},
    {SYMBOL_TAG_LEGACY,
     0x1fb97,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX"
                        "        "
                        "        "
                        "XXXXXXXX"
                        "XXXXXXXX")},
    {SYMBOL_TAG_LEGACY,
     0x1fb98,
     SYMBOL_OUTLINE_8X8("X  X  X "
                        " X  X  X"
                        "  X  X  "
                        "X  X  X "
                        " X  X  X"
                        "  X  X  "
                        "X  X  X "
                        " X  X  X")},
    {SYMBOL_TAG_LEGACY,
     0x1fb99,
     SYMBOL_OUTLINE_8X8(" X  X  X"
                        "X  X  X "
                        "  X  X  "
                        " X  X  X"
                        "X  X  X "
                        "  X  X  "
                        " X  X  X"
                        "X  X  X ")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb9a,
     SYMBOL_OUTLINE_8X8("XXXXXXX "
                        " XXXXX  "
                        "  XXX   "
                        "   X    "
                        "    X   "
                        "   XXX  "
                        "  XXXXX "
                        " XXXXXXX")},
    {SYMBOL_TAG_LEGACY | SYMBOL_TAG_WEDGE,
     0x1fb9b,
     SYMBOL_OUTLINE_8X8("       X"
                        "X     XX"
                        "XX   XXX"
                        "XXX XXXX"
                        "XXXX XXX"
                        "XXX   XX"
                        "XX     X"
                        "X       ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba0,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  X     "
                        " X      "
                        "X       "
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba1,
     SYMBOL_OUTLINE_8X8("    X   "
                        "     X  "
                        "      X "
                        "       X"
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba2,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "X       "
                        " X      "
                        "  X     "
                        "   X    ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba3,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "       X"
                        "      X "
                        "     X  "
                        "    X   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba4,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  X     "
                        " X      "
                        "X       "
                        "X       "
                        " X      "
                        "  X     "
                        "   X    ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba5,
     SYMBOL_OUTLINE_8X8("    X   "
                        "     X  "
                        "      X "
                        "       X"
                        "       X"
                        "      X "
                        "     X  "
                        "    X   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba6,
     SYMBOL_OUTLINE_8X8("        "
                        "        "
                        "        "
                        "        "
                        "X      X"
                        " X    X "
                        "  X  X  "
                        "   XX   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba7,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        " X    X "
                        "X      X"
                        "        "
                        "        "
                        "        "
                        "        ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba8,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  X     "
                        " X      "
                        "X       "
                        "       X"
                        "      X "
                        "     X  "
                        "    X   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fba9,
     SYMBOL_OUTLINE_8X8("    X   "
                        "     X  "
                        "      X "
                        "       X"
                        "X       "
                        " X      "
                        "  X     "
                        "   X    ")},
    {SYMBOL_TAG_LEGACY,
     0x1fbaa,
     SYMBOL_OUTLINE_8X8("    X   "
                        "     X  "
                        "      X "
                        "       X"
                        "X      X"
                        " X    X "
                        "  X  X  "
                        "   XX   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fbab,
     SYMBOL_OUTLINE_8X8("   X    "
                        "  X     "
                        " X      "
                        "X       "
                        "X      X"
                        " X    X "
                        "  X  X  "
                        "   XX   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fbac,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        " X    X "
                        "X      X"
                        "       X"
                        "      X "
                        "     X  "
                        "    X   ")},
    {SYMBOL_TAG_LEGACY,
     0x1fbad,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        " X    X "
                        "X      X"
                        "X       "
                        " X      "
                        "  X     "
                        "   X    ")},
    {SYMBOL_TAG_LEGACY,
     0x1fbae,
     SYMBOL_OUTLINE_8X8("   XX   "
                        "  X  X  "
                        " X    X "
                        "X      X"
                        "X      X"
                        " X    X "
                        "  X  X  "
                        "   XX   ")},
