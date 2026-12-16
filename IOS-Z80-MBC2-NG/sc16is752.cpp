/*
SC16IS752 driver for Arduino
*/


//#define SC16IS752_DEBUG_PRINT
#include "sc16is752.h"

extern uint8_t verbosity;

const char regRdNames[16][4] = {
    "RHR", "IER", "IIR", "LCR",
    "MCR", "LSR", "MSR", "SPR",
    "TXL", "RXL", "IOD", "IOS",
    "IOI", "res", "IOC", "EFC"
};

const char regWrNames[16][4] = {
    "THR", "IER", "FCR", "LCR",
    "MCR", "---", "TCR", "SPR",
    "---", "---", "IOD", "IOS",
    "IOI", "res", "IOC", "EFC"
};


// ------------------------------------------------------------------------------
// Software RX ring buffer in AVR SRAM (128 bytes per channel -> 0..127 usable,
// matching RxLEVEL 0x7F in CP/M CHARIO.MAC)
// ------------------------------------------------------------------------------

#define SIO_RX_BUF_SIZE 128
#define SIO_RX_BUF_MASK (SIO_RX_BUF_SIZE - 1)

static uint8_t sioRxBuf[2][SIO_RX_BUF_SIZE];
static uint8_t sioRxHead[2] = { 0, 0 };
static uint8_t sioRxTail[2] = { 0, 0 };

static inline uint8_t sioRxBufCount(uint8_t channel) {
  return (uint8_t)(sioRxHead[channel] - sioRxTail[channel]) & SIO_RX_BUF_MASK;
}

static void SC16IS752_FillRxBuffer(uint8_t channel) {
  uint8_t freeSpace = SIO_RX_BUF_MASK - sioRxBufCount(channel);
  if (freeSpace == 0)
    return;

  uint8_t hwAvail = SC16IS752_ReadRegister(channel, SC16IS752_REG_RXLVL);
  if (hwAvail == 0)
    return;

  uint8_t toRead = (hwAvail < freeSpace) ? hwAvail : freeSpace;

  // Arduino Wire RX buffer is 32 bytes (BUFFER_LENGTH)
  while (toRead > 0) {
    uint8_t chunk = (toRead > 32) ? 32 : toRead;
    Wire.beginTransmission(SC16IS752_ADDRESS);
    Wire.write((SC16IS752_REG_RHR << 3) | (channel << 1));
    Wire.endTransmission(false); // Repeated START
    uint8_t got = Wire.requestFrom((uint8_t)SC16IS752_ADDRESS, chunk);
    while (got-- && Wire.available()) {
      sioRxBuf[channel][sioRxHead[channel]] = Wire.read();
      sioRxHead[channel] = (sioRxHead[channel] + 1) & SIO_RX_BUF_MASK;
    }
    toRead -= chunk;
  }
}

// ------------------------------------------------------------------------------

// SC16IS752 I2C SIO routines

// ------------------------------------------------------------------------------


void SC16IS752_Init(uint32_t baud_A, uint32_t baud_B) {
  SC16IS752_ResetDevice();
  SC16IS752_FIFOEnable(SC16IS752_CHANNEL_A, 1);
  SC16IS752_FIFOEnable(SC16IS752_CHANNEL_B, 1);
  SC16IS752_FIFOSetTriggerLevel(SC16IS752_CHANNEL_A, 0, 48);  // TX FIFO A
  SC16IS752_FIFOSetTriggerLevel(SC16IS752_CHANNEL_A, 1, 48);  // RX FIFO A
  SC16IS752_FIFOSetTriggerLevel(SC16IS752_CHANNEL_B, 0, 48);  // TX FIFO B
  SC16IS752_FIFOSetTriggerLevel(SC16IS752_CHANNEL_B, 1, 48);  // RX FIFO B
  SC16IS752_SetBaudrate(SC16IS752_CHANNEL_A, baud_A);
  SC16IS752_SetBaudrate(SC16IS752_CHANNEL_B, baud_B);
  SC16IS752_SetLine(SC16IS752_CHANNEL_A, 8, 0, 1);                  // 8N1
  SC16IS752_SetLine(SC16IS752_CHANNEL_B, 8, 0, 1);                  // 8N1
  SC16IS752_FIFOReset(SC16IS752_CHANNEL_A);                         // reset RxD FIFO SIOA
  SC16IS752_FIFOReset(SC16IS752_CHANNEL_B);                         // reset RxD FIFO SIOB
  SC16IS752_ReadRegister(SC16IS752_CHANNEL_A, SC16IS752_REG_RHR );  // clear RxD SIOA
  SC16IS752_ReadRegister(SC16IS752_CHANNEL_B, SC16IS752_REG_RHR );  // clear RxD SIOB
}


