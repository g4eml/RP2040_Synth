// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

//Chip specific functions for ADF4350 device
//
//Based on ADF4351.ino. Limits and register bits are taken from the Analog Devices ADF4350 datasheet Rev. B (2016).
//
//Differences from the ADF4351 that matter here:
//  Output frequency 137.5 - 4400 MHz. Output divider is 1, 2, 4, 8 or 16 only (no /32 or /64).
//  4/5 prescaler is limited to 3000 MHz (3600 MHz on the ADF4351), so the 8/9 prescaler is selected above 3000 MHz.
//  Register 1 has no phase adjust bit (DB28 must be 0).
//  Register 3 has no band select clock mode, antibacklash pulse width or charge cancellation bits (DB23 - DB21 must be 0).
//  There is no fast band select mode, so the band select clock must be 125 kHz or less (band select divider up to 255).
//
//Key datasheet limits used here:
//  Reference input                  10 - 250 MHz (the program accepts 9 - 251 MHz, the same margin as the ADF4351)
//  Reference doubler                REFin must be 30 MHz or less when the doubler is enabled
//  R counter                        1 - 1023, optional divide by 2 (RDIV2)
//  PFD                              32 MHz maximum
//  VCO                              2200 - 4400 MHz
//  INT                              23 - 65535 with the 4/5 prescaler, 75 - 65535 with the 8/9 prescaler
//  MOD                              2 - 4095, FRAC 0 to MOD - 1
//  Band select clock                PFD / band select divider must be 125 kHz or less
//  RFout = PFD x (INT + FRAC/MOD) / RF divider  (feedback taken from the VCO, FB = 1)

#define ADF4350CEPin 3         //GPO 3 Connect to ADF4350 CE Pin
#define ADF4350MUXPin 4         //GPO 4 Connect to ADF4350 MUX Pin
#define ADF4350LEPin 5         //GPO 5 Connect to ADF4350 LE Pin
#define ADF4350CKPin 6         //GPO 6 Connect to ADF4350 CLK Pin
#define ADF4350DATPin 7         //GPO 7 Connect to ADF4350 DAT Pin

#include "SynthChip.h"

