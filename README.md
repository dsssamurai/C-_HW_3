# dlog

Отложенный логгер для КДЗ-3 по C++17. Сообщения копятся в очереди и выводятся при вызове `flush()`.

## Запуск

Нужны CMake 3.10+ и компилятор с поддержкой C++17. Из корня проекта:

```bash
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug -j && ./build-debug/demo # Debug
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release -j && ./build-release/demo # Release
```

Демо в `apps/demo.cpp` показывает очередь, фильтр уровней и общий логгер `dlog::log`.