/*
 * Odev 1: LCD Surucu Uygulamasi
 * Ogrenci: Burak Sahin
 * Aciklama: Tiva C Launchpad ile 16x2 LCD ekranin surulmesi.
 * LCD baglantilari ve pin konfigurasyonlari yapilmistir.
 */

#include <stdbool.h>
#include <stdint.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "lcd.h" // LCD Kutuphanesi

int main(void)
{
    // Sistem saatini 40 MHz (veya kutuphaneye uygun hiz) olarak ayarla
    SysCtlClockSet(SYSCTL_SYSDIV_4|SYSCTL_USE_PLL|SYSCTL_OSC_MAIN|SYSCTL_XTAL_16MHZ);
    
    // GPIOF Portunu aktif et (LCD kontrol pinleri icin)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    
    // PF1, PF2, PF3 Cikis olarak ayarlandi
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3);
    
    // PF4 Giris (Buton) olarak ayarlandi
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, GPIO_PIN_4);
    GPIOPadConfigSet(GPIO_PORTF_BASE, GPIO_PIN_4, GPIO_STRENGTH_4MA, GPIO_PIN_TYPE_STD_WPU);
    
    // LCD baslangic ayarlari
    baslangic();
    
    // LCD Enable tetiklemesi
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, 0x02);

    // Ekrana Yazdirma Islemleri
    satir_sutun(1,2);
    lcd_print("BURAK SAHIN"); // Isim yazdirma
    
    satir_sutun(2,1);
    lcd_print("MIKRO LCD PROJE"); // Proje adi
    
    // Yazma islemi sonrasi port temizleme
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3, 0x08);
}