class ADF4350Chip : public SynthChip
{
public:

ADF4350Chip() { name = "ADF4350"; }

//ADF4350 Register bits.
//REG 0
unsigned int ADF4350_INT;
unsigned int ADF4350_FRAC;

//REG 1
bool ADF4350_PR;
unsigned int ADF4350_P;
unsigned int ADF4350_M;

//REG 2
byte ADF4350_NM;
byte ADF4350_MUX;
bool ADF4350_DBR;
bool ADF4350_RDIV2;
unsigned int ADF4350_R;
bool ADF4350_REG4DB;
byte ADF4350_CP;
bool ADF4350_LDF;
bool ADF4350_LDP;
bool ADF4350_PDP;
bool ADF4350_PWDN;
bool ADF4350_TRI;
bool ADF4350_RST;

//REG 3
bool ADF4350_CSR;
byte ADF4350_CDM;
unsigned int ADF4350_CDIV;

//REG 4
bool ADF4350_FB;
byte ADF4350_RFDIV;
byte ADF4350_BS;
bool ADF4350_VCOPD;
bool ADF4350_MTLD;
bool ADF4350_AUXSEL;
bool ADF4350_AUXEN;
byte ADF4350_AUXPWR;
bool ADF4350_RFEN;
byte ADF4350_RFPWR;

//REG 5
byte ADF4350_LD = 1;

void setDefault(void) override
{
  //ADF4350 Register bits. Default settings give output at 435.000 MHz with a 100 MHz reference:
  //PFD = 100 MHz / 10 = 10 MHz, VCO = 10 x 348 = 3480 MHz, RF divider /8, output = 435 MHz.
  //REG 0
  ADF4350_INT = 348;
  ADF4350_FRAC = 0;

  //REG 1
  ADF4350_PR = 1;           //8/9 prescaler as the VCO is above 3000 MHz
  ADF4350_P = 1;            //datasheet recommends a phase word of 1
  ADF4350_M = 2;

  //REG 2
  ADF4350_NM = 0;
  ADF4350_MUX = 6;
  ADF4350_DBR = 0;
  ADF4350_RDIV2 = 0;
  ADF4350_R = 10;
  ADF4350_REG4DB = 0;
  ADF4350_CP = 7;
  ADF4350_LDF = 0;
  ADF4350_LDP = 0;
  ADF4350_PDP = 1;
  ADF4350_PWDN = 0;
  ADF4350_TRI = 0;
  ADF4350_RST = 0;

  //REG 3
  ADF4350_CSR = 0;
  ADF4350_CDM = 0;
  ADF4350_CDIV = 0;

  //REG 4
  ADF4350_FB = 1;
  ADF4350_RFDIV = 3;
  ADF4350_BS = 80;          //10 MHz PFD / 80 = 125 kHz band select clock
  ADF4350_VCOPD = 0;
  ADF4350_MTLD = 0;
  ADF4350_AUXSEL = 0;
  ADF4350_AUXEN = 0;
  ADF4350_AUXPWR = 0;
  ADF4350_RFEN = 1;
  ADF4350_RFPWR = 3;

  //REG 5
  ADF4350_LD = 1;

  //See the note in MAX2870.ino's setDefault() - setFrequency(0) here would
  //hang any non-interactive caller waiting for serial input.
  encodeRegs();
  update();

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
        Serial.println("Enter blank line to exit");
        Serial.println("Valid Parameter Names (See ADF4350 Data Sheet) are:-");
        Serial.println("Reg0 = INT FRAC");
        Serial.println("Reg1 = PR P M");
        Serial.println("Reg2 = NM MUX DBR RDIV2 R REG4DB CP LDF LDP PDP PWDN TRI RST");
        Serial.println("Reg3 = CSR CDM CDIV");
        Serial.println("Reg4 = FB RFDIV BS VCOPD MTLD AUXSEL AUXEN AUXPWR RFEN RFPWR");
        Serial.println("Reg5 = LD");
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

//Reg0
      if(paramUint(param , "INT" , &ADF4350_INT , value , 23 , 65535)) goto handled;
      if(paramUint(param , "FRAC" , &ADF4350_FRAC , value , 0 , 4095)) goto handled;

//REG1
      if(paramBool(param , "PR" , &ADF4350_PR , value)) goto handled;
      if(paramUint(param , "P" , &ADF4350_P , value , 0 , 4095)) goto handled;
      if(paramUint(param , "M" , &ADF4350_M , value , 2 , 4095)) goto handled;

//REG2
      if(paramByte(param , "NM" , &ADF4350_NM, value , 0 , 3)) goto handled;
      if(paramByte(param , "MUX" , &ADF4350_MUX , value , 0 , 7)) goto handled;
      if(paramBool(param , "DBR" , &ADF4350_DBR , value)) goto handled;
      if(paramBool(param , "RDIV2" , &ADF4350_RDIV2 , value)) goto handled;
      if(paramUint(param , "R" , &ADF4350_R , value , 1 , 1023)) goto handled;
      if(paramBool(param , "REG4DB" , &ADF4350_REG4DB , value)) goto handled;
      if(paramByte(param , "CP" , &ADF4350_CP , value , 0 , 15)) goto handled;
      if(paramBool(param , "LDF" , &ADF4350_LDF , value)) goto handled;
      if(paramBool(param , "LDP" , &ADF4350_LDP , value)) goto handled;
      if(paramBool(param , "PDP" , &ADF4350_PDP , value)) goto handled;
      if(paramBool(param , "PWDN" , &ADF4350_PWDN , value)) goto handled;
      if(paramBool(param , "TRI" , &ADF4350_TRI , value)) goto handled;
      if(paramBool(param , "RST" , &ADF4350_RST , value)) goto handled;

//REG3
      if(paramBool(param , "CSR" , &ADF4350_CSR , value)) goto handled;
      if(paramByte(param , "CDM" , &ADF4350_CDM , value , 0 , 2)) goto handled;          //3 is reserved
      if(paramUint(param , "CDIV" , &ADF4350_CDIV , value , 0 , 4095)) goto handled;

//REG4
      if(paramBool(param , "FB" , &ADF4350_FB , value)) goto handled;
      if(paramByte(param , "RFDIV" , &ADF4350_RFDIV , value , 0 , 4)) goto handled;      //ADF4350 maximum is /16
      if(paramByte(param , "BS" , &ADF4350_BS , value , 1 , 255)) goto handled;
      if(paramBool(param , "VCOPD" , &ADF4350_VCOPD , value)) goto handled;
      if(paramBool(param , "MTLD" , &ADF4350_MTLD , value)) goto handled;
      if(paramBool(param , "AUXSEL" , &ADF4350_AUXSEL , value)) goto handled;
      if(paramBool(param , "AUXEN" , &ADF4350_AUXEN , value)) goto handled;
      if(paramByte(param , "AUXPWR" , &ADF4350_AUXPWR , value , 0 , 3)) goto handled;
      if(paramBool(param , "RFEN" , &ADF4350_RFEN , value)) goto handled;
      if(paramByte(param , "RFPWR" , &ADF4350_RFPWR , value , 0 , 3)) goto handled;

//REG5
      if(paramByte(param , "LD" , &ADF4350_LD , value , 0 , 3)) goto handled;


    handled:
    encodeRegs();
    update();

  }
}


