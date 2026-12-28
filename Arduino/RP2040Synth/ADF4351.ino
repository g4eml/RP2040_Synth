// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024-2026 Colin Durbridge G4EML
// Part of RP2040Synth. Free software with NO WARRANTY, see the LICENSE file for details.

//Chip specific functions for ADF4351 device

#define ADF4351CEPin 3         //GPO 3 Connect to ADf4351 CE Pin
#define ADF4351MUXPin 4         //GPO 4 Connect to ADF4351 MUX Pin
#define ADF4351LEPin 5         //GPO 5 Connect to ADF4351 LE Pin
#define ADF4351CKPin 6         //GPO 6 Connect to ADF4351 CLK Pin
#define ADF4351DATPin 7         //GPO 7 Connect to ADF4351 DAT Pin

#include "SynthChip.h"

class ADF4351Chip : public SynthChip
{
public:

ADF4351Chip() { name = "ADF4351"; }

//ADF4351 Register bits.
//REG 0
unsigned int ADF4351_INT;
unsigned int ADF4351_FRAC;

//REG 1
bool ADF4351_PH;
bool ADF4351_PR;
unsigned int ADF4351_P;
unsigned int ADF4351_M;

//REG 2
byte ADF4351_NM;
byte ADF4351_MUX;
bool ADF4351_DBR;
bool ADF4351_RDIV2;
unsigned int ADF4351_R;
bool ADF4351_REG4DB;
byte ADF4351_CP;
bool ADF4351_LDF;
bool ADF4351_LDP;
bool ADF4351_PDP;
bool ADF4351_PWDN;
bool ADF4351_TRI;
bool ADF4351_RST;

//REG 3
bool ADF4351_BSM;
bool ADF4351_ABP;
bool ADF4351_CC;
bool ADF4351_CSR;
byte ADF4351_CDM;
unsigned int ADF4351_CDIV;

//REG 4
bool ADF4351_FB;
byte ADF4351_RFDIV;
byte ADF4351_BS;
bool ADF4351_VCOPD;
bool ADF4351_MTLD;
bool ADF4351_AUXSEL;
bool ADF4351_AUXEN;
byte ADF4351_AUXPWR;
bool ADF4351_RFEN;
byte ADF4351_RFPWR;

//REG 5
byte ADF4351_LD = 1;

void setDefault(void) override
{
  //ADF4351 Register bits. Default settings give output at 435.000 MHz with a 100 MHz reference:
  //PFD = 100 MHz / 10 = 10 MHz, VCO = 10 x 348 = 3480 MHz, RF divider /8, output = 435 MHz.
  //REG 0
  ADF4351_INT = 348;
  ADF4351_FRAC = 0;

  //REG 1
  ADF4351_PH = 0;
  ADF4351_PR = 0;
  ADF4351_P = 1;
  ADF4351_M = 2;

  //REG 2
  ADF4351_NM = 0;
  ADF4351_MUX = 6;
  ADF4351_DBR = 0;
  ADF4351_RDIV2 = 0;
  ADF4351_R = 10;
  ADF4351_REG4DB = 0;
  ADF4351_CP = 7;
  ADF4351_LDF = 0;
  ADF4351_LDP = 0;
  ADF4351_PDP = 1;
  ADF4351_PWDN = 0;
  ADF4351_TRI = 0;
  ADF4351_RST = 0;

  //REG 3
  ADF4351_BSM = 1;
  ADF4351_ABP = 0;
  ADF4351_CC = 0;
  ADF4351_CSR = 0;
  ADF4351_CDM = 0;
  ADF4351_CDIV = 0;

  //REG 4
  ADF4351_FB = 1;
  ADF4351_RFDIV = 3;
  ADF4351_BS = 80;
  ADF4351_VCOPD = 0;
  ADF4351_MTLD = 0;
  ADF4351_AUXSEL = 0;
  ADF4351_AUXEN = 0;
  ADF4351_AUXPWR = 0;
  ADF4351_RFEN = 1;
  ADF4351_RFPWR = 3;

  //REG 5
  ADF4351_LD = 1;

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
        Serial.println("Valid Parameter Names (See ADF4351 Data Sheet) are:-");
        Serial.println("Reg0 = INT FRAC");
        Serial.println("Reg1 = PH PR P M"); 
        Serial.println("Reg2 = NM MUX DBR RDIV2 R REG4DB CP LDF LDP PDP PWDN TRI RST"); 
        Serial.println("Reg3 = BSM ABP CC CSR CDM CDIV");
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
      if(paramUint(param , "INT" , &ADF4351_INT , value , 23 , 65535)) goto handled;
      if(paramUint(param , "FRAC" , &ADF4351_FRAC , value , 0 , 4095)) goto handled;

//REG1
      if(paramBool(param , "PH" , &ADF4351_PH , value)) goto handled;
      if(paramBool(param , "PR" , &ADF4351_PR , value)) goto handled;
      if(paramUint(param , "P" , &ADF4351_P , value , 0 , 4095)) goto handled;
      if(paramUint(param , "M" , &ADF4351_M , value , 2 , 4095)) goto handled;

//REG2
      if(paramByte(param , "NM" , &ADF4351_NM, value , 0 , 3)) goto handled;
      if(paramByte(param , "MUX" , &ADF4351_MUX , value , 0 , 7)) goto handled;
      if(paramBool(param , "DBR" , &ADF4351_DBR , value)) goto handled;
      if(paramBool(param , "RDIV2" , &ADF4351_RDIV2 , value)) goto handled;
      if(paramUint(param , "R" , &ADF4351_R , value , 1 , 1023)) goto handled;
      if(paramBool(param , "REG4DB" , &ADF4351_REG4DB , value)) goto handled;
      if(paramByte(param , "CP" , &ADF4351_CP , value , 0 , 15)) goto handled;
      if(paramBool(param , "LDF" , &ADF4351_LDF , value)) goto handled;
      if(paramBool(param , "LDP" , &ADF4351_LDP , value)) goto handled;
      if(paramBool(param , "PDP" , &ADF4351_PDP , value)) goto handled;
      if(paramBool(param , "PWDN" , &ADF4351_PWDN , value)) goto handled;
      if(paramBool(param , "TRI" , &ADF4351_TRI , value)) goto handled;
      if(paramBool(param , "RST" , &ADF4351_RST , value)) goto handled;

//REG3
      if(paramBool(param , "BSM" , &ADF4351_BSM , value)) goto handled;
      if(paramBool(param , "ABP" , &ADF4351_ABP , value)) goto handled;
      if(paramBool(param , "CC" , &ADF4351_CC , value)) goto handled;
      if(paramBool(param , "CSR" , &ADF4351_CSR , value)) goto handled;
      if(paramByte(param , "CDM" , &ADF4351_CDM , value , 0 , 3)) goto handled;
      if(paramUint(param , "CDIV" , &ADF4351_CDIV , value , 0 , 4095)) goto handled;

//REG4
      if(paramBool(param , "FB" , &ADF4351_FB , value)) goto handled;
      if(paramByte(param , "RFDIV" , &ADF4351_RFDIV , value , 0 , 6)) goto handled;
      if(paramByte(param , "BS" , &ADF4351_BS , value , 1 , 255)) goto handled;
      if(paramBool(param , "VCOPD" , &ADF4351_VCOPD , value)) goto handled;
      if(paramBool(param , "MTLD" , &ADF4351_MTLD , value)) goto handled;
      if(paramBool(param , "AUXSEL" , &ADF4351_AUXSEL , value)) goto handled;
      if(paramBool(param , "AUXEN" , &ADF4351_AUXEN , value)) goto handled;
      if(paramByte(param , "AUXPWR" , &ADF4351_AUXPWR , value , 0 , 3)) goto handled;
      if(paramBool(param , "RFEN" , &ADF4351_RFEN , value)) goto handled;
      if(paramByte(param , "RFPWR" , &ADF4351_RFPWR , value , 0 , 3)) goto handled;

//REG5
      if(paramByte(param , "LD" , &ADF4351_LD , value , 0 , 3)) goto handled;


    handled:
    encodeRegs();
    update();

  }
}


