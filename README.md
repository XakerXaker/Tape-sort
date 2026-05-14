# Tape Sort

Консольное приложение для сортировки данных на ленточном устройстве хранения
с ограничением по оперативной памяти (внешняя сортировка слиянием).

## Сборка

```bash
cmake -B build -DBUILD_TESTS=ON
cmake --build build
```

## Запуск

```bash
# Сортировка (входной/выходной — текстовые файлы, одно число на строку)
./build/tape_sort input.txt output.txt [-m <память_байт>] [-c <конфиг>]

# Примеры
./build/tape_sort input.txt output.txt                  # 64 MB RAM, config.cfg
./build/tape_sort input.txt output.txt -m 1024           # 1 KB RAM
./build/tape_sort input.txt output.txt -c my_config.cfg  # свой конфиг
```

## Конфигурация задержек

Файл `config.cfg` (key=value, без перекомпиляции):

```
read_delay_ms   = 0
write_delay_ms  = 0
rewind_delay_ms = 0
shift_delay_ms  = 0
```

## Тесты

```bash
cd build && ctest --output-on-failure
```