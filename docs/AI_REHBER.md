\# ParallelEdgeDetection - AI Geliştirme Rehberi



\## 1. Proje Tanımı



Bu proje Paralel Programlama dersi kapsamında

üç kişilik bir ekip tarafından geliştirilmektedir.



Amaç, 4K görüntüler üzerinde aynı görüntü işleme

algoritmasını Serial, OpenMP ve MPI yöntemleriyle

gerçekleştirmek ve performanslarını karşılaştırmaktır.



\## 2. Yapay Zekâ İçin Talimatlar



Bu projede kod geliştirmeden önce:



1\. README.md dosyasını oku.

2\. docs/PROJECT\_SPEC.md dosyasını oku.

3\. docs/tasks/ klasöründeki ilgili görev dosyasını oku.

4\. Mevcut kaynak kodları ve CMakeLists.txt dosyasını incele.

5\. Yalnızca ilgili ekip üyesinin görev alanında çalış.



Proje teknik şartnamesine aykırı değişiklik yapma.

Mevcut dosyaları gerekçesiz silme.

Diğer ekip üyelerinin kodlarını izinsiz değiştirme.

Gereksiz kütüphane veya framework ekleme.

Kodları açıklanabilir, sade ve okunabilir şekilde yaz.



\## 3. Ekip Üyeleri



\### Asmin

\- MPI geliştirme

\- CMake yapılandırması

\- GitHub yönetimi

\- Proje entegrasyonu

\- MPI performans ve iletişim analizi



Çalışma alanı: mpi/

Branch: feature/mpi



\### Nurşen

\- OpenMP geliştirme

\- Static, dynamic ve guided schedule

\- Reduction

\- OpenMP performans analizi



Çalışma alanı: openmp/

Branch: feature/openmp



\### Zemzem

\- Serial geliştirme

\- Ortak görüntü okuma ve kaydetme işlemleri

\- Doğrulama testleri

\- Performans grafikleri

\- Rapor düzenleme



Çalışma alanı: serial/, common/, analysis/

Branch: feature/serial



\## 4. Ortak Algoritmalar



Preprocess: Grayscale

Process: 3x3 Sobel Convolution

Postprocess: Thresholding



Eşik değeri: 100

Minimum deney çözünürlüğü: 3840x2160



Algoritma detayları PROJECT\_SPEC.md dosyasında

belirtilmiştir.



OpenCV hazır görüntü işleme algoritmaları

kullanılmayacaktır.



OpenCV yalnızca görüntü okuma, kaydetme ve

matris veri yapıları için kullanılacaktır.



Üç sürüm aynı matematiksel işlemleri uygulamalı

ve aynı sonuç görüntüsünü üretmelidir.



\## 5. Teknik Ortam



\- Windows

\- MSYS2

\- MinGW64

\- C++17

\- CMake

\- OpenCV

\- OpenMP

\- MS-MPI



Visual Studio veya VS Code editör olarak kullanılabilir.



Derleme sırasında MinGW64 kullanılmalıdır.

MSVC derleyicisine geçilmemelidir.



\## 6. Git ve Branch Kuralları



main:

&#x20;   Teslime hazır kararlı sürüm.



develop:

&#x20;   Ortak geliştirme ve entegrasyon branch'i.



feature/mpi:

&#x20;   Asmin'in çalışma branch'i.



feature/openmp:

&#x20;   Nurşen'in çalışma branch'i.



feature/serial:

&#x20;   Zemzem'in çalışma branch'i.



Kurallar:



\- Doğrudan main veya develop üzerinde kod geliştirme.

\- Kendi feature branch'inde çalış.

\- Değişiklik öncesinde güncel develop kodlarını al.

\- Küçük ve açıklayıcı commit'ler oluştur.

\- Pull Request hedefi develop olmalıdır.

\- Test edilmemiş kodları develop'a birleştirme.

\- Çakışma oluşursa diğer ekip üyelerine haber ver.

\- Git geçmişini izinsiz değiştirme.

\- Force push kullanma.



\## 7. Kodlama Kuralları



\- C++17 standardına uygun kod yaz.

\- Fonksiyon ve değişken isimleri açıklayıcı olsun.

\- Her pipeline aşaması ayrı fonksiyon olsun.

\- Girdi ve çıktı matrisleri ayrı tutulmalıdır.

\- Görüntü sınır kontrolleri yapılmalıdır.

\- Dosya okuma hataları kontrol edilmelidir.

\- Bellek güvenliği sağlanmalıdır.

\- Race condition oluşmamalıdır.

\- Gereksiz global değişken kullanılmamalıdır.

\- Serial sürümde MPI ve OpenMP kullanılmamalıdır.

\- MPI sürümünde OpenMP kullanılmamalıdır.

\- OpenMP sürümünde MPI kullanılmamalıdır.



Hocanın başlangıç kodu referans niteliğindedir.

Her sürüm kendi gereksinimlerine göre düzenlenmelidir.



\## 8. Performans Kuralları



Her sürüm aşağıdaki süreleri ölçmelidir:



\- Preprocess

\- Process

\- Postprocess

\- Total pipeline



MPI sürümü ayrıca iletişim maliyetini ölçmelidir.



OpenMP thread sayıları: 1, 2, 4, 8

MPI process sayıları: 1, 2, 4, 8



Her deney en az 5 kez tekrarlanmalıdır.



Performans testleri aynı bilgisayarda,

aynı görüntüyle ve aynı optimizasyon seviyesiyle

gerçekleştirilmelidir.



Süre birimi milisaniye olmalıdır.



Gerçekleşmemiş deneyler için sahte performans

sonuçları veya speedup değerleri üretilmemelidir.



\## 9. Test Kuralları



Her geliştirme sonrasında:



\- Derleme kontrolü yap.

\- Görüntü yükleme işlemini test et.

\- Çıktı görüntüsünün boyutunu kontrol et.

\- Piksel değerlerini doğrula.

\- Kenar piksel sayısını doğrula.

\- Serial referans çıktısıyla karşılaştır.

\- Paralel sürümlerde farklı çalışan sayılarını dene.



MPI sürümünde process sınırlarında oluşabilecek

görüntü hataları ayrıca kontrol edilmelidir.



\## 10. Teslim Kuralları



Teslim arşivine aşağıdakiler eklenmemelidir:



\- build/

\- bin/

\- out/

\- .vs/

\- .vscode/

\- .idea/

\- .exe

\- .o

\- .obj

\- Log dosyaları

\- Veri tabanı dosyaları



Teslim arşivi grup\_XX.zip formatında olacaktır.

Rapor rapor\_grup\_XX.pdf olarak hazırlanacaktır.



\## 11. Geliştirme Tamamlama Kriterleri



Bir görev aşağıdaki şartlarda tamamlanmış sayılır:



\- Kaynak kod yazılmıştır.

\- Kod başarıyla derlenmektedir.

\- Fonksiyonel testler başarılıdır.

\- Sonuç görüntüsü doğrudur.

\- Performans ölçümleri gerçekleştirilmiştir.

\- Teknik açıklamalar hazırlanmıştır.

\- Pull Request açılmıştır.



\## 12. Yapay Zekâ Çalışma Yöntemi



Kullanıcıya işlemleri adım adım anlat.

Her adımda çalıştırılacak komutları açıkça belirt.

Hata oluşursa önce hatanın nedenini belirle.

Mevcut çalışan kodları gereksiz yere değiştirme.

Yapılmayan testleri başarılı olarak gösterme.

Proje şartnamesinden sapma gerekiyorsa önce

ekip üyesine bildir.