void init(void) override
{
  numberOfRegs = 6;                   //number of registers in the current chip type
  numberOfBits = 32;                   //number of bits in each register
  maxPfd = 32.0;                       //datasheet maximum PFD in fractional-N mode
  minPfd = 0;
  maxOsc = 251;
  minOsc = 9;
  jt4Only = true;
  jtDisable = false;
  pinMode(ADF4351CEPin,OUTPUT);
  digitalWrite(ADF4351CEPin,HIGH); 
  pinMode(ADF4351LEPin,OUTPUT);
  digitalWrite(ADF4351LEPin,HIGH);
  SPI.setRX(ADF4351MUXPin);
  SPI.setTX(ADF4351DATPin);
  SPI.setSCK(ADF4351CKPin);
  SPI.beginTransaction(SPISettings(40000,MSBFIRST,SPI_MODE0));
  SPI.begin();
}

void ADF4351Send(int32_t val)
{
  int a=(val >> 24) & 0xFF;
  int b=(val >> 16) & 0xFF;
  int c=(val >> 8) & 0xFF;
  int d=val & 0xFF;
  
  digitalWrite(ADF4351LEPin,LOW);
  delayMicroseconds(10);
  SPI.transfer((byte)a);
  SPI.transfer((byte)b);
  SPI.transfer((byte)c);
  SPI.transfer((byte)d);
  delayMicroseconds(10);
  digitalWrite(ADF4351LEPin,HIGH);
  delayMicroseconds(10);  
}