void init(void) override
{
  numberOfRegs = 6;                   //number of registers in the current chip type
  numberOfBits = 32;                   //number of bits in each register
  maxPfd = 32.0;                       //datasheet maximum PFD
  minPfd = 0.07;                       //below this the 16 bit INT value would overflow at the top of the VCO range (4400 / 65535)
  maxOsc = 251;                        //datasheet reference input range is 10 - 250 MHz. Deliberately 1 MHz wider each end
  minOsc = 9;                          //to allow a reference oscillator that is slightly low or high in frequency (same as ADF4351).
  jt4Only = true;
  jtDisable = false;
  pinMode(ADF4350CEPin,OUTPUT);
  digitalWrite(ADF4350CEPin,HIGH);
  pinMode(ADF4350LEPin,OUTPUT);
  digitalWrite(ADF4350LEPin,HIGH);
  SPI.setRX(ADF4350MUXPin);
  SPI.setTX(ADF4350DATPin);
  SPI.setSCK(ADF4350CKPin);
  SPI.beginTransaction(SPISettings(40000,MSBFIRST,SPI_MODE0));
  SPI.begin();
}

void ADF4350Send(int32_t val)
{
  int a=(val >> 24) & 0xFF;
  int b=(val >> 16) & 0xFF;
  int c=(val >> 8) & 0xFF;
  int d=val & 0xFF;

  digitalWrite(ADF4350LEPin,LOW);
  delayMicroseconds(10);
  SPI.transfer((byte)a);
  SPI.transfer((byte)b);
  SPI.transfer((byte)c);
  SPI.transfer((byte)d);
  delayMicroseconds(10);
  digitalWrite(ADF4350LEPin,HIGH);
  delayMicroseconds(10);
}


