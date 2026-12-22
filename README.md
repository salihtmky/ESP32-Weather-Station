# ESP32 Weather Station & Remote Alarm System

ESP32 tabanlı sıcaklık ve nem takip sistemi.

## Özellikler
- Wi-Fi STA bağlantısı
- DHT11 ile sıcaklık ve nem ölçümü
- SSD1306 OLED ekran
- Yerel web arayüzü
- Telegram alarm bildirimi
- Gmail e-posta bildirimi
- 5 dakikalık alarm bekleme süresi

## Donanımlar
- ESP32 DevKit
- DHT11
- SSD1306 OLED

## Pin Bağlantıları
| Bileşen | ESP32 |
|---|---|
| DHT11 DATA | GPIO 4 |
| OLED SDA | GPIO 21 |
| OLED SCL | GPIO 22 |
| VCC | 3.3V |
| GND | GND |

## Geliştirme
Arduino IDE ve Arduino C/C++ kullanılmıştır.

**Geliştirici:** Salih Tümkaya  
**Üniversite:** Mersin Üniversitesi  
**Ders:** Kablosuz ve Mobil Ağlar

## Güvenlik
Wi-Fi parolası, Telegram bot tokenı ve Gmail uygulama şifresi bu depoda paylaşılmamıştır.