void encodeRegs(void) override
{
  chanData[channel].reg[0] = (ADF4351_INT << 15) | (ADF4351_FRAC << 3);
  chanData[channel].reg[1] = (ADF4351_PH << 28) | (ADF4351_PR << 27) | (ADF4351_P << 15) | (ADF4351_M << 3) | 1 ;
  chanData[channel].reg[2] = (ADF4351_NM << 29) | (ADF4351_MUX << 26) | (ADF4351_DBR << 25) | (ADF4351_RDIV2 << 24) | (ADF4351_R << 14) | (ADF4351_REG4DB <<13) | (ADF4351_CP << 9) | (ADF4351_LDF << 8) | (ADF4351_LDP << 7) | (ADF4351_PDP << 6) | (ADF4351_PWDN << 5) | (ADF4351_TRI << 4) | (ADF4351_RST << 3) | 2;
  chanData[channel].reg[3] = (ADF4351_BSM << 23) | (ADF4351_ABP << 22) | (ADF4351_CC << 21) | (ADF4351_CSR << 18) | (ADF4351_CDM << 15) | (ADF4351_CDIV << 3) | 3;
  chanData[channel].reg[4] = (ADF4351_FB << 23) | (ADF4351_RFDIV << 20) | (ADF4351_BS << 12) | (ADF4351_VCOPD << 11) | (ADF4351_MTLD << 10) | (ADF4351_AUXSEL << 9) | (ADF4351_AUXEN << 8) | (ADF4351_AUXPWR << 6) | (ADF4351_RFEN << 5) | (ADF4351_RFPWR << 3) | 4;
  chanData[channel].reg[5] = (ADF4351_LD << 22) | (3 << 19) | 5; 
}

