// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

// ChipList.h
// The single master list of supported chip types.
//
// enum chipType (in RP2040Synth.ino) and chipTable[] (in redirects.ino) are
// both generated from this one list, so they can never drift out of sync
// with each other, and the number of supported chips never needs to be
// hardcoded anywhere.
//
// IMPORTANT: the position of each chip in this list is its enum value, and
// that value is what gets saved as "chip" in the RP2040's EEPROM. Re-ordering
// the list changes the meaning of settings already saved by units in the field.
// The list was re-ordered (grouped MAX, ADF, LMX, CMT) when the ADF4350,
// LMX2582, LMX2592, LMX2594 and LMX2820 were added, so units updated from an
// earlier version must have their chip type re-selected. From now on, new chip
// types should be appended at the end to keep saved settings valid.
//
// To add a new chip type: see the full instructions at the top of SynthChip.h
// (short version: write the class, instantiate it, add one line below, copy
// both files into both sketch folders, and - for the touchscreen project only -
// add a button to ConfigScreen.ino). The enum value, chipTable[] entry, and
// chip count are all generated automatically from this one list.

#ifndef CHIPLIST_H
#define CHIPLIST_H

#define CHIP_LIST                    \
  CHIP_ENTRY(MAX2870,  max2870Chip)  \
  CHIP_ENTRY(ADF4350,  adf4350Chip)  \
  CHIP_ENTRY(ADF4351,  adf4351Chip)  \
  CHIP_ENTRY(ADF5355,  adf5355Chip)  \
  CHIP_ENTRY(LMX2582,  lmx2582Chip)  \
  CHIP_ENTRY(LMX2592,  lmx2592Chip)  \
  CHIP_ENTRY(LMX2594,  lmx2594Chip)  \
  CHIP_ENTRY(LMX2595,  lmx2595Chip)  \
  CHIP_ENTRY(LMX2820,  lmx2820Chip)  \
  CHIP_ENTRY(CMT2119A, cmt2119aChip)

#endif
