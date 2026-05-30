# Thread Pool Tabanlı Paralel Görev İşleyici

POSIX thread yapısı kullanılarak ortak iş kuyruğundan görev alan ve bu görevleri paralel biçimde işleyen bir thread pool sistemi. Sistem programlama dersi proje ödevi.

## Amaç

Bu projede C dili ve POSIX/Linux API kullanılarak bir thread pool sistemi geliştirilmiştir. Sistem:

- Belirli sayıda worker thread başlatır
- Ortak bir iş kuyruğunu mutex ve condition variable ile korur
- Producer-consumer modeliyle çalışır
- 3 farklı görev tipini destekler (PRIME, LINECOUNT, CHARCOUNT)
- Loglama ve hata yönetimi yapar
- Performans ölçümü sunar
- Graceful shutdown ile düzgün kapanır

## Proje Yapısı

```
thread-pool-project/
├── src/
│   ├── main.c           # Giris noktasi, gorev yukleme, kapanis
│   ├── queue.c          # Circular array tabanli is kuyrugu
│   ├── thread_pool.c    # Worker thread yonetimi
│   ├── task.c           # Gorev parsing ve isleme mantigi
│   ├── logger.c         # Thread-safe loglama
│   └── utils.c          # Yardimci fonksiyonlar
├── include/
│   ├── common.h         # Ortak sabitler ve enum'lar
│   ├── queue.h
│   ├── thread_pool.h
│   ├── task.h
│   ├── logger.h
│   └── utils.h
├── test_files/
│   ├── file1.txt
│   ├── file2.txt
│   └── file3.txt
├── tasks.txt            # Gorev listesi
├── Makefile
├── LICENSE
└── README.md
```

## Kullanılan Sistem Programlama Kavramları

- **POSIX Threads**: `pthread_create`, `pthread_join`
- **Mutex**: `pthread_mutex_t` ile kritik bölge koruması
- **Condition Variable**: `pthread_cond_t` ile bekleme/uyandırma
- **Producer-Consumer Model**: main thread producer, worker'lar consumer
- **Shared Queue**: paylaşımlı circular array kuyruk
- **Synchronization**: mutex + condition variable kombinasyonu
- **Graceful Shutdown**: shutdown flag + `pthread_cond_broadcast`
- **Thread-Safe Logging**: ayrı `log_mutex` ile log dosyası koruması
- **Performance Measurement**: `clock_gettime(CLOCK_MONOTONIC, ...)`

## Kurulum ve Çalıştırma

### Gereksinimler
- GCC veya Clang (C99 destekleyen herhangi bir C derleyicisi)
- POSIX uyumlu sistem (Linux, macOS, WSL)
- GNU Make

### Klonlama ve Derleme

```bash
git clone https://github.com/<cobangokhan>/thread-pool-project.git
cd thread-pool-project
make
```

### Çalıştırma

```bash
./thread_pool tasks.txt 4
```

- İlk argüman: görev dosyası yolu
- İkinci argüman: thread sayısı

## Görev Dosyası Formatı

`tasks.txt` her satırı bir görev olacak şekilde aşağıdaki formatta yazılır:

```
PRIME 97
LINECOUNT test_files/file1.txt
CHARCOUNT test_files/file2.txt
```

- `PRIME N` → N sayısının asal olup olmadığını kontrol eder
- `LINECOUNT dosya` → dosyadaki satır sayısını bulur
- `CHARCOUNT dosya` → dosyadaki karakter sayısını bulur
- `#` ile başlayan satırlar yorum kabul edilir, boş satırlar atlanır

## Örnek Çıktı

```
[Thread 1] Task 1: 97 is prime
[Thread 2] Task 2: 100 is not prime
[Thread 3] Task 3: 7919 is prime
[Thread 4] Task 4: test_files/file1.txt has 5 lines
...

=== Thread Pool Summary ===
Total tasks loaded     : 10
Total tasks processed  : 10
Thread count           : 4
Maximum queue size     : 4
Total execution time   : 0.73 ms
Average task time      : 0.07 ms

Thread usage:
Thread 1 -> 3 tasks
Thread 2 -> 2 tasks
Thread 3 -> 4 tasks
Thread 4 -> 1 tasks
```

## Performans Testi