void encodeRegs(void) override
{
  chanData[channel].reg[0] = ((uint32_t) ADF4350_INT << 15) | (ADF4350_FRAC << 3);
  chanData[channel].reg[1] = ((uint32_t) ADF4350_PR << 27) | ((uint32_t) ADF4350_P << 15) | (ADF4350_M << 3) | 1 ;           //DB31 - DB28 reserved = 0
  chanData[channel].reg[2] = ((uint32_t) ADF4350_NM << 29) | ((uint32_t) ADF4350_MUX << 26) | ((uint32_t) ADF4350_DBR << 25) | ((uint32_t) ADF4350_RDIV2 << 24) | ((uint32_t) ADF4350_R << 14) | (ADF4350_REG4DB <<13) | (ADF4350_CP << 9) | (ADF4350_LDF << 8) | (ADF4350_LDP << 7) | (ADF4350_PDP << 6) | (ADF4350_PWDN << 5) | (ADF4350_TRI << 4) | (ADF4350_RST << 3) | 2;
  chanData[channel].reg[3] = ((uint32_t) ADF4350_CSR << 18) | ((uint32_t) ADF4350_CDM << 15) | (ADF4350_CDIV << 3) | 3;        //DB31 - DB19 and DB17 reserved = 0
  chanData[channel].reg[4] = ((uint32_t) ADF4350_FB << 23) | ((uint32_t) ADF4350_RFDIV << 20) | ((uint32_t) ADF4350_BS << 12) | (ADF4350_VCOPD << 11) | (ADF4350_MTLD << 10) | (ADF4350_AUXSEL << 9) | (ADF4350_AUXEN << 8) | (ADF4350_AUXPWR << 6) | (ADF4350_RFEN << 5) | (ADF4350_RFPWR << 3) | 4;
  chanData[channel].reg[5] = ((uint32_t) ADF4350_LD << 22) | (3 << 19) | 5;        //DB20 - DB19 reserved = 1, DB21 reserved = 0
}

void decodeRegs(void) override
{
  ADF4350_INT = (chanData[channel].reg[0] >> 15) & 0xFFFF;
  ADF4350_FRAC = (chanData[channel].reg[0] >> 3) & 0x0FFF;

  ADF4350_PR = (chanData[channel].reg[1] >> 27) & 0x01;
  ADF4350_P = (chanData[channel].reg[1] >> 15) & 0xFFF;
  ADF4350_M = (chanData[channel].reg[1] >> 3) & 0xFFF;

  ADF4350_NM = (chanData[channel].reg[2] >> 29) & 0x03;
  ADF4350_MUX = (chanData[channel].reg[2] >> 26) & 0x07;
  ADF4350_DBR = (chanData[channel].reg[2] >> 25) & 0x01;
  ADF4350_RDIV2 = (chanData[channel].reg[2] >> 24) & 0x01;
  ADF4350_R = (chanData[channel].reg[2] >> 14) & 0x3FF;
  ADF4350_REG4DB = (chanData[channel].reg[2] >> 13) & 0x01;
  ADF4350_CP = (chanData[channel].reg[2] >> 9) & 0x0F;
  ADF4350_LDF = (chanData[channel].reg[2] >> 8) & 0x01;
  ADF4350_LDP = (chanData[channel].reg[2] >> 7) & 0x01;
  ADF4350_PDP = (chanData[channel].reg[2] >> 6) & 0x01;
  ADF4350_PWDN = (chanData[channel].reg[2] >> 5) & 0x01;
  ADF4350_TRI = (chanData[channel].reg[2] >> 4) & 0x01;
  ADF4350_RST = (chanData[channel].reg[2] >> 3) & 0x01;

  ADF4350_CSR = (chanData[channel].reg[3] >> 18) & 0x01;
  ADF4350_CDM = (chanData[channel].reg[3] >> 15) & 0x03;
  ADF4350_CDIV = (chanData[channel].reg[3] >> 3) & 0xFFF;

  ADF4350_FB = (chanData[channel].reg[4] >> 23) & 0x01;
  ADF4350_RFDIV = (chanData[channel].reg[4] >> 20) & 0x07;
  ADF4350_BS = (chanData[channel].reg[4] >> 12) & 0xFF;
  ADF4350_VCOPD = (chanData[channel].reg[4] >> 11) & 0x01;
  ADF4350_MTLD = (chanData[channel].reg[4] >> 10) & 0x01;
  ADF4350_AUXSEL = (chanData[channel].reg[4] >> 9) & 0x01;
  ADF4350_AUXEN = (chanData[channel].reg[4] >> 8) & 0x01;
  ADF4350_AUXPWR = (chanData[channel].reg[4] >> 6) & 0x03;
  ADF4350_RFEN = (chanData[channel].reg[4] >> 5) & 0x01;
  ADF4350_RFPWR = (chanData[channel].reg[4] >> 3) & 0x03;

  ADF4350_LD = (chanData[channel].reg[5] >> 22) & 0x03;

}

