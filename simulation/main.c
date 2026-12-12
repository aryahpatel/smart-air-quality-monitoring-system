/*
 * Smart Air Quality Monitoring System - Proteus simulation code
 * Target: ATmega16/32 at 16 MHz
 */
#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <string.h>
#include <stdio.h>

// ================= LCD =================
#define LCD_PORT PORTD
#define LCD_DDR DDRD
#define RS PD2
#define EN PD3

void LCD_enable() {
    LCD_PORT |= (1<<EN);
    _delay_us(2);
    LCD_PORT &= ~(1<<EN);
    _delay_us(200);
}

void LCD_send4bit(unsigned char data) {
    LCD_PORT = (LCD_PORT & 0x0F) | (data & 0xF0);
    LCD_enable();
}

void LCD_cmd(unsigned char cmd) {
    LCD_PORT &= ~(1<<RS);
    LCD_send4bit(cmd);
    LCD_send4bit(cmd << 4);
    _delay_ms(2);
}

void LCD_data(unsigned char data) {
    LCD_PORT |= (1<<RS);
    LCD_send4bit(data);
    LCD_send4bit(data << 4);
    _delay_ms(2);
}

void LCD_string(char *str) {
    while (*str) LCD_data(*str++);
}

void LCD_init() {
    LCD_DDR = 0xFC;
    _delay_ms(20);
    LCD_send4bit(0x30);
    _delay_ms(5);
    LCD_send4bit(0x30);
    _delay_us(200);
    LCD_send4bit(0x30);
    _delay_us(200);
    LCD_send4bit(0x20);
    LCD_cmd(0x28);
    LCD_cmd(0x0C);
    LCD_cmd(0x06);
    LCD_cmd(0x01);
}

// ================= UART =================
void USART_Init(unsigned int ubrr) {
    UCSRB = (1<<TXEN) | (1<<RXEN);
    UCSRC = (1<<URSEL) | (1<<UCSZ0) | (1<<UCSZ1);
    UBRRL = ubrr;
    UBRRH = ubrr >> 8;
}

void USART_Transmit(char data) {
    while (!(UCSRA & (1<<UDRE)));
    UDR = data;
}

void USART_SendString(char *str) {
    while (*str) USART_Transmit(*str++);
}

char USART_Receive() {
    while (!(UCSRA & (1<<RXC)));
    return UDR;
}

// ================= ADC =================
void ADC_init() {
    ADMUX = 0x40;
    ADCSRA = 0x87;
}

unsigned int ADC_read(unsigned char ch) {
    ADMUX = (ADMUX & 0xF0) | ch;
    ADCSRA |= (1<<ADSC);
    while (ADCSRA & (1<<ADSC));
    return ADC;
}

// ================= I2C =================
void I2C_init() {
    TWBR = 72;
}

void I2C_start() {
    TWCR = (1<<TWINT)|(1<<TWSTA)|(1<<TWEN);
    while (!(TWCR & (1<<TWINT)));
}

void I2C_stop() {
    TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWSTO);
}

void I2C_write(unsigned char data) {
    TWDR = data;
    TWCR = (1<<TWINT)|(1<<TWEN);
    while (!(TWCR & (1<<TWINT)));
}

unsigned char I2C_read_ack() {
    TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWEA);
    while (!(TWCR & (1<<TWINT)));
    return TWDR;
}

unsigned char I2C_read_nack() {
    TWCR = (1<<TWINT)|(1<<TWEN);
    while (!(TWCR & (1<<TWINT)));
    return TWDR;
}

// ================= RTC =================
#define RTC_ADDR 0xD0

unsigned char bcd_to_dec(unsigned char val) {
    return (val>>4)*10 + (val & 0x0F);
}

void RTC_getTime(unsigned char *sec, unsigned char *min, unsigned char *hr) {
    I2C_start();
    I2C_write(RTC_ADDR);
    I2C_write(0x00);
    I2C_start();
    I2C_write(RTC_ADDR | 1);
    *sec = bcd_to_dec(I2C_read_ack());
    *min = bcd_to_dec(I2C_read_ack());
    *hr = bcd_to_dec(I2C_read_nack());
    I2C_stop();
}

// ================= SPI EEPROM =================
#define CS_LOW PORTB &= ~(1<<PB4)
#define CS_HIGH PORTB |= (1<<PB4)

void SPI_init() {
    DDRB |= (1<<PB5)|(1<<PB7)|(1<<PB4);
    DDRB &= ~(1<<PB6);
    SPCR = (1<<SPE)|(1<<MSTR)|(1<<SPR0);
    CS_HIGH;
}

unsigned char SPI_tx(unsigned char data) {
    SPDR = data;
    while (!(SPSR & (1<<SPIF)));
    return SPDR;
}

void EEPROM_write_enable() {
    CS_LOW;
    SPI_tx(0x06);
    CS_HIGH;
}

// Write 16-bit data (2 bytes)
void EEPROM_write16(unsigned int addr, unsigned int data) {
    EEPROM_write_enable();
    CS_LOW;
    SPI_tx(0x02);
    SPI_tx(addr >> 8);
    SPI_tx(addr);
    SPI_tx(data >> 8);     // high byte
    SPI_tx(data & 0xFF);   // low byte
    CS_HIGH;
    _delay_ms(10);
}

// Read 16-bit data (2 bytes)
unsigned int EEPROM_read16(unsigned int addr) {
    unsigned int data;
    CS_LOW;
    SPI_tx(0x03);
    SPI_tx(addr >> 8);
    SPI_tx(addr);
    data = ((unsigned int)SPI_tx(0xFF) << 8);
    data |= SPI_tx(0xFF);
    CS_HIGH;
    return data;
}

// ================= MAIN =================
int main() {
    char uart_buf[80];
    char lcd1[16], lcd2[16];
    unsigned int gas;
    unsigned int stored;
    unsigned char sec, min, hr;
    unsigned int addr = 0;
    char c1, c2;

    LCD_init();
    ADC_init();
    I2C_init();
    SPI_init();
    USART_Init(103);   // 9600 baud

    LCD_string("System Ready");
    _delay_ms(1500);
    LCD_cmd(0x01);

    while (1) {
        gas = ADC_read(0);
        RTC_getTime(&sec, &min, &hr);

        // LCD
        sprintf(lcd1, "Gas:%u", gas);
        LCD_cmd(0x80);
        LCD_string(lcd1);
        sprintf(lcd2, "%02d:%02d:%02d", hr, min, sec);
        LCD_cmd(0xC0);
        LCD_string(lcd2);

        // Store and read back (2 bytes)
        EEPROM_write16(addr, gas);
        stored = EEPROM_read16(addr);
        sprintf(uart_buf, "Stored:%u\r\n", stored);
        USART_SendString(uart_buf);
        addr += 2;
        if (addr > 1000) addr = 0;

        // Command: type OK in the virtual terminal
        if (UCSRA & (1<<RXC)) {
            do { c1 = USART_Receive(); } while (c1=='\r' || c1=='\n');
            do { c2 = USART_Receive(); } while (c2=='\r' || c2=='\n');
            if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
            if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
            if (c1=='O' && c2=='K') {
                sprintf(uart_buf, "ACK OK Gas:%u Time:%02d:%02d:%02d\r\n",
                        gas, hr, min, sec);
                USART_SendString(uart_buf);
            } else {
                USART_SendString("INVALID CMD\r\n");
            }
        }
        _delay_ms(1000);
    }
}