30 görevlik (15'i büyük asal sayı kontrolü, 5'i dosya işlemi, 10'u büyük asal sayı) yük testi sonuçları:

| Thread Sayısı | Toplam Süre | Hızlanma | Max Queue Size |
|---------------|-------------|----------|----------------|
| 1             | 1.69 ms     | 1.00x    | 29             |
| 2             | 1.01 ms     | 1.67x    | 28             |
| 4             | 1.52 ms     | 1.11x    | 15             |

**Yorum:** 1 → 2 thread geçişinde belirgin hızlanma (~1.67x) gözlemlenmiştir. Bu, producer-consumer modelinin doğru çalıştığını gösterir. 4 thread'de hızlanmanın azalması, bireysel görevlerin çok hızlı tamamlanması (mikrosaniye düzeyinde) ve thread oluşturma/senkronizasyon overhead'inin baskın hale gelmesinden kaynaklanmaktadır. Daha uzun süren görevler için 4+ thread'de doğrusal hızlanma beklenir.

Maximum queue size değerinin thread sayısı arttıkça düşmesi (29 → 15), worker thread'lerin kuyruktan görevleri daha hızlı çektiğinin göstergesidir.

## Log Dosyası

Sistem çalışırken tüm önemli olaylar `log.txt` dosyasına yazılır:

```
[2026-05-11 13:55:40] [INFO] System starting with 4 threads
[2026-05-11 13:55:40] [INFO] Queue initialized (capacity 100)
[2026-05-11 13:55:40] [INFO] Thread 1 started
[2026-05-11 13:55:40] [INFO] Task 1 added to queue (PRIME)
[2026-05-11 13:55:40] [INFO] Thread 1 processing task 1 (PRIME)
[2026-05-11 13:55:40] [INFO] Task 1 completed in 0.02 ms: 97 is prime
[2026-05-11 13:55:40] [INFO] System shutting down
```

Log seviyeleri: `INFO`, `WARNING`, `ERROR`

## Testler

Proje aşağıdaki senaryolarda test edilmiştir:

- **Normal kullanım**: 10 görevlik temiz test dosyası
- **Yük testi**: 30 görevlik büyük asal sayı testi
- **Geçersiz görev tipi**: `INVALID_TASK 5` → atlanır, warning loglanır
- **Geçersiz argüman**: `PRIME notanumber`, `PRIME 1` → atlanır
- **Olmayan dosya**: `LINECOUNT yokboylebirdosya.txt` → FILE_ERROR, ekrana ve log'a yazılır
- **Yanlış kullanım**: argümansız çağrı, negatif thread sayısı → kullanım mesajı verilir
- **Farklı thread sayıları**: 1, 2, 4 thread karşılaştırması

Tüm hata senaryolarında sistem crash etmeden düzgün şekilde devam etmiştir.

## Karşılaşılan Problemler ve Çözümler

| Problem | Çözüm |
|---------|-------|
| Race condition: birden fazla thread kuyruğa eş zamanlı erişimi | `pthread_mutex_t` ile critical section koruması |
| Kuyruk boşken worker'ların CPU yakması (busy wait) | `pthread_cond_wait(&not_empty, ...)` ile uyutma |
| Kuyruk dolduğunda producer'ın taşma yapması | `pthread_cond_wait(&not_full, ...)` ile producer'ı bekletme |
| Sistem kapanırken worker'ların sonsuz beklemesi | `shutdown` flag + `pthread_cond_broadcast` ile tüm worker'ları uyandırma |
| Log dosyasına eş zamanlı yazımda karışma | Ayrı `log_mutex` ile log fonksiyonu thread-safe yapıldı |
| İstatistik sayaçlarının (total_processed, thread_task_counts) bozulması | Ayrı `stats_mutex` ile koruma |

## Görev Dağılımı (3 Kişilik)

| Kişi | Sorumluluk | Ana Dosyalar |
|------|-----------|--------------|
| 1. Kişi | Kuyruk ve senkronizasyon altyapısı | `queue.c/h`, `task.h` |
| 2. Kişi | Thread pool ve worker yönetimi | `thread_pool.c/h`, `main.c` thread kısmı |
| 3. Kişi | Görev işleme, loglama, performans, README | `task.c`, `logger.c/h`, `utils.c/h`, testler |

## Lisans

MIT License. Detaylar için `LICENSE` dosyasına bakınız.