//Datasheet initialization sequence: R5, R4, R3, R2, R1, R0
void update(void) override
{
  ADF4350Send(chanData[channel].reg[5]);
  ADF4350Send(chanData[channel].reg[4]);
  ADF4350Send(chanData[channel].reg[3]);
  ADF4350Send(chanData[channel].reg[2]);
  ADF4350Send(chanData[channel].reg[1]);
  ADF4350Send(chanData[channel].reg[0]);
}

//Set the band select clock divider so that the band select clock (PFD / BS) is 125 kHz or less.
//BS is limited to 255, so with a PFD above 31.875 MHz the band select clock is very slightly above 125 kHz.
void setBandSelect(double pfd)
{
  double bs = ceil((pfd / 0.125) - 0.000001);
  if(bs < 1) bs = 1;
  if(bs > 255) bs = 255;
  ADF4350_BS = (byte) bs;
}

//returns true and the R counter value if fin / rpfd is an integer between 1 and 1023
bool findR(double fin, double rpfd, unsigned int* r)
{
  double d = fin / rpfd;
  double dr = floor(d + 0.5);
  if(fabs(dr - d) > 0.000001) return false;            //not an integer division
  if((dr < 1.0) || (dr > 1023.0)) return false;        //10 bit R counter
  *r = (unsigned int) dr;
  return true;
}

double calcPfd(double rpfd) override
{
  unsigned int r = 1;
  bool dub = 0;
  bool div = 0;

  //first try a simple division...
  if(findR(refOsc, rpfd, &r)) goto done;

  //next try using the doubler. The datasheet limits REFin to 30 MHz when the doubler is enabled.
  if(refOsc <= 30.0)
    {
      dub = 1;
      if(findR(refOsc * 2.0, rpfd, &r)) goto done;
      dub = 0;
    }

  //finally try the divide by 2 after the R counter. This extends the range when R would exceed 1023.
  div = 1;
  if(findR(refOsc / 2.0, rpfd, &r)) goto done;
  div = 0;

  Serial.print("Unable to achieve a PFD of ");
  Serial.print(rpfd, 6);
  Serial.print(" MHz With a Ref Oscillator of ");
  Serial.print(refOsc, 6);
  Serial.println(" MHz within the ADF4350 datasheet limits");
  Serial.println("PFD has not been changed");

  return getPfd();

  done:
  ADF4350_R = r;
  ADF4350_DBR = dub;
  ADF4350_RDIV2 = div;
  rpfd = getPfd();
  setBandSelect(rpfd);

  Serial.print("PFD changed to ");
  Serial.print(rpfd , 6);
  Serial.println(" MHz");
  return rpfd;
}


double getPfd(void) override
{
  double pfd = refOsc;
  double r = (double) ADF4350_R;
  if(r < 1) r = 1;
  if(ADF4350_DBR == 1) pfd = pfd * 2.0;
  pfd = pfd / r;
  if (ADF4350_RDIV2 == 1) pfd = pfd / 2.0;
  return pfd;
}

void setFrequency(double direct) override
{
  bool freqOK = false;
  double freq;
  double pfd;
  double n;
  double part;
  double err;
  int nom;
  int den;
  int bestnom;
  int bestden;

  pfd = getPfd();

  freqOK = false;
  if(direct ==0)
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

      if((freq >= 137.5) && (freq <= 4400.000))
        {
          freqOK = true;
        }
      else
        {
          Serial.println("Synthesiser Frequency must be between 137.5 and 4400 MHz");
        }
    }
   }
   else
   {
    freq = direct;
   }

