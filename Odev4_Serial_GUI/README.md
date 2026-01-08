# Seri Port ve GUI Haberleşmesi (Ödev 4)

Bu proje, Tiva C kartı ile bilgisayar arayüzü (C# SharpDevelop) arasında UART protokolü üzerinden **Tam Çift Yönlü (Full-Duplex)** haberleşmeyi sağlar.

## 🛠️ Nasıl Çalışır?

### 1. Mikrodenetleyici Tarafı (Tiva C)
* **Veri Paketleme:** Sistem her saniye; Saat, ADC (Sensör) verisi ve Buton durumunu `SAAT|ADC|BUTON` formatında (Örn: `12:30:45|2048|0`) tek bir string paketi haline getirir.
* **İletim:** Oluşturulan paket `UART0` modülü üzerinden PC'ye gönderilir.
* **Dinleme:** Aynı anda PC'den gelen veriler (Örn: "Merhaba") kesme veya polling yöntemiyle dinlenir ve LCD ekrana yazdırılır.

### 2. Arayüz Tarafı (C# GUI)
* **SerialPort Nesnesi:** Bilgisayarın COM portunu dinler.
* **Veri Ayrıştırma (Parsing):** Gelen `|` (pipe) karakteri ile ayrılmış veriyi `Split` fonksiyonu ile 3 parçaya böler.
    * **Parça 1:** Saat kutusuna yazılır.
    * **Parça 2:** ADC/Sıcaklık kutusuna yazılır.
    * **Parça 3:** Buton durumu "0" ise arayüzde "BUTONA BASILDI" uyarısı verir ve renk değiştirir.