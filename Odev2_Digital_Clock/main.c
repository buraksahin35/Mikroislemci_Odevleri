/*
 * Odev 2: Dijital Saat Uygulamasi
 * Ogrenci: Burak Sahin
 * Aciklama: Timer0 kesmesi (Interrupt) kullanilarak 1 saniyelik
 * hassas zamanlama ile dijital saat (SS:DD:SN) yapilmistir.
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
#include "lcd.h"

// Fonksiyon Prototipleri
void initmikro();
void timerkesme();
void lcdyaz(int deger);

// Global Saat Degiskenleri
volatile int sn, dk, sa;
int saonlar, sabirler;
int dkonlar, dkbirler;
int snonlar, snbirler;

int main(void)
{
    initmikro(); // Timer ve Port ayarlari

    baslangic(); // LCD Baslatma
    LCD_sil();

    // Sonsuz dongu boştur, tum islem Interrupt icinde yapilir (CPU Tasarrufu)
    while(1){
    }
}

// LCD'ye veri gonderen yardimci fonksiyon
void lcdyaz(int deger) {
    veri(deger);
}

void initmikro(){
    sn=0; dk=0; sa=0;

    // 40 MHz Sistem Saati
    SysCtlClockSet(SYSCTL_SYSDIV_5|SYSCTL_USE_PLL|SYSCTL_XTAL_16MHZ|SYSCTL_OSC_MAIN);

    // Donanim birimlerini aktif etme
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE,GPIO_PIN_1);

    // Timer0 Ayarlari (Periyodik Mod)
    TimerConfigure(TIMER0_BASE, TIMER_CFG_A_PERIODIC);
    TimerLoadSet(TIMER0_BASE, TIMER_A, SysCtlClockGet()); // 1 Saniye icin yukleme

    // Kesmeleri (Interrupts) Aktif Etme
    IntMasterEnable();
    IntEnable(INT_TIMER0A);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntRegister(TIMER0_BASE, TIMER_A, timerkesme);
    TimerEnable(TIMER0_BASE, TIMER_A);
}

// Her 1 saniyede bir tetiklenen kesme fonksiyonu
void timerkesme()
{
    TimerIntClear(TIMER0_BASE, TIMER_A); // Bayragi temizle

    // Zaman Algoritmasi
    sn++;
    if (sn==60){
        sn=0;  dk++;
        if (dk==60){
            dk=0;   sa++;
            if (sa==24){ sa=0; }
        }
    }

    // Ekrana Yazdirma
    satir_sutun(2,1);

    // Saat (ASCII Donusumu +48 ile yapilir)
    saonlar = (sa / 10) + 48; sabirler = (sa % 10) + 48;
    lcdyaz(saonlar); lcdyaz(sabirler); lcdyaz(':');

    // Dakika
    dkonlar = (dk / 10) + 48; dkbirler = (dk % 10) + 48;
    lcdyaz(dkonlar); lcdyaz(dkbirler); lcdyaz(':');

    // Saniye
    snonlar = (sn / 10) + 48; snbirler = (sn % 10) + 48;
    lcdyaz(snonlar); lcdyaz(snbirler);

    // Kalp atisi (Heartbeat) LED'i
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1,~GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_1));
}
