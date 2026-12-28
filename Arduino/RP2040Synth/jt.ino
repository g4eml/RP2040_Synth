// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024-2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

//sends a jt encoded message

int jtPointer = 0;
uint32_t jtSymbolTicks = 0;                     //mS since the first symbol of the current message
int jtStartDelay = 1000;                        //mS from the start of the period to the first symbol (WSJT-X standard)
int jtStartTicks = 0;                           //mS remaining before the first symbol of the current message

//short name of a Digi mode, for display
const char* jtModeName(uint8_t mode)
{
  static const char* names[JTMODE_MAX + 1] = {"None", "JT4G", "Q65-15A", "Q65-15B", "Q65-15C", "Q65-30A", "Q65-30B", "Q65-30C", "Q65-30D", "JT65A", "JT65B", "JT65C", "PI4",
                                              "JT4A", "JT4B", "JT4C", "JT4D", "JT4E", "JT4F"};
  if(mode > JTMODE_MAX) return "None";
  return names[mode];
}

bool jtIsJT4(uint8_t mode)
{
  return (mode == JTMODE_JT4G) || ((mode >= JTMODE_JT4A) && (mode <= JTMODE_JT4F));
}

bool jtIsQ65(uint8_t mode)
{
  return (mode >= JTMODE_Q65) && (mode < JTMODE_JT65A);
}

bool jtIsJT65(uint8_t mode)
{
  return (mode >= JTMODE_JT65A) && (mode <= JTMODE_JT65C);
}

//JT4 submode letter 'A' - 'G'
char jt4Submode(uint8_t mode)
{
  if(mode == JTMODE_JT4G) return 'G';
  return 'A' + mode - JTMODE_JT4A;
}

//Digi mode number for JT4 submode letter 'A' - 'G'
uint8_t jt4Mode(char submode)
{
  if(submode == 'G') return JTMODE_JT4G;
  return JTMODE_JT4A + submode - 'A';
}

//true if the mode needs the fine frequency resolution that the jt4Only chips do not have
bool jtModeNeedsFineResolution(uint8_t mode)
{
  return jtIsQ65(mode) || jtIsJT65(mode) || (jtIsJT4(mode) && (mode != JTMODE_JT4G));
}