//Calculate the required output divider (ADF4350 maximum is /16)
  if(freq >= 2200.000)  ADF4350_RFDIV = 0;
  if((freq >= 1100.000) && (freq < 2200.000))  ADF4350_RFDIV = 1;
  if((freq >= 550.000) && (freq < 1100.000))  ADF4350_RFDIV = 2;
  if((freq >= 275.000) && (freq < 550.000))  ADF4350_RFDIV = 3;
  if(freq < 275.000)  ADF4350_RFDIV = 4;


//adjust the frequency to allow for the output division
  freq = freq * (1 << ADF4350_RFDIV);

  n = freq / pfd;

  if(n >= 65536.0)
    {
      Serial.println("Frequency can not be set. INT would exceed its maximum of 65535. Increase the PFD.");
      return;
    }

//The 4/5 prescaler is limited to 3000 MHz, above this the 8/9 prescaler must be used (feedback is from the VCO, FB = 1)
  ADF4350_PR = (freq > 3000.0) ? 1 : 0;

  ADF4350_INT = (unsigned int) n;
  n = n - (unsigned int) n;

  //n now has the desired fractional part. Now we need to work put the best f/d to acheive this
   err = 1.0;
   bestnom = 0;
   bestden = 2;

     for(den = 2; den <= 4095 ; den++)
     {
      nom = int((den * n) + 0.5);                      //nearest numerator for this denominator
      if((nom < 1) || (nom >= den)) continue;          //FRAC must be 1 to MOD - 1 here (whole numbers are checked below)

      part = (double) nom / (double) den;
      if(fabs(part-n) < 0.0000000001)
        {
          bestnom = nom;
          bestden = den;
          err = 0;
          goto done;
        }
      if(fabs((part - n)) < err)
        {
            bestnom = nom;
            bestden = den;
            err = fabs(part - n);
        }
     }

  done:
//FRAC must be less than MOD. Also check whether the nearest whole number (FRAC = 0 on INT or INT + 1) is closer.
  if((bestnom >= bestden) || (((1.0 - n) < err) && ((1.0 - n) < n)))
    {
      ADF4350_INT = ADF4350_INT + 1;                   //INT + 1 with FRAC = 0 is the closest
      bestnom = 0;
      bestden = 2;
    }
  else if(n < err)
    {
      bestnom = 0;                                     //INT with FRAC = 0 is the closest
      bestden = 2;
    }

//program the fraction division
  ADF4350_M = bestden;
  ADF4350_FRAC = bestnom;
  if(ADF4350_P >= ADF4350_M) ADF4350_P = 1;            //phase word must be less than MOD
  setBandSelect(pfd);

  encodeRegs();
}


void calcFreq(void) override
{
  double pfd;
  double vco;
  double n;
  double m;
  double f;
  double nf;

  uint8_t diva;

  diva = 1 << ADF4350_RFDIV;

  n = (double) ADF4350_INT;
  m = (double) ADF4350_M;
  f = (double) ADF4350_FRAC;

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

  if(ADF4350_FB == 1)
    {
      nf = n + (f/m);
    }
  else
    {
      nf = (n + (f / m)) * diva;
    }


  vco = pfd * nf;

  Serial.print("N = ");
  Serial.print(nf , 10);
  Serial.print(" ( ");
  Serial.print(int(n));
  Serial.print(" + (");
  Serial.print(int(f));
  Serial.print("/");
  Serial.print(int(m));
  Serial.println(") )");;

  Serial.print("VCO = ");
  Serial.print(vco , 10);
  Serial.println(" MHz");

  Serial.print("O/P Divider = /");
  Serial.println(diva);

  Serial.print("Output Frequency = ");
  Serial.print(vco / diva , 10);
  Serial.println(" MHz");

  if(chanData[channel].extMult > 1)
    {
      Serial.print("External Multipler = X");
      Serial.println(chanData[channel].extMult);
      Serial.print("Final Multiplied Frequency = ");
      Serial.print((vco / diva) * (double) chanData[channel].extMult, 10);
      Serial.println(" MHz");
    }

  //Datasheet limit checks
  if((vco < 2200.0) || (vco > 4400.0))
    {
      Serial.println("WARNING: VCO frequency is outside the 2200 - 4400 MHz datasheet range");
    }
  if(pfd > 32.0)
    {
      Serial.println("WARNING: PFD is above the 32 MHz datasheet maximum");
    }
  if((ADF4350_DBR == 1) && (refOsc > 30.0))
    {
      Serial.println("WARNING: The reference doubler is enabled with a reference above the 30 MHz datasheet maximum");
    }
  if(ADF4350_INT < (ADF4350_PR ? 75 : 23))
    {
      Serial.print("WARNING: INT is below the datasheet minimum of ");
      Serial.print(ADF4350_PR ? 75 : 23);
      Serial.println(" for this prescaler. Reduce the PFD.");
    }
  if((ADF4350_PR == 0) && (ADF4350_FB == 1) && (vco > 3000.0))
    {
      Serial.println("WARNING: The 4/5 prescaler is limited to 3000 MHz. Set PR = 1.");
    }
}

