# Recamán Cipher — C tabanlı web uygulaması

Bu projede şifreleme ve şifre çözme algoritmaları C dilinde çalışır. HTML/CSS arayüzü tarayıcıda görüntülenir; JavaScript yalnızca form verilerini C sunucusuna gönderir.

## macOS / Linux üzerinde çalıştırma

1. Terminal'i açın.
2. Proje klasörüne geçin:
   `cd recaman_cipher_website`
3. C sunucusunu derleyin:
   `clang server.c -o recaman_server`
   (Linux'ta `gcc server.c -o recaman_server` da kullanılabilir.)
4. Sunucuyu başlatın:
   `./recaman_server`
5. Tarayıcıda `http://127.0.0.1:8080` adresini açın.

Sunucuyu durdurmak için terminalde `Ctrl+C` tuşlarına basın.

## Dosyalar

- `server.c`: HTTP sunucusu ve şifreleme algoritması. Şifreleme/çözme C ile yapılır.
- `index.html`: Web sayfasının yapısı.
- `style.css`: Görsel tasarım.
- `app.js`: Arayüz etkileşimleri ve C sunucusuna istek gönderme.

## Önemli notlar

- Programın mevcut eşleştirme tablosu A–Z harflerini kapsar. Türkçe arayüz metinleri desteklenir; ancak şifreleme tablosunda Ç, Ğ, İ, Ö, Ş ve Ü için ayrı kod tanımlı değildir.
- Şifreyi çözerken şifreleme sırasında kullanılan anahtarın aynısı girilmelidir.
- Bu küçük HTTP sunucusu yerel geliştirme ve proje gösterimi içindir; internete açık üretim sunucusu olarak kullanılmamalıdır.
- Sayfa Google Fonts kullanır; fontlar yüklenemezse sistem yazı tiplerine geri döner.


## Render üzerinde internete yayınlama

Bu proje Dockerfile ile Render üzerinde çalışacak şekilde hazırlanmıştır.
Render'da yeni bir Web Service oluştururken GitHub deposunu bağlayın,
Runtime olarak Docker seçin ve Deploy edin. Sunucu PORT ortam değişkenini
otomatik olarak kullanır.
