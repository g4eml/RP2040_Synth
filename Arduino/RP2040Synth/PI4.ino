// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

//PI4 encoder. Follows the PI4 specification by Bo Hansen OZ2M and Klaus von der Heide DJ5HG at https://rudius.net/oz2m/ngnb/pi4_.htm
//The message is 8 characters from the set 0-9 A-Z space and /. Shorter messages are padded with spaces.

static const uint8_t pi4SyncVector[PI4_SYMBOL_COUNT] =
{
  0,0,1,0,0,1,1,1,1,0,1,0,1,0,1,0,0,1,0,0,0,1,0,0,0,1,1,0,0,1,
  1,1,1,0,0,1,1,1,1,1,0,0,1,1,0,1,1,1,1,0,1,0,1,1,0,1,1,0,1,0,
  0,0,0,0,1,1,1,1,1,0,1,0,1,0,0,0,0,0,1,1,1,1,1,0,1,0,0,1,0,0,
  1,0,1,0,0,0,0,1,0,0,1,1,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,1,1,1,
  0,1,1,1,0,1,1,0,1,0,1,0,1,0,0,0,0,1,1,1,0,0,0,0,1,1
};

//value of a character in the PI4 alphabet "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /"
uint8_t pi4CharValue(char c)
{
  if((c >= '0') && (c <= '9')) return c - '0';
  if((c >= 'a') && (c <= 'z')) c = c - 'a' + 'A';
  if((c >= 'A') && (c <= 'Z')) return c - 'A' + 10;
  if(c == '/') return 37;
  return 36;                                    //space, also used for any character not in the PI4 alphabet
}

uint8_t pi4Parity(uint32_t v)
{
  v ^= v >> 16;
  v ^= v >> 8;
  v ^= v >> 4;
  v ^= v >> 2;
  v ^= v >> 1;
  return v & 1;
}

//encode message into PI4_SYMBOL_COUNT symbols, each with a value of 0 - 3
void PI4Encode(const char *message, uint8_t *symbols)
{
  //Source encoding. 8 characters of base 38 fit in 42 bits.
  uint64_t source = 0;
  bool ended = false;
  for(int i = 0; i < 8; i++)
    {
      if(message[i] == 0) ended = true;
      source = source * 38 + pi4CharValue(ended ? ' ' : message[i]);
    }

  //Convolutional encoding. K=32 r=1/2, the 42 bits MSB first followed by 31 zero bits to flush the register.
  uint8_t conv[PI4_SYMBOL_COUNT];
  uint32_t reg = 0;
  int k = 0;
  for(int j = 0; j < 73; j++)
    {
      uint32_t bit = (j < 42) ? (uint32_t)((source >> (41 - j)) & 1) : 0;
      reg = (reg << 1) | bit;
      conv[k++] = pi4Parity(reg & 0xF2D05351);
      conv[k++] = pi4Parity(reg & 0xE4613C47);
    }

  //Bit reversal interleaving, merged with the sync vector. symbol = sync + 2 * data
  int p = 0;
  for(int i = 0; (i < 256) && (p < PI4_SYMBOL_COUNT); i++)
    {
      uint8_t r = 0;
      for(int b = 0; b < 8; b++)
        {
          if(i & (1 << b)) r |= 0x80 >> b;
        }
      if(r < PI4_SYMBOL_COUNT)
        {
          symbols[r] = pi4SyncVector[r] + 2 * conv[p++];
        }
    }
}