double getFrequency(void) override
{
  double pfd;
  double vco;
  double n;
  double m;
  double f;
  double nf;

  uint8_t diva;

  diva = 1 << ADF4350_RFDIV;

  n = (double) ADF4350_INT;
  m = (double) ADF4350_M;
  f = (double) ADF4350_FRAC;

  pfd = getPfd();

  if(ADF4350_FB == 1)
    {
      nf = n + (f/m);
    }
  else
    {
      nf = (n + (f / m)) * diva;
    }

  vco = pfd * nf;

  return vco / diva;
}

  void jtShift(uint8_t val) override
{
  static uint8_t lastval;

  if(val == lastval) return;
  lastval = val;

  ADF4350Send((chanData[channel].reg[1] & 0xFFFF8007) | (jtDen[val] << 3));
  ADF4350Send((chanData[channel].reg[0] & 0x80000007) | (jtN[val] << 15) | (jtNum[val] <<3));
}


  void fskKey(bool key) override
{
  static bool lastkey;

  if(key == lastkey) return;
  lastkey = key;

  if(key)
    {
      ADF4350Send(chanData[channel].reg[1]);
      ADF4350Send(chanData[channel].reg[0]);
    }
  else
    {
     ADF4350Send((chanData[channel].reg[1] & 0xFFFF8007) | (cwidKeyUpDen << 3));
     ADF4350Send((chanData[channel].reg[0] & 0x80000007) | (cwidKeyUpN << 15) | (cwidKeyUpNum <<3));
    }
}

void extKey(bool key) override
{
  if(key)
    {
      ADF4350Send(chanData[channel].reg[1]);
      ADF4350Send(chanData[channel].reg[0]);
    }
  else
    {
     ADF4350Send((chanData[channel].reg[1] & 0xFFFF8007) | (ExtKeyUpDen << 3));
     ADF4350Send((chanData[channel].reg[0] & 0x80000007) | (ExtKeyUpN << 15) | (ExtKeyUpNum <<3));
    }
}

void saveFskShift(void) override
{
  cwidKeyUpN = ADF4350_INT;
  cwidKeyUpDen = ADF4350_M;
  cwidKeyUpNum = ADF4350_FRAC;
}

void saveKeyShift(void) override
{
  ExtKeyUpN = ADF4350_INT;
  ExtKeyUpDen = ADF4350_M;
  ExtKeyUpNum = ADF4350_FRAC;
}

void saveJt(uint8_t index) override
{
  jtN[index] = ADF4350_INT;
  jtDen[index] = ADF4350_M;
  jtNum[index] = ADF4350_FRAC;
}

//--- RF output power/enable control, used by the touchscreen UI ---
uint8_t getPower(void) override { return ADF4350_RFPWR; }
void setPower(uint8_t p) override
{
  if(p>3) p=3;
  ADF4350_RFPWR = p;
  encodeRegs();
  update();
}
bool getOutput(void) override { return ADF4350_RFEN; }
void enableOutput(bool o) override
{
  ADF4350_RFEN = o;
  encodeRegs();
  update();
}

};

ADF4350Chip adf4350Chip;             //the single instance of this chip driver