void SC16IS752_WriteByte(uint8_t channel, uint8_t val) {
  if ( verbosity > 2 )
    Serial.printf( F( "???SIO%c: WriteByte 0x%02X %c\r\n" ),
                   'A' + channel, val, val >= 0x20 && val < 0x7F ? val : '.' );
  SC16IS752_WriteRegister(channel, SC16IS752_REG_THR, val);
}


int SC16IS752_ReadByte(uint8_t channel) {
  if (sioRxBufCount(channel) == 0) {
    SC16IS752_FillRxBuffer(channel);
  }
  uint8_t val = 0xFF;
  if (sioRxBufCount(channel) > 0) {
    val = sioRxBuf[channel][sioRxTail[channel]];
    sioRxTail[channel] = (sioRxTail[channel] + 1) & SIO_RX_BUF_MASK;
  }
#ifdef AUTOXONXOFF
  SC16IS752_CheckRxFlowControl(channel);
#endif
  if ( verbosity > 2 )
    Serial.printf( F( "???SIO%c: ReadByte 0x%02X %c\r\n" ),
                   'A' + channel, val, val >= 0x20 && val < 0x7F ? val : '.' );
  return val;
}


uint8_t SC16IS752_TxSpaceAvailable(uint8_t channel) {
  uint8_t avSpc = SC16IS752_ReadRegister(channel, SC16IS752_REG_TXLVL);
  if ( verbosity > 3 )
    Serial.printf(F("????SIO%c: Tx FIFO Space: %d\r\n"), 'A' + channel, avSpc );
  return avSpc;
}


uint8_t SC16IS752_RxBuffered(uint8_t channel) {
  return sioRxBufCount(channel);
}

uint8_t SC16IS752_RxDataAvailable(uint8_t channel) {
  uint8_t avDat = sioRxBufCount(channel);
  if (avDat == 0) {
    SC16IS752_FillRxBuffer(channel);
    avDat = sioRxBufCount(channel);
  }
  if ( verbosity > 3 )
    Serial.printf( F("????SIO%c: Rx Buffer Level: %d\r\n"), 'A' + channel, avDat );
  return avDat;
}


int32_t SC16IS752_SetBaudrate(uint8_t channel, uint32_t baudrate) { // return baudrate
  uint16_t divisor;
  uint8_t prescaler;
  uint32_t actual_baudrate;
  uint8_t temp_lcr;
  if ( (SC16IS752_ReadRegister(channel, SC16IS752_REG_MCR)&0x80) == 0) // prescaler==1
    prescaler = 1;
  else
    prescaler = 4;

  divisor = SC16IS752_CRYSTAL_FREQ / 16 / prescaler / baudrate;
  temp_lcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_LCR);
  temp_lcr |= 0x80;
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, temp_lcr);
  //write to DLL
  SC16IS752_WriteRegister(channel, SC16IS752_REG_DLL, (uint8_t)divisor);
  //write to DLH
  SC16IS752_WriteRegister(channel, SC16IS752_REG_DLH, (uint8_t)(divisor>>8));
  temp_lcr &= 0x7F;
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, temp_lcr);

  actual_baudrate = SC16IS752_CRYSTAL_FREQ / 16 / prescaler / divisor;
  if ( verbosity > 1 ) {
    const char c = 'A' + channel;
    Serial.printf(F("??SIO%c: Desired baudrate: %d\r\n"), c, baudrate );
    Serial.printf(F("??SIO%c: Calculated divisor: %d\r\n"), c, divisor );
    Serial.printf(F("??SIO%c: Actual baudrate: %d\r\n"), c, actual_baudrate );
  }
  return actual_baudrate;
}


