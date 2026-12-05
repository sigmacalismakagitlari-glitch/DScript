# DScript (`.ds`) — Tam Dil ve Sanal Makine (VM) Referansı (v0.7)

**DScript**, hızlı konsol otomasyonları, klavye kontrollü araçlar, dosya yönetimi, matematiksel hesaplamalar ve terminal oyunları için tasarlanmış C++ tabanlı bir Bytecode Sanal Makinesi (VM) ve betik dilidir.

---

## İçindekiler

1. [Başlangıç, Çalışma Modları ve Derleme](#1-başlangıç-çalışma-modları-ve-derleme)
2. [Sözdizimi Kuralları, Yorumlar ve Veri Tipleri](#2-sözdizimi-kuralları-yorumlar-ve-veri-tipleri)
3. [Değişkenler, Operatörler ve İşlem Önceliği](#3-değişkenler-operatörler-ve-işlem-önceliği)
4. [Konsol Girdi, Çıktı ve Ekran Kontrolü](#4-konsol-girdi-çıktı-ve-ekran-kontrolü)
5. [Listeler, İndeksleme ve Uzunluk Ölçümü](#5-listeler-i̇ndeksleme-ve-uzunluk-ölçümü)
6. [Akış Kontrolü, Döngüler ve Sonlandırma](#6-akış-kontrolü-döngüler-ve-sonlandırma)
7. [Kullanıcı Tanımlı Fonksiyonlar (`func`, `run`, `return`)](#7-kullanıcı-tanımlı-fonksiyonlar-func-run-return)
8. [Rastgele Sayılar ve Gerçek Zamanlı Tuş Okuma](#8-rastgele-sayılar-ve-gerçek-zamanlı-tuş-okuma)
9. [Kütüphaneler (`#add`), Dosya İşlemleri ve Sistem Komutları](#9-kütüphaneler-add-dosya-i̇şlemleri-ve-sistem-komutları)
10. [Hızlı Başvuru Tablosu ve Sık Karşılaşılan Hatalar](#10-hızlı-başvuru-tablosu-ve-sık-karşılaşılan-hatalar)
11. [Tam Uygulama Örnekleri](#11-tam-uygulama-örnekleri)

---

## 1. Başlangıç, Çalışma Modları ve Derleme

### 1.1 `.ds` Betiklerini Çalıştırma ve Etkileşimli Mod (REPL)

DScript iki farklı modda çalışır:

#### A) Dosya Çalıştırma Modu
Çalıştırılacak dosyaların uzantısı **kesinlikle `.ds`** olmalıdır. Farklı uzantılı (ör. `.txt`) dosyalar reddedilir.
```bash
ds.exe program.ds
```
- Windows üzerinde konsol girdi ve çıktısı otomatik olarak **UTF-8 (`65001`)** kod sayfasına ayarlanır; Türkçe karakterler (`ç, ğ, ı, ö, ş, ü`) sorunsuz görünür.
- Program bittiğinde veya hata aldığında konsol rengi otomatik olarak varsayılana sıfırlanır.
- Betik içinde `kill = false` (veya `kill = 0`) tanımlanmışsa, program bittiğinde pencere hemen kapanmaz ve `"Kapatmak icin herhangi bir tusa basin..."` uyarısıyla tuş bekler.

#### B) Etkileşimli Mod (REPL)
`ds.exe` argümansız çalıştırılırsa etkileşimli komut satırı açılır:
```bash
ds.exe
```
```text
DScript VM v0.7 (.ds) [C++ Bytecode VM] (Cikmak icin 'exit')
>>> x = 10
>>> write(x * 2)
20
>>> exit
```
- Tanımlanan değişkenler, `func` fonksiyonları ve `#add` ile eklenen kütüphaneler aynı oturum boyunca sonraki satırlarda korunur.
- REPL'de `kill()` çalıştırıldığında yalnızca o satır/blok durdurulur ve `>>>` istemine geri dönülür.
- REPL'den çıkmak için `exit` yazılır.

---

### 1.2 `ds.cpp` Dosyasını İkon ile Derleme (Windows / Linux / macOS)

#### Windows (MinGW-w64) ile `.ico` İkonu Gömerek Derleme
1. `ikon.ico` dosyasını `ds.cpp` ile aynı klasöre koy.
2. Aynı klasörde `ikon.rc` adlı bir kaynak dosyası oluştur:
   ```rc
   1 ICON "ikon.ico"
   ```
3. `windres` aracıyla kaynak dosyasını `.o` biçimine derle:
   ```bat
   windres ikon.rc -O coff -o ikon.o
   ```
4. **g++** ile derleyip birleştir (önerilen; statik derleme sayesinde başka bilgisayarlarda ek DLL istemez):
   ```bat
   g++ -std=c++17 -O2 -static -static-libgcc -static-libstdc++ ds.cpp ikon.o -o ds.exe -lshell32 -ladvapi32
   ```
   Alternatif olarak **gcc** ile:
   ```bat
   gcc -std=c++17 -O2 -static ds.cpp ikon.o -o ds.exe -lstdc++ -lshell32 -ladvapi32 -lpthread
   ```
   - `-lshell32`: `ShellExecuteW` (`opf[]` ve `#add sudo` yönetici yükseltmesi) için gereklidir.
   - `-ladvapi32`: Yönetici yetkisi kontrolü (`CheckTokenMembership`) için gereklidir.
   - `-static -static-libgcc -static-libstdc++`: Bağımsız çalışan tek bir `.exe` üretir.

#### Linux / macOS Derleme
```bash
g++ -std=c++17 -O2 ds.cpp -o ds -lpthread
```

---

## 2. Sözdizimi Kuralları, Yorumlar ve Veri Tipleri

### 2.1 Yorumlar, Satır Sonları ve Büyük/Küçük Harf Duyarlılığı

- **İfade Ayrımı:** Komutlar yeni satır (`\n`) ile ayrılır. Noktalı virgül `;` kullanılmaz.
- **Yorum Satırları:** `#` işaretinden satır sonuna kadar olan kısım yorum sayılır (**istisna:** `#add ...` kütüphane yönergeleri).
  ```text
  # Tam satir yorum
  x = 5   # Satir ici yorum
  ```
- **Büyük/Küçük Harf Duyarlılığı:**
  - Anahtar kelimeler (`if`, `elif`, `else`, `while`, `repeat`, `func`, `run`, `return`, `true`, `false`, `and`, `or`), değişken adları ve fonksiyon adları **büyük/küçük harf duyarlıdır**.
  - `color(...)` renk adları ve `key(...)` tuş adları **duyarsızdır** (`"RED"` == `"red"`, `key(W)` == `key(w)`).
- **VM Sınırları:**
  - Tek çağrıda en fazla argüman sayısı: `255`.
  - Tek atlama/döngü bloğu bytecode sınırı: `65.535` bayt.
  - En fazla kullanıcı fonksiyonu: `65.535`.

---

### 2.2 Veri Tipleri ve Kaçış Karakterleri

| Tip | İç Yapı | Örnekler | Açıklama |
| :--- | :--- | :--- | :--- |
| **Sayı (`Number`)** | `double` (64-bit ondalıklı) | `0`, `-42`, `3.1415` | `%.15g` biçiminde yazdırılır (`5.0` → `5`). |
| **Metin (`String`)** | UTF-8 `std::string` | `"merhaba"`, `"a\nb"` | Çift tırnak `"..."` içine yazılır. |
| **Mantıksal (`Boolean`)** | `bool` | `true`, `false` | Karşılaştırmalar, `key(k)` ve dosya komutlarından döner. |
| **Liste (`List`)** | `std::vector<Value>` | `[1, 2, 3]`, `[a, b]` | **1 tabanlı indeksleme** kullanır. Karma tipler tutabilir. |
| **Boş (`Null`)** | `null` | *(dahili)* | Değer üretmeyen komutlar ve boş `return` döndürür. |

#### Metin Kaçış Karakterleri
| İfade | Karşılığı |
| :--- | :--- |
| `\n` | Yeni satır |
| `\t` | Yatay sekme (Tab) |
| `\"` | Çift tırnak (`"`) |
| `\\` | Ters eğik çizgi (`\`) |

> Kapatılmamış tırnak işareti `Kapatilmamis metin (string)!` hatası verir.

#### Doğruluk (Truthiness) Kuralları (`if`, `elif`, `while`, `!`, `and`, `or`)
| Değer | Sonuç |
| :--- | :--- |
| `true` / `false` | `true` / `false` |
| Sayı `0` | `false` |
| Sıfır dışı herhangi bir sayı (`1`, `-3.5`) | `true` |
| Boş metin `""` | `false` |
| Dolu metin (`"abc"`, `"0"`) | `true` |
| Boş liste `[]` | `false` |
| Elemanlı liste (`[0]`, `[false]`) | `true` |
| `null` | `false` |

---

## 3. Değişkenler, Operatörler ve İşlem Önceliği

### 3.1 Değişken Tanımlama, İsimlendirme ve Özel `kill` Değişkeni

Değişkenler ilk değer atandığında otomatik olarak global alanda oluşturulur:
```text
oyuncu = "Ali"
can = 100
hiz = 2.5
aktif = true
```

- **İzin Verilen Karakterler:** Harfler (`a-z`, `A-Z`), rakamlar (ilk karakter olamaz), alt çizgi `_` ve UTF-8 karakterler (`ç, ğ, ı, ö, ş, ü` dahil).
- **Tanımsız Değişkenler:** Değer atanmamış bir değişkeni doğrudan okumak `Tanimsiz degisken '<ad>'` hatası üretir.
- **Yasaklı (Rezerve) İsimler:** `rand` ve `rand1`–`rand65535` isimleri değişken veya fonksiyon adı olarak kullanılamaz.
- **Özel `kill` Değişkeni:**
  - `kill = false` veya `kill = 0` atanırsa program bitince konsol kapanmaz ve tuş bekler.
  - `kill()` komutuyla çakışmaz: parantezsiz `kill` değişkeni ayarlar, `kill()` fonksiyonu ise programı anında durdurur.

---

### 3.2 Aritmetik, Tekli (Unary) ve Metin Birleştirme Operatörleri

#### Aritmetik Operatörler
| Operatör | İşlem | Tip Kuralları | Örnek |
| :--- | :--- | :--- | :--- |
| `+` | Toplama veya Birleştirme | İkisi de sayıysa toplar; taraflardan biri metinse birleştirir | `10 + 5` → `15`, `"Puan: " + 10` → `"Puan: 10"` |
| `-` | Çıkarma | Sayı − Sayı → Sayı | `10 - 3` → `7` |
| `*` | Çarpma | Sayı × Sayı → Sayı | `4 * 2.5` → `10` |
| `/` | Bölme | Sayı ÷ Sayı → Sayı (`0`'a bölme hatası verir) | `10 / 4` → `2.5` |

#### Tekli (Unary) Operatörler
| Operatör | İşlem | Tip Kuralları | Örnek |
| :--- | :--- | :--- | :--- |
| `-x` | İşaret tersleme | Sadece Sayı | `-(5 + 2)` → `-7` |
| `+x` | Artı işareti | Sadece Sayı | `+42` → `42` |
| `!x` | Mantıksal DEĞİL | Her tipte doğruluk değerini tersler → Boolean | `!true` → `false`, `!0` → `true` |

#### Otomatik (Yan Yana) Birleştirme
Aralarında boşluk bırakılarak yan yana yazılan değerler otomatik olarak metne çevrilip birleştirilir:
```text
ad = "Ayse"
puan = 95
mesaj = "Ogrenci: " ad " | Puan: " puan
write(mesaj)   # Ogrenci: Ayse | Puan: 95
```

---

### 3.3 Karşılaştırma ve Mantıksal Operatörler

#### Karşılaştırma Operatörleri (`bool` döndürür)
| Operatör | Anlamı | Kurallar ve Notlar |
| :--- | :--- | :--- |
| `==` veya `=` | Eşittir | Önce tipleri kontrol eder: `1 == "1"` `false`, `true == 1` `false` döner. Listeleri eleman eleman karşılaştırır. Koşul/ifade içinde tek `=` işareti `==` gibi çalışır. |
| `!=` | Eşit değildir | `==` sonucunun tersini döndürür. |
| `<` | Küçüktür | Her iki taraf da Sayı veya her iki taraf da Metin olmalıdır. |
| `>` | Büyüktür | Her iki taraf da Sayı veya her iki taraf da Metin olmalıdır. |
| `<=` | Küçük eşittir | Her iki taraf da Sayı veya her iki taraf da Metin olmalıdır. |
| `>=` | Büyük eşittir | Her iki taraf da Sayı veya her iki taraf da Metin olmalıdır. |

#### Mantıksal Operatörler (Kısa Devre / Short-Circuit, `bool` döndürür)
| Operatör | Anlamı | Davranış |
| :--- | :--- | :--- |
| `and` / `&&` | VE | Sol taraf yanlışsa sağ tarafı çalıştırmadan `false` döndürür; doğruysa sağ tarafın doğruluğunu döndürür. |
| `or` / `||` | VEYA | Sol taraf doğruysa sağ tarafı çalıştırmadan `true` döndürür; yanlışsa sağ tarafın doğruluğunu döndürür. |

---

### 3.4 İşlem Önceliği Tablosu (En Yüksekten En Düşüğe)

| Sıra | Kategori | Operatörler |
| :---: | :--- | :--- |
| 1 (En Yüksek) | Gruplama / Birincil | `(...)`, sabitler, fonksiyon çağrıları, `run(...)` |
| 2 | İndeksleme | `ifade[i]`, `ifade[]` |
| 3 | Tekli | `+`, `-`, `!` |
| 4 | Çarpma / Bölme | `*`, `/` |
| 5 | Toplama / Çıkarma | `+`, `-` |
| 6 | Karşılaştırma | `==`, `=`, `!=`, `<`, `>`, `<=`, `>=` |
| 7 | Mantıksal VE | `and`, `&&` |
| 8 | Mantıksal VEYA | `or`, `||` |
| 9 (En Düşük) | Yan Yana Birleştirme | `<ifade> <ifade>` |

---

## 4. Konsol Girdi, Çıktı ve Ekran Kontrolü

### 4.1 `write(...)` — Ekrana Yazdırma

- **Sözdizimi:** `write(ifade1, ifade2, ...)` (0 ile 255 arası argüman)
- **Dönüş Değeri:** `null`
- **Davranış:** Verilen tüm argümanları metne çevirir, aralarına tek boşluk koyarak ekrana yazar, satır sonu (`\n`) ekler ve çıktıyı hemen temizler (`flush`).
  - Listeler elemanları boşlukla ayrılarak yazdırılır (`[1, 2, 3]` → `1 2 3`).
  - Argümansız `write()` boş bir satır atlar.

```text
write("Yukleniyor...", 100, "%")
write()
sayilar = [10, 20, 30]
write("Liste:", sayilar)
```

---

### 4.2 `a(...)` — Kullanıcıdan Girdi Alma

- **Sözdizimi:** `a()` veya `a(mesaj1, ...)`
- **Dönüş Değeri:** Otomatik dönüştürülen tip (`bool`, `num` veya `str`)
- **Davranış:**
  - Argüman verilirse mesajı yazıp sonuna `" > "` ekler (ör. `Adiniz > `).
  - Argüman verilmezse sadece `"> "` gösterir.
  - Kullanıcının girdiği satırın başındaki/sonundaki boşlukları temizler ve otomatik dönüştürür:
    1. `"true"` → `true` (`Boolean`)
    2. `"false"` → `false` (`Boolean`)
    3. Geçerli sayı (`"42"`, `"-3.5"`) → `Sayı`
    4. Diğer her şey (veya boş giriş `""`) → `Metin`

```text
ad = a("Kullanici adi")
yas = a("Yasiniz")
write("Merhaba", ad, "| Seneye yasiniz:", yas + 1)
```

---

### 4.3 `color(...)` — Yazı Rengini Değiştirme

- **Sözdizimi:** `color(renk_adi)`
- **Parametre:** `Metin` tipinde renk adı (büyük/küçük harf duyarsız).
- **Dönüş Değeri:** `null`
- **Desteklenen Renkler (Türkçe ve İngilizce):**

| Renk | Kabul Edilen İsimler |
| :--- | :--- |
| Varsayılan | `"reset"`, `"default"`, `"normal"`, `"varsayilan"` |
| Kırmızı | `"red"`, `"kirmizi"` |
| Yeşil | `"green"`, `"yesil"` |
| Mavi | `"blue"`, `"mavi"` |
| Sarı | `"yellow"`, `"sari"` |
| Mor | `"purple"`, `"magenta"`, `"mor"` |
| Turkuaz | `"cyan"`, `"turkuaz"` |
| Beyaz | `"white"`, `"beyaz"` |
| Gri | `"gray"`, `"grey"`, `"gri"` |

- **Hata:** Metin olmayan değer veya listede olmayan renk adı `Bilinmeyen renk '...'` hatası verir.
- **Otomatik Sıfırlama:** Betik sonlandığında veya hata oluştuğunda renk otomatik olarak varsayılana döner.

```text
color("yesil")
write("[BASARILI] Islem tamamlandi!")
color("varsayilan")
```

---

### 4.4 `clear()` — Konsol Ekranını Temizleme

- **Sözdizimi:** `clear()`
- **Parametre:** Yok (argüman verilirse `clear() arguman almaz!` hatası verir).
- **Dönüş Değeri:** `null`
- **Davranış:**
  - **Windows:** Harici bir süreç başlatmadan Win32 Console API kullanarak ekran tamponunu temizler, aktif `color(...)` özelliklerini korur ve imleci `(0, 0)` konumuna taşır.
  - **Linux / macOS:** `\033[2J\033[H` ANSI dizisini gönderir.

```text
color("turkuaz")
clear()
write("Ekran temizlendi!")
```

---

### 4.5 `sleep(ms)` — Bekleme / Gecikme

- **Sözdizimi:** `sleep(ms)`
- **Parametre:** `ms` — Milisaniye cinsinden `Sayı`. Sayı değilse `sleep() sadece sayi (milisaniye) kabul eder!` hatası verir.
- **Dönüş Değeri:** `null`
- **Davranış:** İşlemi `ms` milisaniye duraklatır. `ms <= 0` ise beklemeden devam eder.

```text
i = 3
while (i > 0) {
    clear()
    write("Basliyor:", i)
    sleep(1000)
    i = i - 1
}
write("BASLA!")
```

---

## 5. Listeler, İndeksleme ve Uzunluk Ölçümü

### 5.1 Liste Oluşturma ve 1 Tabanlı İndeksleme

- **Oluşturma:**
  - Tek satır: `liste = [10, 20, "otuz", true]`
  - Çok satır:
    ```text
    menu = [
        "Baslat",
        "Ayarlar",
        "Cikis"
    ]
    ```
  - Boş liste: `bos = []`
  - **Tırnaksız Kelime Kolaylığı:** `[...]` içinde tanımlı olmayan kelimeler otomatik olarak metne (`VAR_OR_STR`) dönüşür; tanımlı bir değişken varsa o değişkenin değeri alınır:
    ```text
    elma = [kabuk, cekirdek, sap]   # ["kabuk", "cekirdek", "sap"]
    x = 99
    karisik = [x, bilinmeyen]       # [99, "bilinmeyen"]
    ```

- **İndeksleme (`liste[indeks]` ve `liste[]`):**
  - İndeksler **1'den başlar**: `elma[1]` ilk elemandır, `elma[3]` üçüncü elemandır.
  - `elma[]` (boş köşeli parantez) listenin kendisini ifade eder.
  - **Hatalar:**
    - Tam sayı olmayan indeks (`1.5`, `"a"`) → `Liste indeksi tam sayi olmalidir!`
    - `1`'den küçük veya eleman sayısından büyük indeks → `Liste indeksi sinir disi!`
    - Liste dışındaki bir değeri indeksleme → `Sadece listeler indekslenebilir!`

```text
elma = [kabuk, cekirdek, sap]
write(elma[1])     # kabuk
write(elma[2])     # cekirdek
write(elma[])      # kabuk cekirdek sap
```

---

### 5.2 `add(...)` ve `del(...)` — Listeye Eleman Ekleme ve Silme

İki komut da listeyi yerinde değiştirir ve `null` döndürür.

#### `add` — Sona Eleman Ekleme
- **Sözdizimi:**
  - `add(liste_adi, deger)`
  - `add([liste_adi] deger)` veya `add([liste_adi], deger)`
- **Hata:** Liste tanımsızsa, yasaklı isimse veya tipi liste değilse hata verir.

```text
gorevler = []
add(gorevler, "Uyan")
add([gorevler] "Kod yaz")
add([gorevler], "Test et")
write(gorevler)   # Uyan Kod yaz Test et
```

#### `del` — İndekse Göre Eleman Silme
- **Sözdizimi:**
  - `del(liste_adi, indeks)`
  - `del([liste_adi] indeks)` veya `del([liste_adi], indeks)`
- **Hata:** Liste değilse, indeks tam sayı değilse veya sınır dışındaysa hata verir.

```text
del(gorevler, 2)      # "Kod yaz" silinir
del([gorevler] 1)     # "Uyan" silinir
write(gorevler)       # Test et
```

---

### 5.3 `len(...)` ve `length(...)` — Uzunluk Ölçümü

- **Sözdizimi:** `len(ifade)` veya `length(ifade)` (birebir eşdeğer, 1 argüman alır)
- **Dönüş Değeri:** `Sayı`
  - **Liste için:** Listedeki eleman (kelime/öğe) sayısını döndürür.
  - **Metin için:** **UTF-8 karakter sayısını** döndürür (`ç, ğ, ı, ö, ş, ü` gibi karakterlerin her biri `1` karakter sayılır).
- **Hata:** Sayı, Boolean veya Null verilirse `len()/length() sadece liste veya metin kabul eder!` hatası fırlatır.

```text
elma = [kabuk, cekirdek, sap]

write(length(elma[]))    # 3 (listedeki eleman sayisi)
write(len(elma))         # 3
write(length(elma[1]))   # 5 ("kabuk" 5 harf)
write(length(elma[2]))   # 8 ("cekirdek" 8 harf)
write(len("İstanbul"))   # 8 (UTF-8 uyumlu)
```

---

## 6. Akış Kontrolü, Döngüler ve Sonlandırma

### 6.1 `if`, `elif`, `else` ve `else if`

- **Koşul Parantezleri:** `if` ve `elif` koşullarında hem `(...)` hem `[...]` kullanılabilir. Koşul içinde `=` işareti `==` anlamına gelir.
- **Desteklenen Kullanımlar:**
  1. Standart `if ... elif ... else`:
     ```text
     sicaklik = 22
     if (sicaklik >= 30) {
         write("Sicak")
     } elif (sicaklik >= 20) {
         write("Ilik")
     } elif (sicaklik >= 10) {
         write("Serin")
     } else {
         write("Soguk")
     }
     ```
  2. `else if` zinciri:
     ```text
     if (a == 1) {
         write("Bir")
     } else if (a == 2) {
         write("Iki")
     } else {
         write("Diger")
     }
     ```
  3. Köşeli parantezli koşul:
     ```text
     if [key(w) = true] {
         write("w")
     }
     ```
  4. Tek süslü parantez içi `else`:
     ```text
     if (hazir) {
         write("Evet")
     else
         write("Hayir")
     }
     ```

---

### 6.2 `while` Döngüsü

- **Sözdizimi:** `while (kosul) { ... }` veya `while [kosul] { ... }`
- **Davranış:** Her tur başında `kosul` değerlendirilir; doğru (`truthy`) olduğu sürece blok tekrarlanır.

```text
sayac = 1
while (sayac <= 5) {
    write("Adim:", sayac)
    sayac = sayac + 1
}
```

---

### 6.3 `repeat` Döngüsü

- **Sözdizimi:** `repeat (sayi) { ... }` veya `repeat [sayi] { ... }`
- **Davranış:**
  - Tekrar sayısı döngü başlamadan **bir kez** hesaplanır ve tam sayıya çevrilir. `<= 0` ise döngü hiç çalışmaz.
  - İç içe `repeat` döngülerini destekler.
- **Hata:** Sayı dışında bir değer verilirse `repeat() sadece sayi kabul eder!` hatası verir.

```text
repeat (3) {
    repeat (2) {
        write("Ic ice tekrar!")
    }
}
```

---

### 6.4 `kill()` — Programı Anında Sonlandırma

- **Sözdizimi:** `kill()` (argüman almaz)
- **Davranış:** Bulunduğu noktada (`if`, `while`, `repeat` veya `func` içi fark etmeksizin) tüm betiği anında durdurur.
  - Dosya çalıştırmada program o satırda sonlanır (öncesinde `kill = false` atanmışsa kapanışta yine tuş bekler).
  - REPL modunda sadece o an çalışan komutu kesip `>>>` satırına döner.
- **Hata:** Argüman verilirse `kill() arguman almaz!` hatası verir.

```text
repeat (100) {
    cevap = a("Cikmak icin dur yaz")
    if (cevap == "dur") {
        write("Program bitiriliyor.")
        kill()
    }
}
```

---

## 7. Kullanıcı Tanımlı Fonksiyonlar (`func`, `run`, `return`)

### 7.1 `func` ile Fonksiyon Tanımlama

Fonksiyonlar kendi bytecode bloklarına derlenir ve tanım satırı çalıştırıldığında kaydedilir. REPL oturumu boyunca hafızada kalır.

#### Desteklenen Tanım Biçimleri
1. **Parametresiz (parantez içi isim):**
   ```text
   func(abc) {
       write("abc")
   }
   ```
2. **Parametreli (parantez içi isim ve parametreler):**
   ```text
   func(topla, x, y) {
       return x + y
   }
   ```
3. **Standart başlık biçimi:**
   ```text
   func selamla(isim) {
       write("Merhaba,", isim)
   }
   ```

- **Kısıtlama:** `rand` ve `randN` fonksiyon adı olarak kullanılamaz.

---

### 7.2 `run` ile Çalıştırma ve `return` ile Değer Döndürme

- **Çağrı Sözdizimi:**
  - `run(fonksiyon_adi)`
  - `run(fonksiyon_adi, arg1, arg2, ...)`
- **Dönüş (`return`):**
  - `return ifade` → Fonksiyonu sonlandırır ve `ifade` değerini döndürür.
  - `return` → Fonksiyonu sonlandırır ve `null` döndürür.
  - `return` yazılmadan `}` sonuna gelinirse otomatik `null` döner.
- **Kapsam ve Özyineleme (Recursion):**
  - Parametre değişkenlerinin eski değerleri çağrı başında saklanır ve çıkışta geri yüklenir; bu sayede **özyinelemeli (recursive) fonksiyonlar** dışarıdaki parametre değerlerini bozmadan güvenle çalışır.
  - Parametre dışındaki değişkenler global alanı paylaşır.
  - `func` bloğu dışında `return` yazmak `'return' sadece func blogu icinde kullanilabilir!` hatası verir.
  - Tanımsız fonksiyon çağırmak `Tanimsiz fonksiyon '<ad>'` hatası verir.
  - Eksik/fazla argüman göndermek `'<ad>' fonksiyonu N arguman bekler!` hatası verir.

**Özyinelemeli Örnek (Faktöriyel):**
```text
func(faktoriyel, n) {
    if (n <= 1) {
        return 1
    }
    return n * run(faktoriyel, n - 1)
}

write("5! =", run(faktoriyel, 5))   # 120
```

---

## 8. Rastgele Sayılar ve Gerçek Zamanlı Tuş Okuma

### 8.1 `rand(min, max)` ve `randN(min, max)`

- **Altyapı:** `std::random_device` ve yüksek çözünürlüklü saat ile beslenen `std::mt19937`.
- **Parametreler:** 2 sayı (`min`, `max`). Tam sayıya dönüştürülür; `min > max` ise otomatik yer değiştirilir.
- **Kullanım Şekilleri:**
  - `rand(min, max)` → `[min, max]` aralığında **tek bir** rastgele tam sayı döndürür.
  - `randN(min, max)` (`1 <= N <= 65535`, ör. `rand6(1, 49)`) → `N` elemanlı rastgele sayı **listesi** döndürür.
- **Hatalar:** Sayı dışında argüman veya 2'den farklı argüman sayısı hata üretir.

```text
zar = rand(1, 6)
kupon = rand6(1, 49)
write("Zar:", zar)
write("6 sayi:", kupon)
write("Ilk sayi:", kupon[1])
```

---

### 8.2 `key(...)` ve `key()`

#### Mod 1: Beklemeden Tuş Durumu Kontrolü (`key(tus_adi)`)
- **Sözdizimi:** `key(w)` veya `key("w")`
- **Dönüş Değeri:** Tuş o anda basılıysa `true`, değilse `false`.
- **Tırnaksız Kolaylık:** `key(w)` gibi tırnaksız yazımda `w` değişkeni tanımlıysa değeri alınır, değilse `"w"` metni olarak kullanılır.
- **Platform:** Windows'ta `GetAsyncKeyState`, Linux/macOS'ta bloklamayan `termios` + `select` kullanır.

#### Mod 2: Tuş Bekleme (`key()`)
- **Sözdizimi:** `key()` (argümansız)
- **Dönüş Değeri:** Kullanıcı bir tuşa basana kadar bekler ve basılan tuşun küçük harfli adını metin olarak döndürür (`"w"`, `"enter"`, `"space"`, `"esc"`, `"up"`, `"down"`, `"left"`, `"right"`, `"tab"`, `"backspace"`).

#### Desteklenen Tuş Adları (Büyük/Küçük Harf Duyarsız)
| Kategori | Kabul Edilen İsimler |
| :--- | :--- |
| Harfler | `a` – `z` |
| Rakamlar | `0` – `9` |
| Boşluk | `"space"`, `"bosluk"`, `" "` |
| Enter | `"enter"`, `"return"` |
| Esc | `"esc"`, `"escape"` |
| Silme / Tab | `"backspace"`, `"sil"`, `"tab"` |
| Değiştiriciler | `"shift"`, `"ctrl"`, `"control"`, `"alt"` |
| Yön Tuşları | `"up"`, `"yukari"`, `"down"`, `"asagi"`, `"left"`, `"sol"`, `"right"`, `"sag"` |
| Fonksiyon Tuşları | `"f1"` – `"f12"` |
| Noktalama | `"-"`, `"+"`, `"."`, `","` |

---

## 9. Kütüphaneler (`#add`), Dosya İşlemleri ve Sistem Komutları

### 9.1 `#add` Yönerge Kuralları

İsteğe bağlı kütüphaneleri ve yönetici yetkisini etkinleştirir (`#` ile `add` arasında boşluk bırakılmaz):
```text
#add math+
#add frafw
#add sudo
```
- Bilinmeyen bir kütüphane adı `Bilinmeyen kutuphane '#add <ad>'` hatası verir.
- İlgili `#add` eklenmeden kütüphane komutu kullanılırsa hatırlatma hatası verilir.

---

### 9.2 Matematik Kütüphanesi (`#add math+`)

`#add math+` (veya `#add math`) ile etkinleşir.

| Komut | Argüman | Açıklama ve Kurallar | Örnek | Çıktı |
| :--- | :--- | :--- | :--- | :--- |
| `sqrt(x)` | 1 Sayı | Karekök alır (`x < 0` ise hata verir). | `sqrt(49)` | `7` |
| `abs(x)` | 1 Sayı | Mutlak değer (`\|x\|`). | `abs(-42.5)` | `42.5` |
| `floor(x)` | 1 Sayı | Aşağı yuvarlar. | `floor(3.9)` | `3` |
| `ceil(x)` | 1 Sayı | Yukarı yuvarlar. | `ceil(3.1)` | `4` |
| `round(x)` | 1 Sayı | En yakın tam sayıya yuvarlar. | `round(3.5)` | `4` |
| `pow(t, u)` | 2 Sayı | Üs alır (`t^u`). | `pow(2, 10)` | `1024` |

```text
#add math+

a = 3
b = 4
hipotenus = sqrt(pow(a, 2) + pow(b, 2))
write("Hipotenus:", hipotenus)   # 5
```

---

### 9.3 Dosya İşlemleri Kütüphanesi (`#add frafw`)

`#add frafw` ile etkinleşir. Tüm dosya komutları hem `[...]` hem `(...)` parantezlerini kabul eder. İlk argüman (dosya yolu) için tırnaklı metin (`"huhu.txt"`), değişken (`dosya`) veya uzantılı tırnaksız ad (`huhu.txt`) yazılabilir.

> Yolda boşluk varsa veya `C:\...` gibi sürücü harfi içeriyorsa her zaman çift tırnak kullanın: `"C:\\klasor\\dosya.txt"` veya `"C:/klasor/dosya.txt"`.

#### 1) `crf[yol]` — Dosya Oluşturma
- **Davranış:** Yeni boş bir dosya oluşturur (dosya zaten varsa içeriğini sıfırlar).
- **Dönüş Değeri:** `true`
- **Hata:** Yol açılamazsa `Dosya olusturulamadi '...'` hatası verir.
```text
#add frafw
crf["huhu.txt"]
```

#### 2) `wrf[yol, icerik]` / `wrf[yol, icerik, ekle]` — Dosyaya Yazma
- **Parametreler:**
  1. `yol` — Hedef dosya adı (`Metin`).
  2. `icerik` — Yazılacak değer (her tip otomatik metne çevrilir).
  3. `ekle` *(isteğe bağlı)* — `true` (veya doğru bir değer) verilirse sonuna ekler; verilmezse dosyanın üzerine yazar.
- **Dönüş Değeri:** `true`
```text
#add frafw
wrf["huhu.txt", "huhu"]
wrf["huhu.txt", "\nikinci satir", true]
```

#### 3) `rdf[yol]` — Dosya Okuma
- **Davranış:** Dosyayı ikili (binary) modda tamamen okur.
  - **Tek başına satırda yazılırsa (`rdf["huhu.txt"]`):** İçeriği okur ve **ekrana yazdırır**.
  - **Değişken/ifade içinde yazılırsa (`s = rdf["huhu.txt"]`, `write(rdf["huhu.txt"])`):** Çift yazdırma yapmaz, içeriği `Metin` olarak döndürür.
- **Hata:** Dosya bulunamaz/okunamazsa `Dosya okunamadi '...'` hatası verir.
```text
#add frafw
rdf["huhu.txt"]                 # Okur ve ekrana basar
metin = rdf["huhu.txt"]         # Sadece degiskene atar
write("Karakter:", len(metin))
```

#### 4) `dtf[yol]` — Dosya Silme
- **Davranış:** Belirtilen dosyayı siler.
- **Dönüş Değeri:** `true`
- **Hata:** Dosya yoksa veya başka bir program tarafından kilitliyse `Dosya silinemedi '...'` hatası verir.
```text
#add frafw
dtf["huhu.txt"]
```

---

### 9.4 `opf[yol]` — Dosya veya Program Başlatma

- **Sözdizimi:** `opf[yol]` veya `opf(yol)` (`#add frafw` gerektirmez)
- **Dönüş Değeri:** `true`
- **Davranış:** Dosyayı, uygulamayı veya web bağlantısını işletim sisteminin varsayılan programıyla açar/çalıştırır (Windows: `ShellExecuteW`, macOS: `open`, Linux: `xdg-open`).
- **Hata:** Dosya başlatılamazsa `Dosya acilamadi/calistirilamadi '...'` hatası verir.

```text
opf[xxx.mp4]
opf["yeni video.mp4"]
opf["https://example.com"]
```

---

### 9.5 `#add sudo` — Yönetici Yetkisi İsteme

- **Sözdizimi:** `#add sudo`
- **Davranış:** Derlenmiş bytecode çalıştırılmadan önce kontrol edilir:
  - **Windows:** Sürecin Yönetici (`Administrator`) yetkisine sahip olup olmadığına bakar. Yetkili değilse betiğin tam yolunu ve mevcut çalışma klasörünü koruyarak Windows UAC penceresiyle (`runas`) `ds.exe`'yi yeniden başlatır ve yetkisiz eski süreci kapatır.
  - **Linux / macOS:** `root` (`euid == 0`) kontrolü yapar; değilse `sudo` ile çalıştırılmasını isteyen bir hata verir.
- **Hata:** UAC penceresi kullanıcı tarafından reddedilirse `Yonetici yetkisi alinamadi (UAC reddedildi veya basarisiz oldu)!` hatası verir.

```text
#add sudo
#add frafw

kill = false
crf["C:/Windows/Temp/yetki_testi.txt"]
wrf["C:/Windows/Temp/yetki_testi.txt", "Yonetici izni basarili"]
rdf["C:/Windows/Temp/yetki_testi.txt"]
dtf["C:/Windows/Temp/yetki_testi.txt"]
```

---

## 10. Hızlı Başvuru Tablosu ve Sık Karşılaşılan Hatalar

### 10.1 Tüm Komutların Özeti

| Komut | Gerekli Kütüphane | Argümanlar | Dönüş |
| :--- | :--- | :--- | :--- |
| `write(...)` | Dahili | `0..255` herhangi | `null` |
| `a(...)` | Dahili | `0..255` herhangi | `bool` / `num` / `str` |
| `color(renk)` | Dahili | `1` metin | `null` |
| `clear()` | Dahili | `0` | `null` |
| `sleep(ms)` | Dahili | `1` sayı | `null` |
| `len(x)` / `length(x)` | Dahili | `1` liste veya metin | `sayı` |
| `add(liste, deger)` | Dahili | `2` | `null` |
| `del(liste, indeks)` | Dahili | `2` | `null` |
| `key(tus)` / `key()` | Dahili | `0` veya `1` | `bool` / `str` |
| `rand(a, b)` / `randN(a, b)` | Dahili | `2` sayı | `sayı` / `liste` |
| `kill()` | Dahili | `0` | *(programı durdurur)* |
| `opf[yol]` | Dahili | `1` yol | `bool` |
| `func(ad, ...){}` | Dahili | tanım | *(fonksiyonu kaydeder)* |
| `run(ad, ...)` | Dahili | ad + argümanlar | dönüş değeri / `null` |
| `sqrt(x)`, `abs(x)`, `floor(x)`, `ceil(x)`, `round(x)`, `pow(t, u)` | `#add math+` | `1` veya `2` sayı | `sayı` |
| `crf[p]`, `wrf[p, s, e?]`, `rdf[p]`, `dtf[p]` | `#add frafw` | `1..3` | `bool` / `str` |
| `#add sudo` | Yönerge | — | *(yetki yükseltir)* |

### 10.2 Sık Karşılaşılan Hatalar

| Hata Mesajı | Nedeni ve Çözümü |
| :--- | :--- |
| `Sadece '.ds' uzantili dosyalar calistirilabilir!` | Dosya uzantısını `.ds` yapın. |
| `Tanimsiz degisken 'x'` | `x` değişkenini okumadan önce değer atayın. |
| `sqrt() kullanmak icin '#add math+' eklemelisiniz!` | Matematik fonksiyonlarından önce `#add math+` ekleyin. |
| `crf[] kullanmak icin '#add frafw' eklemelisiniz!` | Dosya komutlarından önce `#add frafw` ekleyin. |
| `Liste indeksi sinir disi!` | Liste indeksleri **1'den** başlar (`1` .. `length(liste)`). |
| `'rand' degisken adi olarak kullanilamaz!` | `rand` veya `rand<sayi>` dışında bir isim seçin. |

---

## 11. Tam Uygulama Örnekleri

### 11.1 Dosya İşlemleri, Listeler ve Matematik Örneği
```text
#add math+
#add frafw

kill = false

elma = [kabuk, cekirdek, sap]
write("Liste:", elma[])
write("Eleman sayisi:", length(elma[]))
write("Ilk eleman uzunlugu:", length(elma[1]))

add(elma, yaprak)
write("Ekleme sonrasi:", length(elma[]), "->", elma[])
del(elma, 2)
write("2. silindikten sonra:", elma[])

write("sqrt(144) =", sqrt(144), "| pow(2, 5) =", pow(2, 5))

crf["huhu.txt"]
wrf["huhu.txt", "huhu"]
wrf["huhu.txt", " - guncellendi", true]
write("Dosya icerigi:")
rdf["huhu.txt"]
icerik = rdf["huhu.txt"]
write("Kaydedilen uzunluk:", len(icerik))
dtf["huhu.txt"]
write("Temizlik tamamlandi.")
```

### 11.2 Gerçek Zamanlı Klavye İzleyici ve Fonksiyon Örneği
```text
clear()

func(baslik) {
    color("turkuaz")
    write("=== Canli Klavye Izleyici ===")
    color("sari")
    write("W/A/S/D tuslarina basin, C ile temizleyin, ESC ile cikin.")
    color("varsayilan")
}

run(baslik)

while (true) {
    if [key(w) = true] {
        color("yesil")
        write("w")
        sleep(120)
    } elif [key(a) = true] {
        color("mavi")
        write("a")
        sleep(120)
    } elif [key(s) = true] {
        color("mor")
        write("s")
        sleep(120)
    } elif [key(d) = true] {
        color("sari")
        write("d")
        sleep(120)
    } elif [key(c) = true] {
        clear()
        run(baslik)
        sleep(150)
    } elif [key(esc) = true] {
        color("kirmizi")
        write("kill() ile cikiliyor...")
        color("varsayilan")
        kill()
    }
    sleep(20)
}
```