void decodeRegs(void) override
{
  ADF4351_INT = (chanData[channel].reg[0] >> 15) & 0xFFFF;
  ADF4351_FRAC = (chanData[channel].reg[0] >> 3) & 0x0FFF;

  ADF4351_PH = (chanData[channel].reg[1] >> 28) & 0x01;
  ADF4351_PR = (chanData[channel].reg[1] >> 27) & 0x01;
  ADF4351_P = (chanData[channel].reg[1] >> 15) & 0xFFF; 
  ADF4351_M = (chanData[channel].reg[1] >> 3) & 0xFFF;

  ADF4351_NM = (chanData[channel].reg[2] >> 29) & 0x03;
  ADF4351_MUX = (chanData[channel].reg[2] >> 26) & 0x07;
  ADF4351_DBR = (chanData[channel].reg[2] >> 25) & 0x01;
  ADF4351_RDIV2 = (chanData[channel].reg[2] >> 24) & 0x01;
  ADF4351_R = (chanData[channel].reg[2] >> 14) & 0x3FF;
  ADF4351_REG4DB = (chanData[channel].reg[2] >> 13) & 0x01;
  ADF4351_CP = (chanData[channel].reg[2] >> 9) & 0x0F;
  ADF4351_LDF = (chanData[channel].reg[2] >> 8) & 0x01;
  ADF4351_LDP = (chanData[channel].reg[2] >> 7) & 0x01;
  ADF4351_PDP = (chanData[channel].reg[2] >> 6) & 0x01;
  ADF4351_PWDN = (chanData[channel].reg[2] >> 5) & 0x01;
  ADF4351_TRI = (chanData[channel].reg[2] >> 4) & 0x01;
  ADF4351_RST = (chanData[channel].reg[2] >> 3) & 0x01;

  ADF4351_BSM = (chanData[channel].reg[3] >> 23) & 0x01;
  ADF4351_ABP = (chanData[channel].reg[3] >> 22) & 0x01;
  ADF4351_CC = (chanData[channel].reg[3] >> 21) & 0x01;
  ADF4351_CSR = (chanData[channel].reg[3] >> 18) & 0x01;
  ADF4351_CDM = (chanData[channel].reg[3] >> 15) & 0x03;
  ADF4351_CDIV = (chanData[channel].reg[3] >> 3) & 0xFFF;

  ADF4351_FB = (chanData[channel].reg[4] >> 23) & 0x01;
  ADF4351_RFDIV = (chanData[channel].reg[4] >> 20) & 0x07;
  ADF4351_BS = (chanData[channel].reg[4] >> 12) & 0xFF;
  ADF4351_VCOPD = (chanData[channel].reg[4] >> 11) & 0x01;
  ADF4351_MTLD = (chanData[channel].reg[4] >> 10) & 0x01;
  ADF4351_AUXSEL = (chanData[channel].reg[4] >> 9) & 0x01;
  ADF4351_AUXEN = (chanData[channel].reg[4] >> 8) & 0x01;
  ADF4351_AUXPWR = (chanData[channel].reg[4] >> 6) & 0x03;
  ADF4351_RFEN = (chanData[channel].reg[4] >> 5) & 0x01;
  ADF4351_RFPWR = (chanData[channel].reg[4] >> 3) & 0x03;

  ADF4351_LD = (chanData[channel].reg[5] >> 22) & 0x03;

}

void update(void) override
{
  ADF4351Send(chanData[channel].reg[5]);
  ADF4351Send(chanData[channel].reg[4]);
  ADF4351Send(chanData[channel].reg[3]);
  ADF4351Send(chanData[channel].reg[2]);
  ADF4351Send(chanData[channel].reg[1]);
  ADF4351Send(chanData[channel].reg[0]);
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
  Serial.println(" MHz within the ADF4351 datasheet limits");
  Serial.println("PFD has not been changed");
  
  return getPfd();

  done:
  ADF4351_R = r;
  ADF4351_DBR = dub;
  ADF4351_RDIV2 = div;
  rpfd = getPfd();

  Serial.print("PFD changed to ");
  Serial.print(rpfd , 6);
  Serial.println(" MHz");
  return rpfd;
}


double getPfd(void) override
{
  double pfd = refOsc;
  double r = (double) ADF4351_R; 
  if(ADF4351_DBR == 1) pfd = pfd * 2.0;
  pfd = pfd / r;
  if (ADF4351_RDIV2 == 1) pfd = pfd / 2.0;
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

      if((freq > 34.375) && (freq <= 4500.000))
        {
          freqOK = true;
        }
      else
        {
          Serial.println("Synthesiser Frequency must be between 34.375 and 4500 MHz");
        }
    }
   }
   else
   {
    freq = direct;
   }

//Calculate the required output divider
  if(freq >= 2200.000)  ADF4351_RFDIV = 0;
  if((freq >= 1100.000) && (freq < 2200.000))  ADF4351_RFDIV = 1;
  if((freq >= 550.000) && (freq < 1100.000))  ADF4351_RFDIV = 2;
  if((freq >= 275.000) && (freq < 550.000))  ADF4351_RFDIV = 3; 
  if((freq >= 137.500) && (freq < 275.000))  ADF4351_RFDIV = 4;
  if((freq >= 68.750) && (freq < 137.500))  ADF4351_RFDIV = 5;
  if((freq >= 34.375) && (freq < 68.750))  ADF4351_RFDIV = 6;
  

