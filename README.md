# LUCIFER CLI

CLI-обёртка для исторического блочного шифра IBM LUCIFER из исходников книги Брюса Шнайера. Предназначена для демонстрационных целей.

## Сборка

### GCC (MinGW или другой GCC под Windows)

```powershell
# из папки проекта
gcc -O2 -Wall -Wextra -std=c89 -x c LUCIFER.C cli.c -o lucifer.exe
```

- Вариант алгоритма ENHANCE (необязательно):
```powershell
gcc -O2 -Wall -Wextra -std=c89 -DENHANCE -x c LUCIFER.C cli.c -o lucifer.exe
```

### MSVC (Developer PowerShell)

```powershell
./build.ps1
```

### CMake

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Использование

```text
lucifer (-e|-d) -k <key> [-i infile] [-o outfile]

Опции:
  -e              Шифрование (PKCS#7 паддинг)
  -d              Дешифрование (снятие PKCS#7 паддинга)
  -k <key>        Ключ 16 байт: 32 шестн. символа или строка длиной ровно 16
  -i <infile>     Входной файл (по умолчанию stdin)
  -o <outfile>    Выходной файл (по умолчанию stdout)
```

- Режим шифрования: «сырой» ECB с PKCS#7 паддингом (для удобства работы с файлами).
- Ключ в hex: 32 символа 0-9a-fA-F, например `000102...0f`.
- Ключ-строка: должна быть ровно 16 байт (16 ASCII-символов).
- Вариант `ENHANCE` можно включить флагом компиляции `-DENHANCE`.

## Примеры

Шифрование файла с hex-ключом и запись в `cipher.bin`:

```powershell
./lucifer -e -k 000102030405060708090a0b0c0d0e0f -i plain.txt -o cipher.bin
```

Дешифрование обратно в текст:

```powershell
./lucifer -d -k 000102030405060708090a0b0c0d0e0f -i cipher.bin -o recovered.txt
```

Использование ключа-строки (ровно 16 символов):

```powershell
./lucifer -e -k "SixteenCharKey!!" -i plain.txt -o cipher.bin
```

## Быстрый тест (round-trip)

```powershell
# создать тестовый файл (без перевода строки)
Set-Content -Encoding ascii -NoNewline -Path plain.txt -Value "Hello LUCIFER!"

# шифрование и дешифрование
./lucifer -e -k 000102030405060708090a0b0c0d0e0f -i plain.txt -o cipher.bin
./lucifer -d -k 000102030405060708090a0b0c0d0e0f -i cipher.bin -o recovered.txt

# побайтное сравнение (через cmd)
cmd /c fc /b plain.txt recovered.txt
```

Ожидается отсутствие различий.

## Файлы

- `LUCIFER.C`, `LUCIFER.H` — исходная реализация шифра LUCIFER
- `cli.c` — CLI-обёртка (ECB + PKCS#7)
- `build.ps1` — сборка MSVC
- `CMakeLists.txt` — сборка через CMake

## Отказ от ответственности

LUCIFER — исторический шифр и не предназначен для современной криптографии в продакшн. Используйте только в учебных целях.
