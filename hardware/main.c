/*
 * Smart Air Quality Monitoring System - hardware code
 * Target: ATmega16/32 at 16 MHz
 * Note: SD card logging is incomplete (no SD initialisation or
 * write-block commands), so readings are not reliably saved.
 */
#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <util/twi.h>

//================ LCD =================
#define LCD_PORT PORTD
#define LCD_DDR DDRD
#define RS PD5
#define EN PD7

void LCD_enable()
{
    LCD_PORT |= (1<<EN);
    _delay_us(2);
    LCD_PORT &= ~(1<<EN);
    _delay_us(200);
}

void LCD_send4bit(unsigned char data)
{
    LCD_PORT &= 0xF0;
    LCD_PORT |= (data & 0x0F);
    LCD_enable();
}

void LCD_cmd(unsigned char cmd)
{
    LCD_PORT &= ~(1<<RS);
    LCD_send4bit(cmd >> 4);
    LCD_send4bit(cmd & 0x0F);
    _delay_ms(2);
}

void LCD_data(unsigned char data)
{
    LCD_PORT |= (1<<RS);
    LCD_send4bit(data >> 4);
    LCD_send4bit(data & 0x0F);
    _delay_ms(2);
}

void LCD_string(char *str)
{
    while(*str) LCD_data(*str++);
}

void LCD_init()
{
    LCD_DDR = 0xFF;
    _delay_ms(20);
    LCD_send4bit(0x03);
    _delay_ms(5);
    LCD_send4bit(0x03);
    _delay_us(200);
    LCD_send4bit(0x03);
    LCD_send4bit(0x02);
    LCD_cmd(0x28);
    LCD_cmd(0x0C);
    LCD_cmd(0x06);
    LCD_cmd(0x01);
}

//================ ADC (MQ135) =================
void ADC_init()
{
    ADMUX = 0x40;
    ADCSRA = 0x87;
}

unsigned int ADC_read()
{
    ADCSRA |= (1<<ADSC);
    while(ADCSRA & (1<<ADSC));
    return ADC;
}

//================ SPI (SD Card) =================
#define CS_LOW PORTB &= ~(1<<PB4)
#define CS_HIGH PORTB |= (1<<PB4)

void SPI_init()
{
    DDRB |= (1<<PB4)|(1<<PB5)|(1<<PB7);
    DDRB &= ~(1<<PB6);
    SPCR = (1<<SPE)|(1<<MSTR)|(1<<SPR0);
    CS_HIGH;
}

unsigned char SPI_tx(unsigned char data)
{
    SPDR = data;
    while(!(SPSR & (1<<SPIF)));
    return SPDR;
}

void SD_init()
{
    CS_HIGH;
    for(int i=0;i<10;i++) SPI_tx(0xFF);
}

void SD_write_data(unsigned int value)
{
    CS_LOW;
    SPI_tx(0xFE);
    SPI_tx(value >> 8);
    SPI_tx(value & 0xFF);
    for(int i=0;i<510;i++) SPI_tx(0xFF);
    SPI_tx(0xFF);
    SPI_tx(0xFF);
    CS_HIGH;
}

//================ I2C =================
#define DS1307_ADDR 0xD0

void I2C_init()
{
    TWSR = 0x00;
    TWBR = 0x47;
}

void I2C_start()
{
    TWCR = (1<<TWINT)|(1<<TWSTA)|(1<<TWEN);
    while(!(TWCR & (1<<TWINT)));
}

void I2C_stop()
{
    TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWSTO);
}

void I2C_write(unsigned char data)
{
    TWDR = data;
    TWCR = (1<<TWINT)|(1<<TWEN);
    while(!(TWCR & (1<<TWINT)));
}

unsigned char I2C_read_ack()
{
    TWCR = (1<<TWINT)|(1<<TWEN)|(1<<TWEA);
    while(!(TWCR & (1<<TWINT)));
    return TWDR;
}

unsigned char I2C_read_nack()
{
    TWCR = (1<<TWINT)|(1<<TWEN);
    while(!(TWCR & (1<<TWINT)));
    return TWDR;
}

//================ RTC =================
unsigned char bcd_to_dec(unsigned char val)
{
    return ((val>>4)*10 + (val & 0x0F));
}

// SET TIME ONCE ONLY
void RTC_set_time()
{
    I2C_start();
    I2C_write(DS1307_ADDR);
    I2C_write(0x00);
    I2C_write(0x00 & 0x7F);  // sec
    I2C_write(0x37);         // min = 37
    I2C_write(0x13);         // hour = 13
    I2C_stop();
}

void RTC_get_time(unsigned char *h, unsigned char *m, unsigned char *s)
{
    I2C_start();
    I2C_write(DS1307_ADDR);
    I2C_write(0x00);
    I2C_start();
    I2C_write(DS1307_ADDR | 1);
    unsigned char raw_sec = I2C_read_ack();
    unsigned char raw_min = I2C_read_ack();
    unsigned char raw_hr = I2C_read_nack();
    I2C_stop();
    *s = bcd_to_dec(raw_sec & 0x7F);
    *m = bcd_to_dec(raw_min);
    *h = bcd_to_dec(raw_hr);
}

//================ MAIN =================
int main()
{
    unsigned int gas;
    char line1[16], line2[16];
    unsigned char h,m,s;

    LCD_init();
    ADC_init();
    SPI_init();
    SD_init();
    I2C_init();

    // RUN ONLY FIRST TIME, then comment and re-upload
    //RTC_set_time();

    LCD_string("System Ready");
    _delay_ms(2000);

    while(1)
    {
        gas = ADC_read();
        RTC_get_time(&h,&m,&s);
        LCD_cmd(0x01);
        LCD_cmd(0x80);
        sprintf(line1,"Gas:%u",gas);
        LCD_string(line1);
        LCD_cmd(0xC0);
        sprintf(line2,"%02d:%02d:%02d",h,m,s);
        LCD_string(line2);
        SD_write_data(gas);
        _delay_ms(1000);
    }
}