void SC16IS752_SetLine(uint8_t channel, uint8_t data_length, uint8_t parity_select, uint8_t stop_length ) {
  uint8_t temp_lcr;
  temp_lcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_LCR);
  temp_lcr &= 0xC0; //Clear the lower six bit of LCR (LCR[0] to LCR[5]

  switch (data_length) {  //data length settings
  case 5:
    break;
  case 6:
    temp_lcr |= 0x01;
    break;
  case 7:
    temp_lcr |= 0x02;
    break;
  case 8:
    temp_lcr |= 0x03;
    break;
  default:
    temp_lcr |= 0x03;
    break;
  }

  if ( stop_length == 2 ) {
    temp_lcr |= 0x04;
  }

  //parity selection length settings
  switch (parity_select) {
  case 0: //no parity
    break;
  case 1: //odd parity
    temp_lcr |= 0x08;
    break;
  case 2: //even parity
    temp_lcr |= 0x18;
    break;
  case 3: //force '1' parity
    temp_lcr |= 0x03;
    break;
  case 4: //force '0' parity
    break;
  default:
    break;
  }

  if ( verbosity )
    Serial.printf( F("?SIO%c: LCR Register: 0x%02x\r\n" ), channel, temp_lcr );

  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR,temp_lcr);
}


void SC16IS752_FIFOEnable(uint8_t channel, uint8_t fifo_enable) {
  uint8_t temp_fcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_FCR);
  if (fifo_enable == 0)
    temp_fcr &= 0xFE;
  else
    temp_fcr |= 0x01;
  SC16IS752_WriteRegister(channel, SC16IS752_REG_FCR, temp_fcr);
  return;
}

#ifdef AUTOXONXOFF

static uint8_t softXonXoff[2] = { 0, 0 };
static uint8_t rxXoffSent[2]  = { 0, 0 };

void SC16IS752_CheckRxFlowControl(uint8_t channel) {
  if ( !softXonXoff[channel] )
    return;
  if ( !rxXoffSent[channel] )
    SC16IS752_FillRxBuffer(channel);
  uint8_t buflvl = sioRxBufCount(channel);
  if ( !rxXoffSent[channel] && buflvl >= 96 ) {
    SC16IS752_WriteRegister(channel, SC16IS752_REG_THR, 0x13); // send ^S (XOFF)
    rxXoffSent[channel] = 1;
  } else if ( rxXoffSent[channel] && buflvl <= 16 ) {
    SC16IS752_WriteRegister(channel, SC16IS752_REG_THR, 0x11); // send ^Q (XON)
    rxXoffSent[channel] = 0;
  }
}