double jtInit(void)
{
  double nominal = chipGetFrequency();
  double nomf = 0;
  double thisf = 0;
  double worsterr = 0;
  double firstTone = chanData[channel].jtTone1;   //offset of the lowest tone from the nominal carrier in MHz
  int period = 60;                              //Digi mode T/R period in seconds

  switch(chanData[channel].jtMode)
    {
      case 1:                                   //JT4G
      case 13 ... 18:                           //JT4 A-F
      {
      static const uint8_t jt4Multiplier[7] = {1, 2, 4, 9, 18, 36, 72};   //tone spacing multiplier for submodes A - G
      jtEncode.jt4_encode(chanData[channel].jtid , jtBuffer);
      jtSymbolUs = JT4_SYMBOL_US;
      jtNumberOfTones = 4;
      jtToneSpacing = JT4_TONE_SPACING * jt4Multiplier[jt4Submode(chanData[channel].jtMode) - 'A'];
      jtSymbolCount = JT4_SYMBOL_COUNT;
      period = 60;                              //JT4 uses 60 second periods
      jtStartDelay = 1000;                      //WSJT-X starts JT4 1 second into the period
      break;
      }

      case 2 ... 4: //Q65-15
      Q65Encode(chanData[channel].jtid , jtBuffer);
      jtSymbolUs = Q65_15_SYMBOL_US;
      jtNumberOfTones = 65;
      jtToneSpacing = Q65_TONE_SPACING *2;

      if(chanData[channel].jtMode == 3)
       {
        jtToneSpacing = Q65_TONE_SPACING *4;
       }
      if(chanData[channel].jtMode == 4)
       {
        jtToneSpacing = Q65_TONE_SPACING *8;
       }

      jtSymbolCount = Q65_SYMBOL_COUNT;
      period = 15;                              //Q65-15 uses 15 second periods
      jtStartDelay = 500;                       //WSJT-X starts Q65-15 0.5 seconds into the period
      break;

      case 5 ... 8: //Q65-30
      Q65Encode(chanData[channel].jtid , jtBuffer);
      jtSymbolUs = Q65_15_SYMBOL_US *2;
      jtNumberOfTones = 65;
      jtToneSpacing = Q65_TONE_SPACING;

      if(chanData[channel].jtMode == 6)
       {
        jtToneSpacing = Q65_TONE_SPACING *2;
       }
      if(chanData[channel].jtMode == 7)
       {
        jtToneSpacing = Q65_TONE_SPACING *4;
       }
      if(chanData[channel].jtMode == 8)
       {
        jtToneSpacing = Q65_TONE_SPACING *8;
       }

      jtSymbolCount = Q65_SYMBOL_COUNT;
      period = 30;                              //Q65-30 uses 30 second periods
      jtStartDelay = 500;                       //WSJT-X starts Q65-30 0.5 seconds into the period
      break;

      case 9 ... 11: //JT65 A-C
      jtEncode.jt65_encode(chanData[channel].jtid , jtBuffer);   //tone 0 is the sync tone, data tones are 2 - 65
      jtSymbolUs = JT65_SYMBOL_US;
      jtNumberOfTones = 66;
      jtToneSpacing = JT65_TONE_SPACING * (1 << (chanData[channel].jtMode - JTMODE_JT65A));   //A x1, B x2, C x4
      jtSymbolCount = JT65_SYMBOL_COUNT;
      period = 60;                              //JT65 uses 60 second periods
      jtStartDelay = 1000;                      //WSJT-X starts JT65 1 second into the period
      break;

      case 12: //PI4
      PI4Encode(chanData[channel].jtid , jtBuffer);
      jtSymbolUs = PI4_SYMBOL_US;
      jtNumberOfTones = 4;
      jtToneSpacing = PI4_TONE_SPACING;
      jtSymbolCount = PI4_SYMBOL_COUNT;
      firstTone = -0.5 * PI4_TONE_SPACING / 1000000.0;   //the PI4 standard puts the tones at -0.5, 0.5, 1.5 and 2.5 tone spacings from the carrier
      period = 60;                              //PI4 is sent every minute
      jtStartDelay = 0;                         //PI4 starts exactly at the start of the minute
      break;

      default:
      return 0;
    }

  nextjtTime = 0;                               //Digi mode message is scheduled at the start of the period. jtStartDelay sets when the first symbol is sent
  if(chanData[channel].jtMode == JTMODE_PI4)
    {
      //The PI4 standard frame is PI4 at 0 seconds, CW ID at 25 seconds then carrier to the end of the minute.
      chanData[channel].jtInterval = period;
      if(chanData[channel].fskMode & CWIDBIT)
        {
          chanData[channel].cwidInterval = period;     //override CW interval when Digi mode is active
          nextcwidTime = 24;                           //the CW ID starts with 1 second of silence, so keying starts at 25 seconds
        }
    }
  //Without CW ID the Digi mode message is sent every period.
  //With CW ID the Digi mode message and the CW ID are sent in alternate periods.
  else if(chanData[channel].fskMode & CWIDBIT)
    {
      chanData[channel].jtInterval = period * 2;
      chanData[channel].cwidInterval = period * 2;   //override CW interval when Digi mode is active
      nextcwidTime = period;                         //CW ID in the following period (it starts with 1 second of silence)
    }
  else
    {
      chanData[channel].jtInterval = period;
    }

     chipSetFrequency(nominal);
     chipSaveJt(0);                           //save the nominal carrier frequency to JT Index 0
  for(int i = 0;i < jtNumberOfTones;i++)
   {
    nomf = nominal + (firstTone / (double) chanData[channel].extMult) + i * ((jtToneSpacing/1000000.0) / (double) chanData[channel].extMult);
     chipSetFrequency(nomf);
     chipSaveJt(i+1);
     thisf = chipGetFrequency();
     if(abs(thisf - nomf) > worsterr )
     {
       worsterr = abs(thisf - nomf);
     }
   }

   chipSetFrequency(nominal);

  jtPointer = 0;
  jtSymbolTicks = 0;

  return worsterr * (double) chanData[channel].extMult;
}

//abandon any Digi mode message in progress and return to the nominal carrier. The next message starts from the beginning.
void jtAbort(void)
{
  jtActive = false;
  jtPointer = 0;
  jtSymbolTicks = 0;
  chipJtShift(0);
}

//start a Digi mode message. Called at the start of the period; the first symbol is sent jtStartDelay mS later.
void jtStart(void)
{
  jtActive = true;
  jtPointer = 0;
  jtSymbolTicks = 0;
  jtStartTicks = jtStartDelay;
}

//called once every mS
void jtTick(void)
{
  if(!jtActive) return;

  if(jtStartTicks > 0)                                //waiting for the start time
    {
      jtStartTicks--;
      if(jtStartTicks > 0) return;
    }

  //Symbol n starts n * jtSymbolUs after the first symbol, rounded to the nearest mS, so the timing does not drift over the message.
  if(jtSymbolTicks == (jtPointer * jtSymbolUs + 500) / 1000)
    {
      if(jtPointer == jtSymbolCount)
        {
          jtActive = false;
          jtPointer =  0;
          chipJtShift(0);                                 //Reset to nominal carrier frequency
          return;
        }
      chipJtShift(jtBuffer[jtPointer++] +1);
    }
  jtSymbolTicks++;
}
