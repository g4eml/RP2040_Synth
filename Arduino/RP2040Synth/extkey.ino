// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024-2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

void keyInit(void)
{
  lastKeyState = 1;
// calculate the required f/d value for the External Key FSK Offset
  double nominal = chipGetFrequency();
  chipSetFrequency(nominal + (double) chanData[channel].keyShift / (double) chanData[channel].extMult);
  chipSaveKeyShift();
  chipSetFrequency(nominal); 
}

void keyTick(void)
{
  if((!jtActive)&&(!cwidActive))                //dont allow external keying during idents. 
  {
    bool keyState = digitalRead(EXTKEYPin);
    if(lastKeyState != keyState)
    {
      chipExtKey(keyState);
      lastKeyState = keyState;
    }
  }

}