void SC16IS752_SetAutoHandshake(uint8_t channel, uint8_t AutoRTS, uint8_t AutoCTS, uint8_t AutoXonXoff) {
  if ( verbosity > 2 )
    Serial.printf(F("???SIO%c: SetAutoHandshake RTS=%d, CTS=%d, XonXoff=%d\r\n"),
                  'A' + channel, AutoRTS, AutoCTS, AutoXonXoff);

  softXonXoff[channel] = AutoXonXoff ? 1 : 0;
  rxXoffSent[channel]  = 0;

  uint8_t temp_lcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_LCR);

  // Unlock EFR and ensure Enhanced Functions (EFR[4] = 1) are enabled
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, 0xBF);
  uint8_t temp_efr = SC16IS752_ReadRegister(channel, SC16IS752_REG_EFR);
  temp_efr &= 0x30; // clear RTS/CTS (7:6) and XON/XOFF (3:0)
  temp_efr |= 0x10; // keep EFR[4] = 1
  SC16IS752_WriteRegister(channel, SC16IS752_REG_EFR, temp_efr);
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, temp_lcr);

  // Configure TCR for AutoRTS
  uint8_t temp_mcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_MCR);
  SC16IS752_WriteRegister(channel, SC16IS752_REG_MCR, temp_mcr | 0x04);
  SC16IS752_WriteRegister(channel, SC16IS752_REG_TCR, 0x2C);

  // Activate hardware RTS/CTS or hardware RX-XON/XOFF compare (EFR[1:0] = 10)
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, 0xBF);
  if ( AutoRTS )
    temp_efr |= 0x40;
  if ( AutoCTS )
    temp_efr |= 0x80;
  if ( AutoXonXoff ) {
    SC16IS752_WriteRegister(channel, SC16IS752_REG_XON1, 0x11);  // ^Q (DC1 / XON)
    SC16IS752_WriteRegister(channel, SC16IS752_REG_XOFF1, 0x13); // ^S (DC3 / XOFF)
    temp_efr |= 0x02; // EFR[1:0] = 10: HW pauses TX on incoming XOFF1/XON1; AVR handles RX XOFF/XON
  }
  SC16IS752_WriteRegister(channel, SC16IS752_REG_EFR, temp_efr);
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, temp_lcr);
}

#else

void SC16IS752_SetAutoHandshake(uint8_t channel, uint8_t AutoRTS, uint8_t AutoCTS) {
  if ( verbosity > 2 )
    Serial.printf(F("???SIO%c: SetAutoHandshake %d, %d\r\n"),
                  'A' + channel, AutoRTS, AutoCTS);
  uint8_t temp_lcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_LCR);
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, 0xBF);    // Enable EFR access
  uint8_t temp_efr = SC16IS752_ReadRegister(channel, SC16IS752_REG_EFR);  // save EFR status
  temp_efr &= 0x3F;
  if ( AutoRTS )
    temp_efr |= 0x40;
  if ( AutoCTS )
    temp_efr |= 0x80;
  SC16IS752_WriteRegister(channel, SC16IS752_REG_EFR, temp_efr);  // set new EFR register value
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, temp_lcr);  // restore LCR register
  return;
}

#endif

void SC16IS752_FIFOSetTriggerLevel(uint8_t channel, uint8_t rx_fifo, uint8_t length) {
  if ( verbosity > 2 )
    Serial.printf(F("???SIO%c: FIFOSetTriggerLevel(%s_FIFO: %d\r\n"),
                  'A' + channel, rx_fifo ? "RX" : "TX", length);
  uint8_t temp_reg = SC16IS752_ReadRegister(channel, SC16IS752_REG_MCR);
  SC16IS752_WriteRegister(channel, SC16IS752_REG_MCR,temp_reg | 0x04);   //SET MCR[2] to '1' to use TLR register or trigger level control in FCR register
  temp_reg = SC16IS752_ReadRegister(channel, SC16IS752_REG_LCR);  // save LCR
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, 0xBF);   // Enable EFR access - SC16IS7x2 DS T. 10
  uint8_t temp_efr = SC16IS752_ReadRegister(channel, SC16IS752_REG_EFR);  // save EFR status
  SC16IS752_WriteRegister(channel, SC16IS752_REG_EFR, temp_efr | 0x10);  //set ERF[4] to '1' to use the enhanced features
  if ( length > 60 )
    length = 60;     // 0x00111100
  else
    length &= 0x3C;  // limit length to 0..60 (00LLLL00)
  if (rx_fifo == 0) {
    SC16IS752_WriteRegister(channel, SC16IS752_REG_TLR, length << 2);  //Tx FIFO trigger level setting (LLLL0000)
  } else {
    SC16IS752_WriteRegister(channel, SC16IS752_REG_TLR, length >> 2);  //Rx FIFO Trigger level setting (0000LLLL)
  }
  SC16IS752_WriteRegister(channel, SC16IS752_REG_LCR, temp_reg);  //restore LCR register
  return;
}