//adjust the frequency to allow for the output division
  freq = freq * (1 << ADF4351_RFDIV);

  n = freq / pfd;

  if(n >= 65536.0)
    {
      Serial.println("Frequency can not be set. INT would exceed its maximum of 65535. Increase the PFD.");
      return;
    }

//The 4/5 prescaler is limited to 3600 MHz, above this the 8/9 prescaler must be used (feedback is from the VCO, FB = 1)
  ADF4351_PR = (freq > 3600.0) ? 1 : 0;

  ADF4351_INT = (unsigned int) n;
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
      ADF4351_INT = ADF4351_INT + 1;                   //INT + 1 with FRAC = 0 is the closest
      bestnom = 0;
      bestden = 2;
    }
  else if(n < err)
    {
      bestnom = 0;                                     //INT with FRAC = 0 is the closest
      bestden = 2;
    }

//program the fraction division
  ADF4351_M = bestden;
  ADF4351_FRAC = bestnom;
  if(ADF4351_P >= ADF4351_M) ADF4351_P = 1;            //phase word must be less than MOD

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

  diva = 1 << ADF4351_RFDIV;

  n = (double) ADF4351_INT;
  m = (double) ADF4351_M;
  f = (double) ADF4351_FRAC;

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

  if(ADF4351_FB == 1)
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

  diva = 1 << ADF4351_RFDIV;

  n = (double) ADF4351_INT;
  m = (double) ADF4351_M;
  f = (double) ADF4351_FRAC;

  pfd = getPfd();

  if(ADF4351_FB == 1)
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

  ADF4351Send((chanData[channel].reg[1] & 0xFFFF8007) | (jtDen[val] << 3));
  ADF4351Send((chanData[channel].reg[0] & 0x80000007) | (jtN[val] << 15) | (jtNum[val] <<3));
}


  void fskKey(bool key) override
{
  static bool lastkey;
  
  if(key == lastkey) return;
  lastkey = key;

  if(key)
    {
      ADF4351Send(chanData[channel].reg[1]);
      ADF4351Send(chanData[channel].reg[0]);
    }
  else
    {
     ADF4351Send((chanData[channel].reg[1] & 0xFFFF8007) | (cwidKeyUpDen << 3));
     ADF4351Send((chanData[channel].reg[0] & 0x80000007) | (cwidKeyUpN << 15) | (cwidKeyUpNum <<3));
    }
}

void extKey(bool key) override
{
  if(key)
    {
      ADF4351Send(chanData[channel].reg[1]);
      ADF4351Send(chanData[channel].reg[0]);
    }
  else
    {
     ADF4351Send((chanData[channel].reg[1] & 0xFFFF8007) | (ExtKeyUpDen << 3));
     ADF4351Send((chanData[channel].reg[0] & 0x80000007) | (ExtKeyUpN << 15) | (ExtKeyUpNum <<3));
    }
}

void saveFskShift(void) override
{
  cwidKeyUpN = ADF4351_INT;
  cwidKeyUpDen = ADF4351_M;
  cwidKeyUpNum = ADF4351_FRAC;
}

void saveKeyShift(void) override
{
  ExtKeyUpN = ADF4351_INT;
  ExtKeyUpDen = ADF4351_M;
  ExtKeyUpNum = ADF4351_FRAC;
}

void saveJt(uint8_t index) override
{
  jtN[index] = ADF4351_INT;
  jtDen[index] = ADF4351_M;
  jtNum[index] = ADF4351_FRAC;
}

//--- RF output power/enable control, used by the touchscreen UI ---
uint8_t getPower(void) override { return ADF4351_RFPWR; }
void setPower(uint8_t p) override
{
  if(p>3) p=3;
  ADF4351_RFPWR = p;
  encodeRegs();
  update();
}
bool getOutput(void) override { return ADF4351_RFEN; }
void enableOutput(bool o) override
{
  ADF4351_RFEN = o;
  encodeRegs();
  update();
}

};

ADF4351Chip adf4351Chip;             //the single instance of this chip driver
