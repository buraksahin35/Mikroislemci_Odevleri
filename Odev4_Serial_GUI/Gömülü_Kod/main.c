/*
 * Odev 4: Seri Port ve GUI Haberlesmesi (Full Duplex)
 * Ogrenci: Burak Sahin
 * Aciklama: PC ile Tiva C arasinda cift yonlu haberlesme.
 * Tiva -> PC: Saat | ADC | Buton verisi (Her saniye)
 * PC -> Tiva: Metin veya Komut verisi (Anlik)
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h> // sprintf (paketleme) icin gerekli
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/timer.h"
#include "driverlib/interrupt.h"
#include "driverlib/uart.h"
#include "driverlib/pin_map.h"
#include "driverlib/adc.h"
#include "lcd.h"

// Fonksiyonlar
void ilkayarlar();
void timerkesme();
void lcdyaz(int deger);
void VeriAnaliz(char* gelen_veri);
void UARTSendString(char* veri);

// Degiskenler
volatile int sn = 0, dk = 0, sa = 0;
char rx_buffer[32];
int rx_index = 0;
uint32_t ham_adc_verisi = 0;
int buton_durumu = 1; // 1: Basılı Değil, 0: Basılı

int main(void)
{
    ilkayarlar(); 
    baslangic();
    LCD_sil();

    satir_sutun(1,1);
    lcd_print("Sistem Hazir"); 

    IntMasterEnable(); // Kesmeler baslasin

    while(1){
        // --- UART DINLEME (Polling) ---
        while(UARTCharsAvail(UART0_BASE)){
            char c = UARTCharGet(UART0_BASE);
            
            if(rx_index < 16) { 
                rx_buffer[rx_index] = c;
                rx_index++;
            }
            // Paket butunlugu icin kisa bekleme
            SysCtlDelay(SysCtlClockGet() / 1000); 
            
            if(!UARTCharsAvail(UART0_BASE)) {
                rx_buffer[rx_index] = '\0'; // String sonlandir
                VeriAnaliz(rx_buffer);      // Analiz et
                rx_index = 0;               // Buffer sifirla
            }
        }
    }
}

void lcdyaz(int deger) {
    veri(deger);
}

// UART ile String Gonderen Fonksiyon
void UARTSendString(char* veri) {
    while(*veri) {
        UARTCharPut(UART0_BASE, *veri);
        veri++;
    }
}

// PC'den gelen veriyi isleyen fonksiyon
void VeriAnaliz(char* veri) {
    // Saat formati kontrolu: "12:30:00"
    if(strlen(veri) == 8 && veri[2] == ':' && veri[5] == ':') {
        int yeni_sa = (veri[0] - '0') * 10 + (veri[1] - '0');
        int yeni_dk = (veri[3] - '0') * 10 + (veri[4] - '0');
        int yeni_sn = (veri[6] - '0') * 10 + (veri[7] - '0');

        if(yeni_sa < 24 && yeni_dk < 60 && yeni_sn < 60) {
            sa = yeni_sa; dk = yeni_dk; sn = yeni_sn;
        }
    } 
    else {
        // Normal yazi ise LCD'ye yaz
        LCD_sil(); 
        satir_sutun(1,1);
        lcd_print(veri); 
    }
}

void ilkayarlar(){
    SysCtlClockSet(SYSCTL_SYSDIV_5|SYSCTL_USE_PLL|SYSCTL_OSC_MAIN|SYSCTL_XTAL_16MHZ);

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF); 
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);  
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE); 

    // Buton (PF4) Pull-up Ayari
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, GPIO_PIN_4);
    GPIOPadConfigSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE,GPIO_PIN_1);

    // UART Ayarlari (9600 Baud)
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0|GPIO_PIN_1);
    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        UART_CONFIG_WLEN_8|UART_CONFIG_STOP_ONE|UART_CONFIG_PAR_NONE);
    UARTEnable(UART0_BASE);

    // Timer Ayarlari
    TimerConfigure(TIMER0_BASE, TIMER_CFG_A_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet()); 
    IntEnable(INT_TIMER0A);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesme);
    TimerEnable(TIMER0_BASE, TIMER_A);

    // ADC Ayarlari
    GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_3);
    ADCSequenceConfigure(ADC0_BASE, 1, ADC_TRIGGER_PROCESSOR, 0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 0, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 1, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 2, ADC_CTL_CH0);
    ADCSequenceStepConfigure(ADC0_BASE, 1, 3, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END);
    ADCSequenceEnable(ADC0_BASE, 1);
}

void timerkesme()
{
    TimerIntClear(TIMER0_BASE, TIMER_A);

    // Saat Artirimi
    sn++;
    if (sn==60){ sn=0; dk++; 
        if (dk==60){ dk=0; sa++; 
            if (sa==24) sa=0; 
        }
    }

    // ADC ve Buton Okuma
    uint32_t adc_dizisi[4];
    ADCProcessorTrigger(ADC0_BASE, 1);
    while(!ADCIntStatus(ADC0_BASE, 1, false));
    ADCSequenceDataGet(ADC0_BASE, 1, adc_dizisi);
    ADCIntClear(ADC0_BASE, 1);
    ham_adc_verisi = (adc_dizisi[0] + adc_dizisi[1] + adc_dizisi[2] + adc_dizisi[3] + 2) / 4;
    
    buton_durumu = GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_4) & GPIO_PIN_4; 
    if(buton_durumu != 0) buton_durumu = 1; else buton_durumu = 0;

    // --- PC'YE VERI PAKETI GONDERME ---
    // Format: SAAT:DAKIKA:SANIYE|ADC_DEGERI|BUTON_DURUMU
    char gonderilecek_paket[50];
    sprintf(gonderilecek_paket, "%02d:%02d:%02d|%d|%d\n", sa, dk, sn, ham_adc_verisi, buton_durumu);
    UARTSendString(gonderilecek_paket);

    // LCD Guncelleme
    int sicaklik_c = ((ham_adc_verisi * 3300) / 4096) / 10;
    
    satir_sutun(2,1); 
    lcdyaz((sa / 10) + 48); lcdyaz((sa % 10) + 48); lcdyaz(':');
    lcdyaz((dk / 10) + 48); lcdyaz((dk % 10) + 48); lcdyaz(':');
    lcdyaz((sn / 10) + 48); lcdyaz((sn % 10) + 48);

    lcdyaz(' '); lcdyaz(' '); 
    lcdyaz((sicaklik_c / 10) + 48); lcdyaz((sicaklik_c % 10) + 48); lcdyaz('C'); 

    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1,~GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_1));
}