// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

//Chip specific functions for LMX2820 device
//
//Limits are taken from the TI LMX2820 datasheet SNAS783C (June 2020, revised February 2021).
//Register bit positions and fixed bit values are taken from the TI LMX2820 Register Map SNAU251A
//(September 2020, revised December 2020). The datasheet does not include the register map.
//
//Key datasheet limits used here:
//  Reference input (OSCin)          5 - 1400 MHz (doubler bypassed)          (6.5 Electrical Characteristics)
//                                   (the program accepts 4 - 1401 MHz so that a reference oscillator that is slightly
//                                   low or high in frequency can still be used - same margin as the LMX2595)
//  OSCin doubler                    OSCin 5 - 250 MHz, output up to 500 MHz  (6.5, 7.3.2.1)
//  Pre-R divider                    1 - 4095                                  (Table 7-1)
//  Multiplier                       MULT = 3 - 7, input 30 - 70 MHz, output 180 - 250 MHz   (6.5, Table 7-1)
//                                   Must not be used together with the OSCin doubler        (7.3.2.3)
//  Post-R divider                   1 - 255. Input max 500 MHz for PLL_R = 2, 250 MHz for PLL_R > 2  (7.3.2.4)
//  PFD                              5 - 300 MHz with 1st or 2nd order MASH, 5 - 225 MHz with 3rd order MASH
//                                   5 - 400 MHz integer mode is not used because this program relies on
//                                   fractional-N for FSK and JT modes.                     (6.5)
//  N divider                        PLL_N 12 - 32767, minimum depends on VCO core and MASH order (Table 7-2)
//  VCO                              5650 - 11300 MHz                          (6.5)
//  Output frequency                 45 - 22600 MHz                            (6.5)
//                                   below 5650 MHz uses the channel divider (2,4,8,16,32,64,128)
//                                   5650 - 11300 MHz is the VCO direct, 11300 - 22600 MHz uses the VCO doubler (Table 7-1)
//  Fvco = Fpd x (PLL_N + PLL_NUM / PLL_DEN)                                   (7.3.7)
//
//Register storage note:
//  The LMX2820 has writable registers R0 - R112 but chanData[].reg[] only has room for 80 registers,
//  and the EEPROM cannot hold a larger array for all channels. Registers R81 - R112 contain only fixed
//  "program this value" bits, so they are regenerated from fixedBits[] every time update() is called.
//  R80 contains one user field (OUTB_PWR), so the complete R80 word is stored in slot 71.
//  R71 - R76 are read back only registers that are never written, so slot 71 is otherwise unused.
//  Slots 0 - 70 and 77 - 79 hold registers R0 - R70 and R77 - R79 as normal.
//
//Double buffering (DBLBUF_PLL_EN = 1, the default) is used. New PLL_N, PLL_NUM, PLL_DEN, MULT, PLL_R,
//PLL_R_PRE and MASH_ORDER values only take effect when R0 is written. The FSK and JT functions therefore
//finish by writing R0 (without FCAL_EN) so that all the new values change at the same moment.

#define LMX2820CEPin 3         //GPO 3 Connect to LMX2820  CE Pin
#define LMX2820MUXPin 4         //GPO 4 Connect to LMX2820  MUXout Pin
#define LMX2820CSBPin 5         //GPO 5 Connect to LMX2820  CS# Pin
#define LMX2820SCKPin 6         //GPO 6 Connect to LMX2820  SCK Pin
#define LMX2820SDIPin 7         //GPO 7 Connect to LMX2820  SDI Pin

#include "SynthChip.h"