void SC16IS752_ResetDevice() {
  uint8_t temp_reg = SC16IS752_ReadRegister(SC16IS752_CHANNEL_BOTH, SC16IS752_REG_IOCONTROL);
  temp_reg |= 0x08;
  SC16IS752_WriteRegister(SC16IS752_CHANNEL_BOTH, SC16IS752_REG_IOCONTROL, temp_reg);
  return;
}


void SC16IS752_FIFOReset(uint8_t channel, uint8_t rx_fifo) {
  uint8_t temp_fcr;
  temp_fcr = SC16IS752_ReadRegister(channel, SC16IS752_REG_FCR);
  if (rx_fifo) {
    temp_fcr |= 0x02;
    sioRxHead[channel] = 0;
    sioRxTail[channel] = 0;
  } else {
    temp_fcr |= 0x04;
  }
  SC16IS752_WriteRegister(channel, SC16IS752_REG_FCR,temp_fcr);
  return;
}


uint8_t SC16IS752_Ping() {
  SC16IS752_WriteRegister(SC16IS752_CHANNEL_A, SC16IS752_REG_SPR,0x55);
  if (SC16IS752_ReadRegister(SC16IS752_CHANNEL_A, SC16IS752_REG_SPR) !=0x55)
    return 0;
  SC16IS752_WriteRegister(SC16IS752_CHANNEL_A, SC16IS752_REG_SPR,0xAA);
  if (SC16IS752_ReadRegister(SC16IS752_CHANNEL_A, SC16IS752_REG_SPR) !=0xAA)
    return 0;
  SC16IS752_WriteRegister(SC16IS752_CHANNEL_B, SC16IS752_REG_SPR,0x55);
  if (SC16IS752_ReadRegister(SC16IS752_CHANNEL_B, SC16IS752_REG_SPR) !=0x55)
    return 0;
  SC16IS752_WriteRegister(SC16IS752_CHANNEL_B, SC16IS752_REG_SPR,0xAA);
  if (SC16IS752_ReadRegister(SC16IS752_CHANNEL_B, SC16IS752_REG_SPR) !=0xAA)
    return 0;
  return 1;
}


uint8_t SC16IS752_ReadRegister(uint8_t channel, uint8_t reg_addr) {
  uint8_t result;
  Wire.beginTransmission(SC16IS752_ADDRESS);
  Wire.write((reg_addr<<3 | channel<<1));
  Wire.endTransmission(0);
  Wire.requestFrom(SC16IS752_ADDRESS, 1);
  result = Wire.read();
  if ( verbosity > 4 ) {
    Serial.printf( F( "?????SIO%c: ReadRegister 0x%02X (%s) res=0x%02X\r\n" ),
      'A' + channel, reg_addr, regRdNames[ reg_addr ], result );
  }
  return result;
}


void SC16IS752_WriteRegister(uint8_t channel, uint8_t reg_addr, uint8_t val) {
  if ( verbosity > 4 ) {
    Serial.printf( F( "?????SIO%c: WriteRegister 0x%02X (%s) val=0x%02X\r\n" ),
                  'A' + channel, reg_addr, regWrNames[ reg_addr ], val );
  }
  Wire.beginTransmission(SC16IS752_ADDRESS);
  Wire.write((reg_addr<<3 | channel<<1));
  Wire.write(val);
  Wire.endTransmission(1);
  return ;
}

