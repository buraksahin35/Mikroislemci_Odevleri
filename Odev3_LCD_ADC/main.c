/*
 * Odev 3: ADC ile Sensor Okuma
 * Ogrenci: Burak Sahin
 * Aciklama: LM35/Potansiyometre verisi ADC modulu ile okunur,
 * miliVolt ve Derece donusumu yapilarak LCD ekrana yazdirilir.
 */

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "inc/hw_gpio.h"
#include "driverlib/interrupt.h"
#include "inc/hw_ints.h"
#include "driverlib/timer.h"
#include "driverlib/adc.h"
#include "lcd.h"

// Fonksiyonlar
void initmikro();
void timerkesme();
void lcdyaz(int deger);
int SicaklikOlc();

// Degiskenler
volatile int sn = 0, dk = 0, sa = 12;
int sicaklik_degeri = 0;

int main(void)
{
    initmikro(); 
    baslangic();
    LCD_sil();

    // LCD hazir olduktan sonra kesmeleri baslat
    IntMasterEnable();

    while(1){
    }
}

void lcdyaz(int deger) {
    veri(deger);
}

void initmikro(){
    SysCtlClockSet(SYSCTL_SYSDIV_5|SYSCTL_USE_PLL|SYSCTL_XTAL_16MHZ|SYSCTL_OSC_MAIN);

    // Timer ve Port Ayarlari
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE,GPIO_PIN_1);

    TimerConfigure(TIMER0_BASE, TIMER_CFG_A_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet());

    IntEnable(INT_TIMER0A);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesme);
    TimerEnable(TIMER0_BASE, TIMER_A);

    // ADC0 Ayarlari (Sicaklik Sensoru icin)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_3); // PE3 Pini

    ADCSequenceConfigure(ADC0_BASE, 1, ADC_TRIGGER_PROCESSOR, 0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 0, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 1, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 2, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 3, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END);
    ADCSequenceEnable(ADC0_BASE, 1);
}

// ADC Verisini Okuyan ve Dereceye Ceviren Fonksiyon
int SicaklikOlc() {
    uint32_t adc_dizisi[4];
    uint32_t ortalama_adc;
    int sicaklik_mv;
    int sicaklik_c;

    ADCProcessorTrigger(ADC0_BASE, 1);
    while(!ADCIntStatus(ADC0_BASE, 1, false));
    ADCSequenceDataGet(ADC0_BASE, 1, adc_dizisi);
    ADCIntClear(ADC0_BASE, 1);

    // 4 okumanin ortalamasi (Gurultu engelleme)
    ortalama_adc = (adc_dizisi[0] + adc_dizisi[1] + adc_dizisi[2] + adc_dizisi[3] + 2) / 4;

    // mV Hesabi: (ADC * 3300mV) / 4096
    sicaklik_mv = (ortalama_adc * 3300) / 4096;
    sicaklik_c = sicaklik_mv / 10; // LM35: 10mV = 1 Derece

    if(sicaklik_c > 99) sicaklik_c = 99;
    if(sicaklik_c < 0) sicaklik_c = 0;

    return sicaklik_c;
}

void timerkesme()
{
    TimerIntClear(TIMER0_BASE, TIMER_A);

    // Saat Sayaci
    sn++;
    if (sn==60){ sn=0; dk++; 
        if (dk==60){ dk=0; sa++; 
            if (sa==24) sa=0; 
        }
    }

    // Sicaklik Okuma
    sicaklik_degeri = SicaklikOlc();

    // Ekrana Yazdirma
    satir_sutun(2,1);
    lcdyaz((sa / 10) + 48); lcdyaz((sa % 10) + 48); lcdyaz(':');
    lcdyaz((dk / 10) + 48); lcdyaz((dk % 10) + 48); lcdyaz(':');
    lcdyaz((sn / 10) + 48); lcdyaz((sn % 10) + 48);

    lcdyaz(' '); lcdyaz(' '); 
    lcdyaz((sicaklik_degeri / 10) + 48); lcdyaz((sicaklik_degeri % 10) + 48); lcdyaz('C'); 

    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1,~GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_1));
}