class LMX2820Chip : public SynthChip
{
public:

LMX2820Chip() { name = "LMX2820"; }

//LMX2820 Register Parameters.

//Reg 0
bool LMX2820_INSTCAL_SKIP_ACAL;
byte LMX2820_FCAL_HPFD_ADJ;
byte LMX2820_FCAL_LPFD_ADJ;
bool LMX2820_DBLR_CAL_EN;
bool LMX2820_FCAL_EN;
bool LMX2820_RESET;
bool LMX2820_POWERDOWN;
//Reg 1
bool LMX2820_PHASE_SYNC_EN;
bool LMX2820_LD_VTUNE_EN;
bool LMX2820_INSTCAL_DBLR_EN;
bool LMX2820_INSTCAL_EN;
//Reg 2
byte LMX2820_CAL_CLK_DIV;
unsigned int LMX2820_INSTCAL_DLY;
bool LMX2820_QUICK_RECAL_EN;
//Reg 6
byte LMX2820_ACAL_CMP_DLY;
//Reg 10
bool LMX2820_PFD_DLY_MANUAL;
bool LMX2820_VCO_DACISET_FORCE;
bool LMX2820_VCO_CAPCTRL_FORCE;
//Reg 11
bool LMX2820_OSC_2X;
//Reg 12
byte LMX2820_MULT;
//Reg 13
byte LMX2820_PLL_R;
//Reg 14
unsigned int LMX2820_PLL_R_PRE;
//Reg 15
bool LMX2820_PFD_POL;
byte LMX2820_PFD_SINGLE;
//Reg 16
byte LMX2820_CPG;
//Reg 17
bool LMX2820_LD_TYPE;
//Reg 18
unsigned int LMX2820_LD_DLY;
//Reg 19
byte LMX2820_TEMPSENSE_EN;
//Reg 20
unsigned int LMX2820_VCO_DACISET;
//Reg 22
byte LMX2820_VCO_SEL;
byte LMX2820_VCO_CAPCTRL;
//Reg 23
bool LMX2820_VCO_SEL_FORCE;
//Reg 32
byte LMX2820_CHDIVB;
byte LMX2820_CHDIVA;
//Reg 34
bool LMX2820_LOOPBACK_EN;
bool LMX2820_EXTVCO_DIV;
bool LMX2820_EXTVCO_EN;
//Reg 35
bool LMX2820_MASH_RESET_N;
byte LMX2820_MASH_ORDER;
bool LMX2820_MASHSEED_EN;
//Reg 36
unsigned int LMX2820_PLL_N;          //15 bits
//Reg 37
byte LMX2820_PFD_DLY;
//Reg 38
unsigned int LMX2820_PLL_DENH;        //High 16 bits
//Reg 39
unsigned int LMX2820_PLL_DENL;        //Low 16 bits
//combined 32 bit variable for conveniance
uint32_t LMX2820_PLL_DEN;
//Reg 40
unsigned int LMX2820_MASH_SEEDH;        //High 16 bits
//Reg 41
unsigned int LMX2820_MASH_SEEDL;        //Low 16 bits
//combined 32 bit variable for conveniance
uint32_t LMX2820_MASH_SEED;
//Reg 42
unsigned int LMX2820_PLL_NUMH;        //High 16 bits
//Reg 43
unsigned int LMX2820_PLL_NUML;        //Low 16 bits
//combined 32 bit variable for conveniance
uint32_t LMX2820_PLL_NUM;
//Reg 44
unsigned int LMX2820_INSTCAL_PLL_NUMH;        //High 16 bits
//Reg 45
unsigned int LMX2820_INSTCAL_PLL_NUML;        //Low 16 bits
//combined 32 bit variable for conveniance
uint32_t LMX2820_INSTCAL_PLL_NUM;
//Reg 56
byte LMX2820_EXTPFD_DIV;
//Reg 57
bool LMX2820_PFD_SEL;
//Reg 62
unsigned int LMX2820_MASH_RST_COUNTH;        //High 16 bits
//Reg 63
unsigned int LMX2820_MASH_RST_COUNTL;        //Low 16 bits
//combined 32 bit variable for conveniance
uint32_t LMX2820_MASH_RST_COUNT;
//Reg 64
byte LMX2820_SYSREF_INP_FMT;
byte LMX2820_SYSREF_DIV_PRE;
bool LMX2820_SYSREF_REPEAT_NS;
bool LMX2820_SYSREF_PULSE;
bool LMX2820_SYSREF_EN;
bool LMX2820_SYSREF_REPEAT;
//Reg 65
unsigned int LMX2820_SYSREF_DIV;
//Reg 66
byte LMX2820_JESD_DAC2_CTRL;
byte LMX2820_JESD_DAC1_CTRL;
//Reg 67
byte LMX2820_SYSREF_PULSE_CNT;
byte LMX2820_JESD_DAC4_CTRL;
byte LMX2820_JESD_DAC3_CTRL;
//Reg 68
bool LMX2820_INPIN_IGNORE;
bool LMX2820_PSYNC_INP_FMT;
//Reg 69
bool LMX2820_SROUT_PD;
//Reg 70
bool LMX2820_DBLBUF_OUTMUX_EN;
bool LMX2820_DBLBUF_OUTBUF_EN;
bool LMX2820_DBLBUF_CHDIV_EN;
bool LMX2820_DBLBUF_PLL_EN;
//Reg 77
bool LMX2820_PINMUTE_POL;
//Reg 78
bool LMX2820_OUTA_PD;
byte LMX2820_OUTA_MUX;
//Reg 79
bool LMX2820_OUTB_PD;
byte LMX2820_OUTB_MUX;
byte LMX2820_OUTA_PWR;
//Reg 80 (stored in slot 71)
byte LMX2820_OUTB_PWR;

//Readback registers R71 - R76 and R113 - R122 are not used.

static const uint8_t highestReg = 112;         //highest writable register
static const uint8_t r80Slot = 71;             //chanData slot used to store R80 (see note at top of file)

//Fixed ("Program 0xNN to this field") bits for every writable register, with all user fields set to 0.
//From SNAU251A. Where the "Program" instruction and the listed reset value disagree, the "Program" value is used:
//  R5  Program 0x0032 (reset 0x3832)        R7  Program 0x0000 (reset 0x00C8)
//  R11 bits 3:0 Program 0x2 (reset 0x3)      R16 bits 15:5 Program 0xB8 (reset 0x138)
//  R17 bits 15:7 Program 0x2B (reset 0x28)   R77 bits 15:9 Program 0x3 (reset 0x2B), bits 7:0 Program 0x08 (reset 0xCC)
const uint16_t fixedBits[highestReg + 1] = {
  0x4020, 0x5780, 0x8000, 0x0041, 0x4204, 0x0032, 0x0043, 0x0000,   //R0 - R7
  0xC802, 0x0005, 0x0000, 0x0602, 0x0008, 0x0018, 0x3000, 0x2001,   //R8 - R15
  0x1700, 0x1580, 0x0000, 0x2120, 0x2600, 0x1C64, 0x0200, 0x1102,   //R16 - R23
  0x0E34, 0x0624, 0x0DB0, 0x8001, 0x0639, 0x318C, 0xB18C, 0x0401,   //R24 - R31
  0x1001, 0x0000, 0x0000, 0x2000, 0x0000, 0x0100, 0x0000, 0x0000,   //R32 - R39
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0300, 0x0300,   //R40 - R47
  0x4180, 0x0000, 0x0080, 0x203F, 0x0000, 0x0000, 0x0000, 0x0002,   //R48 - R55
  0x0000, 0x0000, 0x0000, 0x1388, 0x01F4, 0x03E8, 0x0000, 0x0000,   //R56 - R63
  0x4000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0001, 0x000E, 0x0000,   //R64 - R71 (R71 read only)
  0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0608, 0x0000, 0x0000,   //R72 - R79 (R72 - R76 read only)
  0x0000, 0x0000, 0x0000, 0x0F00, 0x0040, 0x0000, 0x0040, 0xFF00,   //R80 - R87
  0x03FF, 0x0000, 0x0000, 0x0000, 0x0000, 0x1000, 0x0000, 0x0000,   //R88 - R95
  0x17F8, 0x0000, 0x1C80, 0x19B9, 0x0533, 0x03E8, 0x0028, 0x0014,   //R96 - R103
  0x0014, 0x000A, 0x0000, 0x0000, 0x0000, 0x0000, 0x001F, 0x0000,   //R104 - R111
  0xFFFF                                                             //R112
};

//Minimum N divider for the internal VCO (datasheet Table 7-2). One row per VCO core, columns are MASH_ORDER 0 - 3.
static const uint8_t numberOfCores = 7;
const uint16_t coreMaxVco[numberOfCores] = {6350, 7300, 8100, 9000, 9800, 10600, 11300};
const uint8_t  coreMinN[numberOfCores][4] = {
  {12, 18, 19, 24},     //VCO1 5650 - 6350 MHz
  {14, 21, 22, 26},     //VCO2 6350 - 7300 MHz
  {16, 23, 24, 26},     //VCO3 7300 - 8100 MHz
  {16, 26, 27, 29},     //VCO4 8100 - 9000 MHz
  {18, 28, 29, 31},     //VCO5 9000 - 9800 MHz
  {18, 30, 31, 33},     //VCO6 9800 - 10600 MHz
  {20, 33, 34, 36}      //VCO7 10600 - 11300 MHz
};


void setDefault(void) override
{
//Register map default values unless noted.
//The frequency related values give an output of 435.000 MHz with a 100 MHz reference oscillator:
//PFD = 100 MHz, VCO = 100 x (69 + 3/5) = 6960 MHz, channel divider /16, output = 435 MHz.
//Reg 0
LMX2820_INSTCAL_SKIP_ACAL = 1;        //register map recommends 1 when instant calibration is not used (reset value is 0)
LMX2820_FCAL_HPFD_ADJ = 0;
LMX2820_FCAL_LPFD_ADJ = 0;
LMX2820_DBLR_CAL_EN = 1;
LMX2820_FCAL_EN = 0;                  //FCAL_EN is set by update() after all registers are written
LMX2820_RESET = 0;
LMX2820_POWERDOWN = 0;
//Reg 1
LMX2820_PHASE_SYNC_EN = 0;
LMX2820_LD_VTUNE_EN = 1;
LMX2820_INSTCAL_DBLR_EN = 0;
LMX2820_INSTCAL_EN = 0;
//Reg 2
LMX2820_CAL_CLK_DIV = 0;              //calibration clock must be 200 MHz or less. Recalculated from the reference by setCalClkDiv()
LMX2820_INSTCAL_DLY = 500;
LMX2820_QUICK_RECAL_EN = 0;
//Reg 6
LMX2820_ACAL_CMP_DLY = 10;
//Reg 10
LMX2820_PFD_DLY_MANUAL = 0;
LMX2820_VCO_DACISET_FORCE = 0;
LMX2820_VCO_CAPCTRL_FORCE = 0;
//Reg 11
LMX2820_OSC_2X = 0;
//Reg 12
LMX2820_MULT = 1;
//Reg 13
LMX2820_PLL_R = 1;
//Reg 14
LMX2820_PLL_R_PRE = 1;
//Reg 15
LMX2820_PFD_POL = 0;                  //internal VCO requires negative Vtune
LMX2820_PFD_SINGLE = 0;
//Reg 16
LMX2820_CPG = 14;                     //14 mA
//Reg 17
LMX2820_LD_TYPE = 1;
//Reg 18
LMX2820_LD_DLY = 1000;
//Reg 19
LMX2820_TEMPSENSE_EN = 0;
//Reg 20
LMX2820_VCO_DACISET = 300;
//Reg 22
LMX2820_VCO_SEL = 7;
LMX2820_VCO_CAPCTRL = 191;
//Reg 23
LMX2820_VCO_SEL_FORCE = 0;
//Reg 32
LMX2820_CHDIVB = 0;
LMX2820_CHDIVA = 3;                   //divide by 16
//Reg 34
LMX2820_LOOPBACK_EN = 0;
LMX2820_EXTVCO_DIV = 1;
LMX2820_EXTVCO_EN = 0;
//Reg 35
LMX2820_MASH_RESET_N = 1;
LMX2820_MASH_ORDER = 2;
LMX2820_MASHSEED_EN = 0;
//Reg 36
LMX2820_PLL_N = 69;
//Reg 37
LMX2820_PFD_DLY = 2;
//Reg 38
LMX2820_PLL_DENH = 0;        //High 16 bits
//Reg 39
LMX2820_PLL_DENL = 5;        //Low 16 bits
//combined 32 bit variable for conveniance
LMX2820_PLL_DEN = 5;
//Reg 40
LMX2820_MASH_SEEDH = 0;        //High 16 bits
//Reg 41
LMX2820_MASH_SEEDL = 0;        //Low 16 bits
//combined 32 bit variable for conveniance
LMX2820_MASH_SEED = 0;
//Reg 42
LMX2820_PLL_NUMH = 0;        //High 16 bits
//Reg 43
LMX2820_PLL_NUML = 3;        //Low 16 bits
//combined 32 bit variable for conveniance
LMX2820_PLL_NUM = 3;
//Reg 44
LMX2820_INSTCAL_PLL_NUMH = 0;
//Reg 45
LMX2820_INSTCAL_PLL_NUML = 0;
//combined 32 bit variable for conveniance
LMX2820_INSTCAL_PLL_NUM = 0;
//Reg 56
LMX2820_EXTPFD_DIV = 1;
//Reg 57
LMX2820_PFD_SEL = 1;                  //PFDIN input disabled
//Reg 62
LMX2820_MASH_RST_COUNTH = 0;
//Reg 63
LMX2820_MASH_RST_COUNTL = 50000;
//combined 32 bit variable for conveniance
LMX2820_MASH_RST_COUNT = 50000;
//Reg 64
LMX2820_SYSREF_INP_FMT = 0;
LMX2820_SYSREF_DIV_PRE = 4;
LMX2820_SYSREF_REPEAT_NS = 0;
LMX2820_SYSREF_PULSE = 0;
LMX2820_SYSREF_EN = 0;
LMX2820_SYSREF_REPEAT = 0;
//Reg 65
LMX2820_SYSREF_DIV = 1;
//Reg 66
LMX2820_JESD_DAC2_CTRL = 0;
LMX2820_JESD_DAC1_CTRL = 63;
//Reg 67
LMX2820_SYSREF_PULSE_CNT = 0;
LMX2820_JESD_DAC4_CTRL = 0;
LMX2820_JESD_DAC3_CTRL = 0;
//Reg 68
LMX2820_INPIN_IGNORE = 1;             //register map says keep this at 1 unless phase sync is required (reset value is 0)
LMX2820_PSYNC_INP_FMT = 0;
//Reg 69
LMX2820_SROUT_PD = 1;
//Reg 70
LMX2820_DBLBUF_OUTMUX_EN = 0;
LMX2820_DBLBUF_OUTBUF_EN = 0;
LMX2820_DBLBUF_CHDIV_EN = 0;
LMX2820_DBLBUF_PLL_EN = 1;
//Reg 77
LMX2820_PINMUTE_POL = 0;
//Reg 78
LMX2820_OUTA_PD = 0;
LMX2820_OUTA_MUX = 0;                 //channel divider to output A
//Reg 79
LMX2820_OUTB_PD = 1;
LMX2820_OUTB_MUX = 1;
LMX2820_OUTA_PWR = 7;
//Reg 80
LMX2820_OUTB_PWR = 7;

  //See the note in MAX2870.ino setDefault() - setFrequency(0) here would
  //hang any non-interactive caller waiting for serial input.

  encodeRegs();
  update();
}

//--- Validators for parameters that only accept specific values (register map field descriptions) ---
static bool okMult(long v)     { return (v == 1) || ((v >= 3) && (v <= 7)); }       //1 = bypass, 3-7 = multiplier
static bool okPfdSingle(long v){ return (v == 0) || (v == 3); }                     //0 = normal, 3 = single PFD
static bool okCpg(long v)      { return (v == 0) || (v == 1) || ((v >= 4) && (v <= 9)) || ((v >= 12) && (v <= 15)); }
static bool okTempSense(long v){ return (v == 0) || (v == 3); }
static bool okVcoSel(long v)   { return (v >= 1) && (v <= 7); }
static bool okChdiv(long v)    { return (v >= 0) && (v <= 6); }                     //0 = /2 ... 6 = /128
static bool okOutMux(long v)   { return (v >= 0) && (v <= 2); }                     //0 = divider, 1 = VCO, 2 = VCO doubler
static bool okSrDivPre(long v) { return (v == 1) || (v == 2) || (v == 4); }
static bool okPfdDly(long v)   { return (v >= 1) && (v <= 63); }
static bool okExtPfdDiv(long v){ return (v >= 1) && (v <= 63); }
static bool okCalClk(long v)   { return (v >= 0) && (v <= 3); }

//Same behaviour as paramByte() in Menu.ino, but only accepts values for which valid() returns true.
bool paramByteValid(String param , String name , byte* var , String value , bool (*valid)(long) , const char* allowed)
{
  bool ret = false;
  if((param == name) | (param == "*"))
    {
      if(value.length() > 0)
        {
          if(valid(value.toInt()))
            {
              *var = value.toInt();
            }
          else
            {
              Serial.print("Invalid value. Allowed values are ");
              Serial.println(allowed);
            }
        }
      Serial.print(name);
      Serial.print(" = ");
      Serial.println(*var);
      if (param != "*") ret = true;
    }
  return ret;
}

void setParameters(void) override
{
  String resp;
  String param;
  String value;
  bool done = false;
  int equals;
  while(!done)
  {
    Serial.print("\nEnter Parameter or ? for help--> ");
    resp = inputString(true);
    if (resp.length() == 0) done = true;
    if(resp.indexOf("?") != -1)
      {
        Serial.println();
        Serial.println("Enter 'Name' to view current Parameter value.");
        Serial.println("Enter 'Name = Value' to set Parameter value.");
        Serial.println("Enter '*' to view all Parameter values.");
        Serial.println("Enter blank line to exit");
        Serial.println("Valid Parameter Names (See LMX2820 Register Map SNAU251 for details) are:-");
        Serial.println("Reg 0 = INSTCAL_SKIP_ACAL FCAL_HPFD_ADJ FCAL_LPFD_ADJ DBLR_CAL_EN FCAL_EN RESET POWERDOWN");
        Serial.println("Reg 1 = PHASE_SYNC_EN LD_VTUNE_EN INSTCAL_DBLR_EN INSTCAL_EN");
        Serial.println("Reg 2 = CAL_CLK_DIV INSTCAL_DLY QUICK_RECAL_EN");
        Serial.println("Reg 6 = ACAL_CMP_DLY");
        Serial.println("Reg 10 = PFD_DLY_MANUAL VCO_DACISET_FORCE VCO_CAPCTRL_FORCE");
        Serial.println("Reg 11 = OSC_2X");
        Serial.println("Reg 12 = MULT (1 = bypass, 3 to 7)");
        Serial.println("Reg 13 = PLL_R");
        Serial.println("Reg 14 = PLL_R_PRE");
        Serial.println("Reg 15 = PFD_POL PFD_SINGLE");
        Serial.println("Reg 16 = CPG");
        Serial.println("Reg 17 = LD_TYPE");
        Serial.println("Reg 18 = LD_DLY");
        Serial.println("Reg 19 = TEMPSENSE_EN");
        Serial.println("Reg 20 = VCO_DACISET");
        Serial.println("Reg 22 = VCO_SEL VCO_CAPCTRL");
        Serial.println("Reg 23 = VCO_SEL_FORCE");
        Serial.println("Reg 32 = CHDIVB CHDIVA (0 = /2, 1 = /4 ... 6 = /128)");
        Serial.println("Reg 34 = LOOPBACK_EN EXTVCO_DIV EXTVCO_EN");
        Serial.println("Reg 35 = MASH_RESET_N MASH_ORDER MASHSEED_EN");
        Serial.println("Reg 36 = PLL_N");
        Serial.println("Reg 37 = PFD_DLY");
        Serial.println("Reg 38/39 = PLL_DEN");
        Serial.println("Reg 40/41 = MASH_SEED");
        Serial.println("Reg 42/43 = PLL_NUM");
        Serial.println("Reg 44/45 = INSTCAL_PLL_NUM");
        Serial.println("Reg 56 = EXTPFD_DIV");
        Serial.println("Reg 57 = PFD_SEL");
        Serial.println("Reg 62/63 = MASH_RST_COUNT");
        Serial.println("Reg 64 = SYSREF_INP_FMT SYSREF_DIV_PRE SYSREF_REPEAT_NS SYSREF_PULSE SYSREF_EN SYSREF_REPEAT");
        Serial.println("Reg 65 = SYSREF_DIV");
        Serial.println("Reg 66 = JESD_DAC2_CTRL JESD_DAC1_CTRL");
        Serial.println("Reg 67 = SYSREF_PULSE_CNT JESD_DAC4_CTRL JESD_DAC3_CTRL");
        Serial.println("Reg 68 = INPIN_IGNORE PSYNC_INP_FMT");
        Serial.println("Reg 69 = SROUT_PD");
        Serial.println("Reg 70 = DBLBUF_OUTMUX_EN DBLBUF_OUTBUF_EN DBLBUF_CHDIV_EN DBLBUF_PLL_EN");
        Serial.println("Reg 77 = PINMUTE_POL");
        Serial.println("Reg 78 = OUTA_PD OUTA_MUX (0 = divider, 1 = VCO, 2 = VCO doubler)");
        Serial.println("Reg 79 = OUTB_PD OUTB_MUX OUTA_PWR");
        Serial.println("Reg 80 = OUTB_PWR");
        Serial.println("Readback registers R71 - R76 and R113 - R122 are not used or supported.");

        Serial.println();
      }

    equals = resp.indexOf("=");

    if(equals > -1)                 // Trying to assigng value
      {
        param = resp.substring(0,equals);
        param.trim();
        value = resp.substring(equals + 1);
        value.trim();
      }
     else
      {
        param = resp;
        param.trim();
        value = "";
      }

// Check each possible Parameter name and process it.

//Reg 0
      if(paramBool(param , "INSTCAL_SKIP_ACAL" , &LMX2820_INSTCAL_SKIP_ACAL , value)) goto handled;
      if(paramByte(param , "FCAL_HPFD_ADJ" , &LMX2820_FCAL_HPFD_ADJ , value , 0 , 3)) goto handled;
      if(paramByte(param , "FCAL_LPFD_ADJ" , &LMX2820_FCAL_LPFD_ADJ , value , 0 , 3)) goto handled;
      if(paramBool(param , "DBLR_CAL_EN" , &LMX2820_DBLR_CAL_EN , value)) goto handled;
      if(paramBool(param , "FCAL_EN" , &LMX2820_FCAL_EN , value)) goto handled;
      if(paramBool(param , "RESET" , &LMX2820_RESET , value)) goto handled;
      if(paramBool(param , "POWERDOWN" , &LMX2820_POWERDOWN , value)) goto handled;
//Reg 1
      if(paramBool(param , "PHASE_SYNC_EN" , &LMX2820_PHASE_SYNC_EN , value)) goto handled;
      if(paramBool(param , "LD_VTUNE_EN" , &LMX2820_LD_VTUNE_EN , value)) goto handled;
      if(paramBool(param , "INSTCAL_DBLR_EN" , &LMX2820_INSTCAL_DBLR_EN , value)) goto handled;
      if(paramBool(param , "INSTCAL_EN" , &LMX2820_INSTCAL_EN , value)) goto handled;
//Reg 2
      if(paramByteValid(param , "CAL_CLK_DIV" , &LMX2820_CAL_CLK_DIV , value , okCalClk , "0 to 3")) goto handled;
      if(paramUint(param , "INSTCAL_DLY" , &LMX2820_INSTCAL_DLY , value , 0 , 2047)) goto handled;
      if(paramBool(param , "QUICK_RECAL_EN" , &LMX2820_QUICK_RECAL_EN , value)) goto handled;
//Reg 6
      if(paramByte(param , "ACAL_CMP_DLY" , &LMX2820_ACAL_CMP_DLY , value , 0 , 255)) goto handled;
//Reg 10
      if(paramBool(param , "PFD_DLY_MANUAL" , &LMX2820_PFD_DLY_MANUAL , value)) goto handled;
      if(paramBool(param , "VCO_DACISET_FORCE" , &LMX2820_VCO_DACISET_FORCE , value)) goto handled;
      if(paramBool(param , "VCO_CAPCTRL_FORCE" , &LMX2820_VCO_CAPCTRL_FORCE , value)) goto handled;
//Reg 11
      if(paramBool(param , "OSC_2X" , &LMX2820_OSC_2X , value)) goto handled;
//Reg 12
      if(paramByteValid(param , "MULT" , &LMX2820_MULT , value , okMult , "1 (bypass), 3, 4, 5, 6, 7")) goto handled;
//Reg 13
      if(paramByte(param , "PLL_R" , &LMX2820_PLL_R , value , 1 , 255)) goto handled;
//Reg 14
      if(paramUint(param , "PLL_R_PRE" , &LMX2820_PLL_R_PRE , value , 1 , 4095)) goto handled;
//Reg 15
      if(paramBool(param , "PFD_POL" , &LMX2820_PFD_POL , value)) goto handled;
      if(paramByteValid(param , "PFD_SINGLE" , &LMX2820_PFD_SINGLE , value , okPfdSingle , "0 (normal), 3 (single PFD)")) goto handled;
//Reg 16
      if(paramByteValid(param , "CPG" , &LMX2820_CPG , value , okCpg , "0 (tri-state), 1, 4 to 9, 12 to 15")) goto handled;
//Reg 17
      if(paramBool(param , "LD_TYPE" , &LMX2820_LD_TYPE , value)) goto handled;
//Reg 18
      if(paramUint(param , "LD_DLY" , &LMX2820_LD_DLY , value , 0 , 65535)) goto handled;
//Reg 19
      if(paramByteValid(param , "TEMPSENSE_EN" , &LMX2820_TEMPSENSE_EN , value , okTempSense , "0 (disabled), 3 (enabled)")) goto handled;
//Reg 20
      if(paramUint(param , "VCO_DACISET" , &LMX2820_VCO_DACISET , value , 0 , 511)) goto handled;
//Reg 22
      if(paramByteValid(param , "VCO_SEL" , &LMX2820_VCO_SEL , value , okVcoSel , "1 to 7")) goto handled;
      if(paramByte(param , "VCO_CAPCTRL" , &LMX2820_VCO_CAPCTRL , value , 0 , 191)) goto handled;
//Reg 23
      if(paramBool(param , "VCO_SEL_FORCE" , &LMX2820_VCO_SEL_FORCE , value)) goto handled;
//Reg 32
      if(paramByteValid(param , "CHDIVB" , &LMX2820_CHDIVB , value , okChdiv , "0 (/2) to 6 (/128)")) goto handled;
      if(paramByteValid(param , "CHDIVA" , &LMX2820_CHDIVA , value , okChdiv , "0 (/2) to 6 (/128)")) goto handled;
//Reg 34
      if(paramBool(param , "LOOPBACK_EN" , &LMX2820_LOOPBACK_EN , value)) goto handled;
      if(paramBool(param , "EXTVCO_DIV" , &LMX2820_EXTVCO_DIV , value)) goto handled;
      if(paramBool(param , "EXTVCO_EN" , &LMX2820_EXTVCO_EN , value)) goto handled;
//Reg 35
      if(paramBool(param , "MASH_RESET_N" , &LMX2820_MASH_RESET_N , value)) goto handled;
      if(paramByte(param , "MASH_ORDER" , &LMX2820_MASH_ORDER , value , 0 , 3)) goto handled;
      if(paramBool(param , "MASHSEED_EN" , &LMX2820_MASHSEED_EN , value)) goto handled;
//Reg 36
      if(paramUint(param , "PLL_N" , &LMX2820_PLL_N , value , 12 , 32767)) goto handled;
//Reg 37
      if(paramByteValid(param , "PFD_DLY" , &LMX2820_PFD_DLY , value , okPfdDly , "1 to 63")) goto handled;
//Reg 38/39
      if(paramUint32(param , "PLL_DEN" , &LMX2820_PLL_DEN , value , 1 , 0xFFFFFFFF)) goto handled;
//Reg 40/41
      if(paramUint32(param , "MASH_SEED" , &LMX2820_MASH_SEED , value , 0 , 0xFFFFFFFF)) goto handled;
//Reg 42/43
      if(paramUint32(param , "PLL_NUM" , &LMX2820_PLL_NUM , value , 0 , 0xFFFFFFFF)) goto handled;
//Reg 44/45
      if(paramUint32(param , "INSTCAL_PLL_NUM" , &LMX2820_INSTCAL_PLL_NUM , value , 0 , 0xFFFFFFFF)) goto handled;
//Reg 56
      if(paramByteValid(param , "EXTPFD_DIV" , &LMX2820_EXTPFD_DIV , value , okExtPfdDiv , "1 to 63")) goto handled;
//Reg 57
      if(paramBool(param , "PFD_SEL" , &LMX2820_PFD_SEL , value)) goto handled;
//Reg 62/63
      if(paramUint32(param , "MASH_RST_COUNT" , &LMX2820_MASH_RST_COUNT , value , 0 , 0xFFFFFFFF)) goto handled;
//Reg 64
      if(paramByte(param , "SYSREF_INP_FMT" , &LMX2820_SYSREF_INP_FMT , value , 0 , 3)) goto handled;
      if(paramByteValid(param , "SYSREF_DIV_PRE" , &LMX2820_SYSREF_DIV_PRE , value , okSrDivPre , "1 (/2), 2 (/4), 4 (/8)")) goto handled;
      if(paramBool(param , "SYSREF_REPEAT_NS" , &LMX2820_SYSREF_REPEAT_NS , value)) goto handled;
      if(paramBool(param , "SYSREF_PULSE" , &LMX2820_SYSREF_PULSE , value)) goto handled;
      if(paramBool(param , "SYSREF_EN" , &LMX2820_SYSREF_EN , value)) goto handled;
      if(paramBool(param , "SYSREF_REPEAT" , &LMX2820_SYSREF_REPEAT , value)) goto handled;
//Reg 65
      if(paramUint(param , "SYSREF_DIV" , &LMX2820_SYSREF_DIV , value , 0 , 2047)) goto handled;
//Reg 66
      if(paramByte(param , "JESD_DAC2_CTRL" , &LMX2820_JESD_DAC2_CTRL , value , 0 , 63)) goto handled;
      if(paramByte(param , "JESD_DAC1_CTRL" , &LMX2820_JESD_DAC1_CTRL , value , 0 , 63)) goto handled;
//Reg 67
      if(paramByte(param , "SYSREF_PULSE_CNT" , &LMX2820_SYSREF_PULSE_CNT , value , 0 , 15)) goto handled;
      if(paramByte(param , "JESD_DAC4_CTRL" , &LMX2820_JESD_DAC4_CTRL , value , 0 , 63)) goto handled;
      if(paramByte(param , "JESD_DAC3_CTRL" , &LMX2820_JESD_DAC3_CTRL , value , 0 , 63)) goto handled;
//Reg 68
      if(paramBool(param , "INPIN_IGNORE" , &LMX2820_INPIN_IGNORE , value)) goto handled;
      if(paramBool(param , "PSYNC_INP_FMT" , &LMX2820_PSYNC_INP_FMT , value)) goto handled;
//Reg 69
      if(paramBool(param , "SROUT_PD" , &LMX2820_SROUT_PD , value)) goto handled;
//Reg 70
      if(paramBool(param , "DBLBUF_OUTMUX_EN" , &LMX2820_DBLBUF_OUTMUX_EN , value)) goto handled;
      if(paramBool(param , "DBLBUF_OUTBUF_EN" , &LMX2820_DBLBUF_OUTBUF_EN , value)) goto handled;
      if(paramBool(param , "DBLBUF_CHDIV_EN" , &LMX2820_DBLBUF_CHDIV_EN , value)) goto handled;
      if(paramBool(param , "DBLBUF_PLL_EN" , &LMX2820_DBLBUF_PLL_EN , value)) goto handled;
//Reg 77
      if(paramBool(param , "PINMUTE_POL" , &LMX2820_PINMUTE_POL , value)) goto handled;
//Reg 78
      if(paramBool(param , "OUTA_PD" , &LMX2820_OUTA_PD , value)) goto handled;
      if(paramByteValid(param , "OUTA_MUX" , &LMX2820_OUTA_MUX , value , okOutMux , "0 (divider), 1 (VCO), 2 (VCO doubler)")) goto handled;
//Reg 79
      if(paramBool(param , "OUTB_PD" , &LMX2820_OUTB_PD , value)) goto handled;
      if(paramByteValid(param , "OUTB_MUX" , &LMX2820_OUTB_MUX , value , okOutMux , "0 (divider), 1 (VCO), 2 (VCO doubler)")) goto handled;
      if(paramByte(param , "OUTA_PWR" , &LMX2820_OUTA_PWR , value , 0 , 7)) goto handled;
//Reg 80
      if(paramByte(param , "OUTB_PWR" , &LMX2820_OUTB_PWR , value , 0 , 7)) goto handled;

    handled:
    encodeRegs();
    update();

  }
}

void init(void) override
{
  numberOfRegs = 80;                   //chanData slots used. R0 - R79 except slot 71 holds R80 (see note at top of file).
  numberOfBits = 24;                   //number of bits in each register. Top 8 bits are R/W + register address, low 16 bits are data.
  maxPfd = 300.0;                      //fractional mode maximum with 1st or 2nd order MASH. 3rd order MASH is limited to 225 MHz by calcPfd().
  minPfd = 5.0;                        //datasheet minimum PFD
  maxOsc = 1401;                       //datasheet reference input range is 5 - 1400 MHz. Deliberately 1 MHz wider each end
  minOsc = 4;                          //to allow a reference oscillator that is slightly low or high in frequency.
  jt4Only = false;
  jtDisable = false;
  pinMode(LMX2820CEPin,OUTPUT);
  digitalWrite(LMX2820CEPin,HIGH);
  pinMode(LMX2820CSBPin,OUTPUT);
  digitalWrite(LMX2820CSBPin,HIGH);
  SPI.setRX(LMX2820MUXPin);
  SPI.setTX(LMX2820SDIPin);
  SPI.setSCK(LMX2820SCKPin);
  SPI.beginTransaction(SPISettings(400000,MSBFIRST,SPI_MODE0));
  SPI.begin();
}

void LMX2820Send(int32_t val)
{
  int a=(val >> 16) & 0xFF;
  int b=(val >> 8) & 0xFF;
  int c=val & 0xFF;

  digitalWrite(LMX2820CSBPin,LOW);
  delayMicroseconds(10);
  SPI.transfer((byte)a);
  SPI.transfer((byte)b);
  SPI.transfer((byte)c);
  delayMicroseconds(10);
  digitalWrite(LMX2820CSBPin,HIGH);
  delayMicroseconds(10);
}

void LMX2820FastSend(int32_t val1, int32_t val2)
{
  int a=(val1 >> 16) & 0xFF;
  int b=(val1 >> 8) & 0xFF;
  int c=val1 & 0xFF;
  int d=(val2 >> 16) & 0xFF;
  int e=(val2 >> 8) & 0xFF;
  int f=val2 & 0xFF;

  digitalWrite(LMX2820CSBPin,LOW);
  delayMicroseconds(1);
  SPI.transfer((byte)a);
  SPI.transfer((byte)b);
  SPI.transfer((byte)c);
  digitalWrite(LMX2820CSBPin,HIGH);
  digitalWrite(LMX2820CSBPin,LOW);
  SPI.transfer((byte)d);
  SPI.transfer((byte)e);
  SPI.transfer((byte)f);
  delayMicroseconds(1);
  digitalWrite(LMX2820CSBPin,HIGH);
  delayMicroseconds(1);
}

//Single register version of LMX2820FastSend(). The N divider (R36) and R0 are single registers.
void LMX2820FastSendOne(int32_t val)
{
  int a=(val >> 16) & 0xFF;
  int b=(val >> 8) & 0xFF;
  int c=val & 0xFF;

  digitalWrite(LMX2820CSBPin,LOW);
  delayMicroseconds(1);
  SPI.transfer((byte)a);
  SPI.transfer((byte)b);
  SPI.transfer((byte)c);
  delayMicroseconds(1);
  digitalWrite(LMX2820CSBPin,HIGH);
  delayMicroseconds(1);
}

//R0 word without FCAL_EN or RESET. Writing this applies the double buffered PLL registers without a VCO calibration.
uint32_t r0Apply(void)
{
  return chanData[channel].reg[0] & ~0x12UL;
}

//Build the R36 register word for a given N value. PLL_N occupies bits 14:0.
uint32_t nReg(uint32_t n)
{
  return (36UL << 16) | (n & 0x7FFF);
}

//Returns the register word for any writable register, using chanData storage or fixedBits[] as appropriate.
uint32_t regWord(uint8_t r)
{
  if(r == 80) return chanData[channel].reg[r80Slot];
  if(r > 80) return ((uint32_t) r << 16) | fixedBits[r];
  return chanData[channel].reg[r];
}


void encodeRegs(void) override
{
  // first we initialise every stored register with its address and fixed bits.
  for(int r = 0 ;r < numberOfRegs ; r++)
    {
      chanData[channel].reg[r] = ((uint32_t) r << 16) | fixedBits[r];
    }
  chanData[channel].reg[r80Slot] = (80UL << 16) | fixedBits[80];     //slot 71 holds R80

  //next we map the parameters into the registers.
  chanData[channel].reg[0] |= (LMX2820_INSTCAL_SKIP_ACAL << 13) | ((LMX2820_FCAL_HPFD_ADJ & 0x03) << 9) | ((LMX2820_FCAL_LPFD_ADJ & 0x03) << 7) | (LMX2820_DBLR_CAL_EN << 6) | (LMX2820_FCAL_EN << 4) | (LMX2820_RESET << 1) | (LMX2820_POWERDOWN);
  chanData[channel].reg[1] |= (LMX2820_PHASE_SYNC_EN << 15) | (LMX2820_LD_VTUNE_EN << 5) | (LMX2820_INSTCAL_DBLR_EN << 1) | (LMX2820_INSTCAL_EN);
  chanData[channel].reg[2] |= ((LMX2820_CAL_CLK_DIV & 0x07) << 12) | ((LMX2820_INSTCAL_DLY & 0x7FF) << 1) | (LMX2820_QUICK_RECAL_EN);
  chanData[channel].reg[6] |= (LMX2820_ACAL_CMP_DLY << 8);
  chanData[channel].reg[10] |= (LMX2820_PFD_DLY_MANUAL << 12) | (LMX2820_VCO_DACISET_FORCE << 11) | (LMX2820_VCO_CAPCTRL_FORCE << 7);
  chanData[channel].reg[11] |= (LMX2820_OSC_2X << 4);
  chanData[channel].reg[12] |= ((LMX2820_MULT & 0x07) << 10);
  chanData[channel].reg[13] |= (LMX2820_PLL_R << 5);
  chanData[channel].reg[14] |= (LMX2820_PLL_R_PRE & 0xFFF);
  chanData[channel].reg[15] |= (LMX2820_PFD_POL << 11) | ((LMX2820_PFD_SINGLE & 0x03) << 9);
  chanData[channel].reg[16] |= ((LMX2820_CPG & 0x0F) << 1);
  chanData[channel].reg[17] |= (LMX2820_LD_TYPE << 6);
  chanData[channel].reg[18] |= (LMX2820_LD_DLY);
  chanData[channel].reg[19] |= ((LMX2820_TEMPSENSE_EN & 0x03) << 3);
  chanData[channel].reg[20] |= (LMX2820_VCO_DACISET & 0x1FF);
  chanData[channel].reg[22] |= ((LMX2820_VCO_SEL & 0x07) << 13) | (LMX2820_VCO_CAPCTRL);
  chanData[channel].reg[23] |= (LMX2820_VCO_SEL_FORCE);
  chanData[channel].reg[32] |= ((LMX2820_CHDIVB & 0x07) << 9) | ((LMX2820_CHDIVA & 0x07) << 6);
  chanData[channel].reg[34] |= (LMX2820_LOOPBACK_EN << 11) | (LMX2820_EXTVCO_DIV << 4) | (LMX2820_EXTVCO_EN);
  chanData[channel].reg[35] |= (LMX2820_MASH_RESET_N << 12) | ((LMX2820_MASH_ORDER & 0x03) << 7) | (LMX2820_MASHSEED_EN << 6);
  chanData[channel].reg[36] |= (LMX2820_PLL_N & 0x7FFF);
  chanData[channel].reg[37] |= ((LMX2820_PFD_DLY & 0x3F) << 9);
  //split 32 bit variables into two parts
  LMX2820_PLL_DENH = (LMX2820_PLL_DEN >> 16) & 0xFFFF;
  LMX2820_PLL_DENL = LMX2820_PLL_DEN & 0xFFFF;
  chanData[channel].reg[38] |= (LMX2820_PLL_DENH);
  chanData[channel].reg[39] |= (LMX2820_PLL_DENL);
  LMX2820_MASH_SEEDH = (LMX2820_MASH_SEED >> 16) & 0xFFFF;
  LMX2820_MASH_SEEDL = LMX2820_MASH_SEED & 0xFFFF;
  chanData[channel].reg[40] |= (LMX2820_MASH_SEEDH);
  chanData[channel].reg[41] |= (LMX2820_MASH_SEEDL);
  LMX2820_PLL_NUMH = (LMX2820_PLL_NUM >> 16) & 0xFFFF;
  LMX2820_PLL_NUML = LMX2820_PLL_NUM & 0xFFFF;
  chanData[channel].reg[42] |= (LMX2820_PLL_NUMH);
  chanData[channel].reg[43] |= (LMX2820_PLL_NUML);
  LMX2820_INSTCAL_PLL_NUMH = (LMX2820_INSTCAL_PLL_NUM >> 16) & 0xFFFF;
  LMX2820_INSTCAL_PLL_NUML = LMX2820_INSTCAL_PLL_NUM & 0xFFFF;
  chanData[channel].reg[44] |= (LMX2820_INSTCAL_PLL_NUMH);
  chanData[channel].reg[45] |= (LMX2820_INSTCAL_PLL_NUML);
  chanData[channel].reg[56] |= (LMX2820_EXTPFD_DIV & 0x3F);
  chanData[channel].reg[57] |= (LMX2820_PFD_SEL);
  LMX2820_MASH_RST_COUNTH = (LMX2820_MASH_RST_COUNT >> 16) & 0xFFFF;
  LMX2820_MASH_RST_COUNTL = LMX2820_MASH_RST_COUNT & 0xFFFF;
  chanData[channel].reg[62] |= (LMX2820_MASH_RST_COUNTH);
  chanData[channel].reg[63] |= (LMX2820_MASH_RST_COUNTL);
  chanData[channel].reg[64] |= ((LMX2820_SYSREF_INP_FMT & 0x03) << 8) | ((LMX2820_SYSREF_DIV_PRE & 0x07) << 5) | (LMX2820_SYSREF_REPEAT_NS << 4) | (LMX2820_SYSREF_PULSE << 3) | (LMX2820_SYSREF_EN << 2) | (LMX2820_SYSREF_REPEAT << 1);
  chanData[channel].reg[65] |= (LMX2820_SYSREF_DIV & 0x7FF);
  chanData[channel].reg[66] |= ((LMX2820_JESD_DAC2_CTRL & 0x3F) << 6) | (LMX2820_JESD_DAC1_CTRL & 0x3F);
  chanData[channel].reg[67] |= ((LMX2820_SYSREF_PULSE_CNT & 0x0F) << 12) | ((LMX2820_JESD_DAC4_CTRL & 0x3F) << 6) | (LMX2820_JESD_DAC3_CTRL & 0x3F);
  chanData[channel].reg[68] |= (LMX2820_INPIN_IGNORE << 5) | (LMX2820_PSYNC_INP_FMT);
  chanData[channel].reg[69] |= (LMX2820_SROUT_PD << 4);
  chanData[channel].reg[70] |= (LMX2820_DBLBUF_OUTMUX_EN << 7) | (LMX2820_DBLBUF_OUTBUF_EN << 6) | (LMX2820_DBLBUF_CHDIV_EN << 5) | (LMX2820_DBLBUF_PLL_EN << 4);
  chanData[channel].reg[77] |= (LMX2820_PINMUTE_POL << 8);
  chanData[channel].reg[78] |= (LMX2820_OUTA_PD << 4) | (LMX2820_OUTA_MUX & 0x03);
  chanData[channel].reg[79] |= (LMX2820_OUTB_PD << 8) | ((LMX2820_OUTB_MUX & 0x03) << 4) | ((LMX2820_OUTA_PWR & 0x07) << 1);
  chanData[channel].reg[r80Slot] |= ((LMX2820_OUTB_PWR & 0x07) << 6);
}

void decodeRegs(void) override
{
//Reg 0
LMX2820_INSTCAL_SKIP_ACAL = (chanData[channel].reg[0] >> 13) & 0x01;
LMX2820_FCAL_HPFD_ADJ = (chanData[channel].reg[0] >> 9) & 0x03;
LMX2820_FCAL_LPFD_ADJ = (chanData[channel].reg[0] >> 7) & 0x03;
LMX2820_DBLR_CAL_EN = (chanData[channel].reg[0] >> 6) & 0x01;
LMX2820_FCAL_EN = (chanData[channel].reg[0] >> 4) & 0x01;
LMX2820_RESET = (chanData[channel].reg[0] >> 1) & 0x01;
LMX2820_POWERDOWN = (chanData[channel].reg[0]) & 0x01;
//Reg 1
LMX2820_PHASE_SYNC_EN = (chanData[channel].reg[1] >> 15) & 0x01;
LMX2820_LD_VTUNE_EN = (chanData[channel].reg[1] >> 5) & 0x01;
LMX2820_INSTCAL_DBLR_EN = (chanData[channel].reg[1] >> 1) & 0x01;
LMX2820_INSTCAL_EN = (chanData[channel].reg[1]) & 0x01;
//Reg 2
LMX2820_CAL_CLK_DIV = (chanData[channel].reg[2] >> 12) & 0x07;
LMX2820_INSTCAL_DLY = (chanData[channel].reg[2] >> 1) & 0x7FF;
LMX2820_QUICK_RECAL_EN = (chanData[channel].reg[2]) & 0x01;
//Reg 6
LMX2820_ACAL_CMP_DLY = (chanData[channel].reg[6] >> 8) & 0xFF;
//Reg 10
LMX2820_PFD_DLY_MANUAL = (chanData[channel].reg[10] >> 12) & 0x01;
LMX2820_VCO_DACISET_FORCE = (chanData[channel].reg[10] >> 11) & 0x01;
LMX2820_VCO_CAPCTRL_FORCE = (chanData[channel].reg[10] >> 7) & 0x01;
//Reg 11
LMX2820_OSC_2X = (chanData[channel].reg[11] >> 4) & 0x01;
//Reg 12
LMX2820_MULT = (chanData[channel].reg[12] >> 10) & 0x07;
//Reg 13
LMX2820_PLL_R = (chanData[channel].reg[13] >> 5) & 0xFF;
//Reg 14
LMX2820_PLL_R_PRE = (chanData[channel].reg[14]) & 0xFFF;
//Reg 15
LMX2820_PFD_POL = (chanData[channel].reg[15] >> 11) & 0x01;
LMX2820_PFD_SINGLE = (chanData[channel].reg[15] >> 9) & 0x03;
//Reg 16
LMX2820_CPG = (chanData[channel].reg[16] >> 1) & 0x0F;
//Reg 17
LMX2820_LD_TYPE = (chanData[channel].reg[17] >> 6) & 0x01;
//Reg 18
LMX2820_LD_DLY = (chanData[channel].reg[18]) & 0xFFFF;
//Reg 19
LMX2820_TEMPSENSE_EN = (chanData[channel].reg[19] >> 3) & 0x03;
//Reg 20
LMX2820_VCO_DACISET = (chanData[channel].reg[20]) & 0x1FF;
//Reg 22
LMX2820_VCO_SEL = (chanData[channel].reg[22] >> 13) & 0x07;
LMX2820_VCO_CAPCTRL = (chanData[channel].reg[22]) & 0xFF;
//Reg 23
LMX2820_VCO_SEL_FORCE = (chanData[channel].reg[23]) & 0x01;
//Reg 32
LMX2820_CHDIVB = (chanData[channel].reg[32] >> 9) & 0x07;
LMX2820_CHDIVA = (chanData[channel].reg[32] >> 6) & 0x07;
//Reg 34
LMX2820_LOOPBACK_EN = (chanData[channel].reg[34] >> 11) & 0x01;
LMX2820_EXTVCO_DIV = (chanData[channel].reg[34] >> 4) & 0x01;
LMX2820_EXTVCO_EN = (chanData[channel].reg[34]) & 0x01;
//Reg 35
LMX2820_MASH_RESET_N = (chanData[channel].reg[35] >> 12) & 0x01;
LMX2820_MASH_ORDER = (chanData[channel].reg[35] >> 7) & 0x03;
LMX2820_MASHSEED_EN = (chanData[channel].reg[35] >> 6) & 0x01;
//Reg 36
LMX2820_PLL_N = (chanData[channel].reg[36]) & 0x7FFF;
//Reg 37
LMX2820_PFD_DLY = (chanData[channel].reg[37] >> 9) & 0x3F;
//Reg 38/39
LMX2820_PLL_DENH = (chanData[channel].reg[38]) & 0xFFFF;
LMX2820_PLL_DENL = (chanData[channel].reg[39]) & 0xFFFF;
LMX2820_PLL_DEN = ((uint32_t) LMX2820_PLL_DENH << 16) | LMX2820_PLL_DENL;
//Reg 40/41
LMX2820_MASH_SEEDH = (chanData[channel].reg[40]) & 0xFFFF;
LMX2820_MASH_SEEDL = (chanData[channel].reg[41]) & 0xFFFF;
LMX2820_MASH_SEED = ((uint32_t) LMX2820_MASH_SEEDH << 16) | LMX2820_MASH_SEEDL ;
//Reg 42/43
LMX2820_PLL_NUMH = (chanData[channel].reg[42]) & 0xFFFF;
LMX2820_PLL_NUML = (chanData[channel].reg[43]) & 0xFFFF;
LMX2820_PLL_NUM = ((uint32_t) LMX2820_PLL_NUMH << 16) | LMX2820_PLL_NUML;
//Reg 44/45
LMX2820_INSTCAL_PLL_NUMH = (chanData[channel].reg[44]) & 0xFFFF;
LMX2820_INSTCAL_PLL_NUML = (chanData[channel].reg[45]) & 0xFFFF;
LMX2820_INSTCAL_PLL_NUM = ((uint32_t) LMX2820_INSTCAL_PLL_NUMH << 16) | LMX2820_INSTCAL_PLL_NUML;
//Reg 56
LMX2820_EXTPFD_DIV = (chanData[channel].reg[56]) & 0x3F;
//Reg 57
LMX2820_PFD_SEL = (chanData[channel].reg[57]) & 0x01;
//Reg 62/63
LMX2820_MASH_RST_COUNTH = (chanData[channel].reg[62]) & 0xFFFF;
LMX2820_MASH_RST_COUNTL = (chanData[channel].reg[63]) & 0xFFFF;
LMX2820_MASH_RST_COUNT = ((uint32_t) LMX2820_MASH_RST_COUNTH << 16) | LMX2820_MASH_RST_COUNTL;
//Reg 64
LMX2820_SYSREF_INP_FMT = (chanData[channel].reg[64] >> 8) & 0x03;
LMX2820_SYSREF_DIV_PRE = (chanData[channel].reg[64] >> 5) & 0x07;
LMX2820_SYSREF_REPEAT_NS = (chanData[channel].reg[64] >> 4) & 0x01;
LMX2820_SYSREF_PULSE = (chanData[channel].reg[64] >> 3) & 0x01;
LMX2820_SYSREF_EN = (chanData[channel].reg[64] >> 2) & 0x01;
LMX2820_SYSREF_REPEAT = (chanData[channel].reg[64] >> 1) & 0x01;
//Reg 65
LMX2820_SYSREF_DIV = (chanData[channel].reg[65]) & 0x7FF;
//Reg 66
LMX2820_JESD_DAC2_CTRL = (chanData[channel].reg[66] >> 6) & 0x3F;
LMX2820_JESD_DAC1_CTRL = (chanData[channel].reg[66]) & 0x3F;
//Reg 67
LMX2820_SYSREF_PULSE_CNT = (chanData[channel].reg[67] >> 12) & 0x0F;
LMX2820_JESD_DAC4_CTRL = (chanData[channel].reg[67] >> 6) & 0x3F;
LMX2820_JESD_DAC3_CTRL = (chanData[channel].reg[67]) & 0x3F;
//Reg 68
LMX2820_INPIN_IGNORE = (chanData[channel].reg[68] >> 5) & 0x01;
LMX2820_PSYNC_INP_FMT = (chanData[channel].reg[68]) & 0x01;
//Reg 69
LMX2820_SROUT_PD = (chanData[channel].reg[69] >> 4) & 0x01;
//Reg 70
LMX2820_DBLBUF_OUTMUX_EN = (chanData[channel].reg[70] >> 7) & 0x01;
LMX2820_DBLBUF_OUTBUF_EN = (chanData[channel].reg[70] >> 6) & 0x01;
LMX2820_DBLBUF_CHDIV_EN = (chanData[channel].reg[70] >> 5) & 0x01;
LMX2820_DBLBUF_PLL_EN = (chanData[channel].reg[70] >> 4) & 0x01;
//Reg 77
LMX2820_PINMUTE_POL = (chanData[channel].reg[77] >> 8) & 0x01;
//Reg 78
LMX2820_OUTA_PD = (chanData[channel].reg[78] >> 4) & 0x01;
LMX2820_OUTA_MUX = (chanData[channel].reg[78]) & 0x03;
//Reg 79
LMX2820_OUTB_PD = (chanData[channel].reg[79] >> 8) & 0x01;
LMX2820_OUTB_MUX = (chanData[channel].reg[79] >> 4) & 0x03;
LMX2820_OUTA_PWR = (chanData[channel].reg[79] >> 1) & 0x07;
//Reg 80 (slot 71)
LMX2820_OUTB_PWR = (chanData[channel].reg[r80Slot] >> 6) & 0x07;
}

//Follows the datasheet 8.3 power on sequence: soft reset, program the registers in descending order with R0 last,
//wait 10 ms for the internal LDOs, then program R0 again to calibrate the VCO.
//Read back only registers (R71 - R76 and R113 - R122) are not written.
void update(void) override
{
  LMX2820Send(chanData[channel].reg[0] | 0x02);           //Reg 0 + reset bit
  LMX2820Send(chanData[channel].reg[0] & ~0x02UL);        //Reg 0 no reset
  for(int r = highestReg; r >= 0; r--)
  {
      if((r >= 71) && (r <= 76)) continue;               //read back only registers
      LMX2820Send(regWord(r));
  }
  delay(10);
  LMX2820Send(chanData[channel].reg[0] | 0x10);          //set FCAL_EN
}

//Set the calibration clock divider (register map R2). The state machine clock = OSCin / 2^CAL_CLK_DIV and must be no more than 200 MHz.
void setCalClkDiv(void)
{
  if(refOsc <= 200.0) LMX2820_CAL_CLK_DIV = 0;
  else if(refOsc <= 400.0) LMX2820_CAL_CLK_DIV = 1;
  else if(refOsc <= 800.0) LMX2820_CAL_CLK_DIV = 2;
  else LMX2820_CAL_CLK_DIV = 3;
}

//Maximum PFD for the current MASH order (datasheet 6.5). Integer mode is limited to the fractional value
//because the program changes between integer and fractional settings during FSK and JT operation.
double maxPfdForMash(void)
{
  if(LMX2820_MASH_ORDER == 3) return 225.0;
  return 300.0;
}

//Try to split a total division of fin/rpfd between the Pre-R divider and the Post-R divider
//while keeping within the datasheet limits. The datasheet (Table 7-1) says only use the Pre-R divider
//if the frequency is too high for the Post-R divider, so the Post-R divider is preferred.
//Returns true and sets *pre and *r if successful.
bool findDividers(double fin, double rpfd, unsigned int* pre, byte* r)
{
  double d = fin / rpfd;
  double dr = floor(d + 0.5);
  if(fabs(dr - d) > 0.000001) return false;            //not an integer division
  if(dr < 1.0) return false;
  uint32_t total = (uint32_t) dr;

  for(uint32_t p = 1; p <= 4095; p++)                  //PLL_R_PRE is 12 bits
    {
      if(total % p) continue;
      uint32_t post = total / p;
      if(post > 255) continue;                          //PLL_R is 8 bits
      double preOut = fin / (double) p;
      if((post == 2) && (preOut > 500.0)) continue;     //Post-R input limit for PLL_R = 2
      if((post > 2) && (preOut > 250.0)) continue;      //Post-R input limit for PLL_R > 2
      *pre = p;
      *r = post;
      return true;
    }
  return false;
}

double calcPfd(double rpfd) override
{
  unsigned int pre = 1;
  byte r = 1;
  byte mult = 1;
  bool dub = 0;
  double multInFreq;
  double multOutFreq;
  double d;

  if(rpfd > maxPfdForMash())
    {
      Serial.print("The maximum PFD with MASH_ORDER ");
      Serial.print(LMX2820_MASH_ORDER);
      Serial.print(" is ");
      Serial.print(maxPfdForMash(), 0);
      Serial.println(" MHz");
      Serial.println("PFD has not been changed");
      return getPfd();
    }

  //first try a simple division...
  if(findDividers(refOsc, rpfd, &pre, &r)) goto done;

  //next try using the doubler. OSCin must be 250 MHz or less with the doubler enabled.
  if(refOsc <= 250.0)
    {
      dub = 1;
      if(findDividers(refOsc * 2.0, rpfd, &pre, &r)) goto done;
      dub = 0;
    }

  // Try using the Multiplier. Can't use doubler and Multiplier together (datasheet 7.3.2.3).
  // Multiplier input 30 - 70 MHz, output 180 - 250 MHz, MULT = 3 to 7.
  if(refOsc >= 30.0)
    {
      for(unsigned int p = 1; p <= 4095; p++)            //try all possible values of Pre divider
        {
          multInFreq = refOsc / (double) p;
          if(multInFreq < 30.0) break;                   //stop looking if the multiplier input frequency is less than minimum
          if(multInFreq > 70.0) continue;                //try the next pre divide value if the multiplier input frequency is above maximum

          for(byte m = 3; m <= 7; m++)                   //try all values of the multiplier
            {
              multOutFreq = multInFreq * (double) m;
              if(multOutFreq > 250.0) break;             //stop looking if the multiplier output frequency is greater than allowed
              if(multOutFreq < 180.0) continue;          //try the next Multiplier if it below the allowed output frequency
              d = multOutFreq / rpfd;                    //we now have a multOutFreq which we can try to see if the rpfd can be achieved
              double dr = floor(d + 0.5);
              if(fabs(dr - d) > 0.000001) continue;      //not an integer division
              if((dr < 1.0) || (dr > 255.0)) continue;   //PLL_R is 8 bits
              mult = m;                                  //multiplier output is 250 MHz or less so the Post-R input limits are always met
              pre = p;
              r = (byte) dr;
              goto done;                                 //found a solution!
            }
        }
    }


  Serial.print("Unable to achieve a PFD of ");
  Serial.print(rpfd, 6);
  Serial.print(" MHz With a Ref Oscillator of ");
  Serial.print(refOsc, 6);
  Serial.println(" MHz within the LMX2820 datasheet limits");
  Serial.println("PFD has not been changed");

  return getPfd();

  done:
  LMX2820_PLL_R_PRE = pre;        //set the Pre Multiplier Divider
  LMX2820_MULT = mult;            //set the multipier
  LMX2820_PLL_R = r;              //set the post multiplier divider
  LMX2820_OSC_2X = dub;           //Reference doubler if we need it
  setCalClkDiv();

//calculate the actual PFD set and adjust the HP and LP registers to suit
  rpfd = getPfd();
  setPfdAdj(rpfd);

  Serial.print("PFD changed to ");
  Serial.print(rpfd , 6);
  Serial.println(" MHz");
  return rpfd;
}

//Set FCAL_HPFD_ADJ and FCAL_LPFD_ADJ for the PFD frequency (register map R0 description)
void setPfdAdj(double pfd)
{
  if(pfd <= 100.0) LMX2820_FCAL_HPFD_ADJ = 0;
  if((pfd > 100.0) && (pfd <= 150.0))  LMX2820_FCAL_HPFD_ADJ = 1;
  if((pfd > 150.0) && (pfd <= 200.0))  LMX2820_FCAL_HPFD_ADJ = 2;
  if(pfd > 200.0)  LMX2820_FCAL_HPFD_ADJ = 3;
  if(pfd >= 10.0) LMX2820_FCAL_LPFD_ADJ = 0;
  if((pfd >= 5.0) && (pfd < 10.0))  LMX2820_FCAL_LPFD_ADJ = 1;
  if((pfd >= 2.5) && (pfd < 5.0))  LMX2820_FCAL_LPFD_ADJ = 2;
  if(pfd < 2.5)  LMX2820_FCAL_LPFD_ADJ = 3;
}


double getPfd(void) override
{
  double pfd = refOsc;
  double r = (double) LMX2820_PLL_R * LMX2820_PLL_R_PRE ;
  if(r < 1) r = 1;
  if(LMX2820_OSC_2X == 1) pfd = pfd * 2.0;
  pfd = (pfd * LMX2820_MULT) / r;
  return pfd;
}

//Minimum PLL_N for a VCO frequency and the current MASH order (datasheet Table 7-2, worst case core)
uint16_t minN(double vco)
{
  byte m = LMX2820_MASH_ORDER & 0x03;
  for(int i = 0; i < numberOfCores; i++)
    {
      if(vco <= (double) coreMaxVco[i]) return coreMinN[i][m];
    }
  return coreMinN[numberOfCores - 1][m];
}

//Returns the output A divide (or multiply) ratio as a factor applied to the VCO frequency
double outAFactor(void)
{
  if(LMX2820_OUTA_MUX == 1) return 1.0;                    //VCO direct
  if(LMX2820_OUTA_MUX == 2) return 2.0;                    //VCO doubler
  return 1.0 / (double)(2 << (LMX2820_CHDIVA & 0x07));     //channel divider 2,4,8 ... 128
}

void setFrequency(double direct) override
{
  bool freqOK = false;
  double pfd;
  double freq;
  double vco;
  double n;
  double part;
  double err;
  uint32_t num;
  uint32_t den;
  bool maxDivisor;

  if((chanData[channel].fskMode) || (chanData[channel].jtMode))           //if we are using any FSK keying then we must keep the divisor to the same value to avoid glitches
  {
    maxDivisor = true;
  }
  else
  {
    maxDivisor = false;
  }

  pfd = getPfd();

  freqOK = false;
  if(direct == 0)
   {
    while(!freqOK)
    {
      if(chanData[channel].extMult > 1)
      {
      Serial.print("\nEnter Required Final Multiplied Frequency in MHz -->");
      freq = inputFloat() / (double) chanData[channel].extMult;
      }
      else
      {
      Serial.print("\nEnter Required Frequency in MHz -->");
      freq = inputFloat();
      }
      if((freq >= 45.0) && (freq <= 22600.000))
        {
          freqOK = true;
        }
      else
        {
          Serial.println("Synthesiser Frequency must be between 45 and 22600 MHz");
        }
    }
   }
   else
   {
    freq = direct;
   }

//Select the output path (datasheet Table 7-1)
  if(freq >= 11300.0)
    {
      LMX2820_OUTA_MUX = 2;                      //VCO doubler
      vco = freq / 2.0;
    }
  else if(freq >= 5650.0)
    {
      LMX2820_OUTA_MUX = 1;                      //VCO direct
      vco = freq;
    }
  else
    {
      LMX2820_OUTA_MUX = 0;                      //channel divider
      byte code = 0;                             //0 = /2, 1 = /4 ... 6 = /128
      while(((freq * (double)(2 << code)) < 5650.0) && (code < 6)) code++;
      LMX2820_CHDIVA = code;
      vco = freq * (double)(2 << code);
    }

//If one output uses divide by 128 the other output must also use 128 (datasheet 7.3.8)
  if((LMX2820_OUTA_MUX == 0) && (LMX2820_CHDIVA == 6)) LMX2820_CHDIVB = 6;
  if((LMX2820_CHDIVB == 6) && !((LMX2820_OUTA_MUX == 0) && (LMX2820_CHDIVA == 6))) LMX2820_CHDIVB = LMX2820_CHDIVA;

  setPfdAdj(pfd);
  setCalClkDiv();

  n = vco / pfd;

  if(n >= 32768.0)
    {
      Serial.println("Frequency can not be set. The N divider would exceed its maximum of 32767. Increase the PFD.");
      return;
    }

  LMX2820_PLL_N = (unsigned int) n;

  n = n - (unsigned int) n;

//n now has the desired fractional part. Now we need to work out the f/d to acheive this


 // first try to calculate the fraction up to a denominator of FFFF. This is an arbritary limit to keep the speed up.
 err = 1.0;
 uint32_t  bestnum = 0;
 uint32_t  bestden = 2;

if(! maxDivisor)
{
   for(den = 2; den <= 0xFFFF ; den++)
     {
      num = int((den * n) + 0.0000000001 );
      if(num < 1) continue;

      part = (double) num / (double) den;
      if(fabs(part-n) < 0.0000000001)
        {
          bestnum = num;
          bestden = den;
          err = 0;
          goto done;
        }
      if(fabs((part - n)) < err)
        {
            bestnum = num;
            bestden = den;
            err = fabs(part - n);
        }
     }

}
// finally try using the maximum value for the Denominator to see if that gives a smaller error than we already have.

    den = 0xFFFFFFFF;                     //using the highest number to give the finest tuning steps.
    num = (uint32_t) ((double) den * n);
    part = (double) num / (double) den;
       if(fabs((part - n)) < err)
        {
            bestnum = num;
            bestden = den;
        }

  done:
//program the fraction division
  LMX2820_PLL_DEN = bestden;
  LMX2820_PLL_NUM = bestnum;

  encodeRegs();
}

void calcFreq(void) override
{
  double pfd;
  double vco;
  double n;
  double nf;
  double fr;
  double fout;

  n = (double) LMX2820_PLL_N;

  Serial.println();
  Serial.print("Chip type is ");
  Serial.println(name);
  Serial.print("Reference Oscillator = ");
  Serial.print(refOsc,10);
  Serial.println(" MHz");

  pfd = getPfd();

  Serial.print("PFD = ");
  Serial.print(pfd , 10);
  Serial.println(" MHz");

  fr = (double) LMX2820_PLL_NUM / (double) LMX2820_PLL_DEN;

  nf = (n + fr);

  vco = pfd * nf;

  Serial.print("N = ");
  Serial.print(nf , 10);
  Serial.print(" ( ");
  Serial.print(LMX2820_PLL_N);
  Serial.print(" + (");
  Serial.print(LMX2820_PLL_NUM);
  Serial.print("/");
  Serial.print(LMX2820_PLL_DEN);
  Serial.println(") )");

  Serial.print("VCO = ");
  Serial.print(vco , 10);
  Serial.println(" MHz");

  if(LMX2820_OUTA_MUX == 2)
    {
      Serial.println("O/P = VCO Doubler x2");
    }
  else if(LMX2820_OUTA_MUX == 1)
    {
      Serial.println("O/P Divider = /1");
    }
  else
    {
      Serial.print("O/P Divider = /");
      Serial.println(2 << (LMX2820_CHDIVA & 0x07));
    }

  fout = vco * outAFactor();

  Serial.print("Output Frequency = ");
  Serial.print(fout , 10);
  Serial.println(" MHz");

  if(chanData[channel].extMult > 1)
    {
      Serial.print("External Multipler = X");
      Serial.println(chanData[channel].extMult);
      Serial.print("Final Multiplied Frequency = ");
      Serial.print(fout * (double) chanData[channel].extMult, 10);
      Serial.println(" MHz");
    }

  //Datasheet limit checks
  if((vco < 5650.0) || (vco > 11300.0))
    {
      Serial.println("WARNING: VCO frequency is outside the 5650 - 11300 MHz datasheet range");
    }
  if((fout < 45.0) || (fout > 22600.0))
    {
      Serial.println("WARNING: Output frequency is outside the 45 - 22600 MHz datasheet range");
    }
  if((pfd < 5.0) || (pfd > maxPfdForMash()))
    {
      Serial.print("WARNING: PFD is outside the 5 - ");
      Serial.print(maxPfdForMash(), 0);
      Serial.print(" MHz datasheet range for MASH_ORDER ");
      Serial.println(LMX2820_MASH_ORDER);
    }
  if(LMX2820_PLL_N < minN(vco))
    {
      Serial.print("WARNING: N = ");
      Serial.print(LMX2820_PLL_N);
      Serial.print(" is below the datasheet minimum of ");
      Serial.print(minN(vco));
      Serial.print(" for this VCO frequency and MASH_ORDER ");
      Serial.print(LMX2820_MASH_ORDER);
      Serial.println(". Reduce the PFD or the MASH order.");
    }
}

double getFrequency(void) override
{
  double pfd;
  double vco;
  double n;
  double nf;
  double fr;

  n = (double) LMX2820_PLL_N;

  pfd = getPfd();

  fr = (double) LMX2820_PLL_NUM / (double) LMX2820_PLL_DEN;

  nf = (n + fr);

  vco = pfd * nf;

  return vco * outAFactor();
}

//Frequency changes write N (R36), numerator (R43, R42) and denominator (R39, R38). These are double buffered,
//so R0 is then written (without FCAL_EN) to make all the new values take effect at the same moment.
void jtShift(uint8_t val) override
{
  static uint8_t lastval;
  static uint32_t lastN;

  if(val == lastval) return;
  lastval = val;

  if(lastN != jtN[val])
   {
    LMX2820FastSendOne(nReg(jtN[val]));
    lastN = jtN[val];
   }

  LMX2820FastSend((43 << 16) | (jtNum[val] & 0xFFFF) ,(42 << 16) | ((jtNum[val] >> 16) & 0xFFFF));
  LMX2820FastSendOne(r0Apply());
}

void fskKey(bool key) override
{
  static bool lastkey;

  if(key == lastkey) return;
  lastkey = key;

  if(key)
    {
      LMX2820FastSendOne(chanData[channel].reg[36]);
      LMX2820FastSend(chanData[channel].reg[43] ,chanData[channel].reg[42]);
      LMX2820FastSend(chanData[channel].reg[39] ,chanData[channel].reg[38]);
    }
  else
    {
      LMX2820FastSendOne(nReg(cwidKeyUpN));
      LMX2820FastSend((43 << 16) | (cwidKeyUpNum & 0xFFFF) ,(42 << 16) | ((cwidKeyUpNum >> 16) & 0xFFFF));
      LMX2820FastSend((39 << 16) | (cwidKeyUpDen & 0xFFFF) ,(38 << 16) | ((cwidKeyUpDen >> 16) & 0xFFFF));
    }
  LMX2820FastSendOne(r0Apply());
}

void extKey(bool key) override
{
  if(key)
    {
      LMX2820FastSendOne(chanData[channel].reg[36]);
      LMX2820FastSend(chanData[channel].reg[43] ,chanData[channel].reg[42]);
      LMX2820FastSend(chanData[channel].reg[39] ,chanData[channel].reg[38]);
    }
  else
    {
      LMX2820FastSendOne(nReg(ExtKeyUpN));
      LMX2820FastSend((43 << 16) | (ExtKeyUpNum & 0xFFFF) ,(42 << 16) | ((ExtKeyUpNum >> 16) & 0xFFFF));
      LMX2820FastSend((39 << 16) | (ExtKeyUpDen & 0xFFFF) ,(38 << 16) | ((ExtKeyUpDen >> 16) & 0xFFFF));
    }
  LMX2820FastSendOne(r0Apply());
}

void saveFskShift(void) override
{
  cwidKeyUpN = LMX2820_PLL_N;
  cwidKeyUpDen = LMX2820_PLL_DEN;
  cwidKeyUpNum = LMX2820_PLL_NUM;
}

void saveKeyShift(void) override
{
  ExtKeyUpN = LMX2820_PLL_N;
  ExtKeyUpDen = LMX2820_PLL_DEN;
  ExtKeyUpNum = LMX2820_PLL_NUM;
}

void saveJt(uint8_t index) override
{
  jtN[index] = LMX2820_PLL_N;
  jtDen[index] = LMX2820_PLL_DEN;
  jtNum[index] = LMX2820_PLL_NUM;
}

//--- RF output power/enable control, used by the touchscreen UI ---
//OUTA_PWR is 0 - 7 (register map R79).
uint8_t getPower(void) override { return LMX2820_OUTA_PWR; }
void setPower(uint8_t p) override
{
  if(p > 7) p = 7;
  LMX2820_OUTA_PWR = p;
  encodeRegs();
  update();
}
bool getOutput(void) override { return !LMX2820_OUTA_PD; }
void enableOutput(bool o) override
{
  digitalWrite(LMX2820CEPin,o);
  LMX2820_OUTA_PD = !o;
  encodeRegs();
  update();
}

};

LMX2820Chip lmx2820Chip;             //the single instance of this chip driver
