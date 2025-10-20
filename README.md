# Сборщик мусора для среды времени исполнения языка программирования Stella

Реализация инкрементального копирующего сборщика мусора на основе алгоритма Бейкера с использованием semi-DFS для обхода объектов.

## Инструкция по сборке
```bash
sudo docker run -i fizruk/stella compile <test_cases/factorial.st> factorial.c
```
```bash
gcc -std=c11 -DSTELLA_GC_STATS -DSTELLA_RUNTIME_STATS factorial.c stella/runtime.c stella/gc.c -o factorial
```
```bash
echo 10 | ./factorial
```

## Описание вывода статистик

1. **Total memory allocation**	- общий объем выделенной памяти за время работы программы (байты и объекты)
2. **Maximum residency** - максимальный объем памяти, одновременно находившейся в использовании
3. **Total memory use** - количество операций чтения и записи в управляемой памяти
4. **Total GC cycles** - общее количество выполненных циклов сборки мусора
5. **Total allocated fields in Stella objects** - это общее количество всех полей, выделенных во всех объектах Stella за время выполнения программы

## Пример вывода
```
------------------------------------------------------------
Garbage collector (GC) statistics:
Total memory allocation: 415417328 bytes (25963563 objects)
Maximum residency:       134217728 bytes (8388606 objects)
Total memory use:        64397696 reads and 0 writes
Total GC cycles:         6

------------------------------------------------------------
Stella runtime statistics:
Total allocated fields in Stella objects: 25963603 fields
```
## Сборка с логированием

```bash
gcc -std=c11 -DSTELLA_GC_DEBUG -DSTELLA_GC_STATS -DSTELLA_RUNTIME_STATS factorial.c stella/runtime.c stella/gc.c -o factorial
```

## Пример вывода

```
========================================
         GC STATE DUMP
========================================

=== GC Internal State ===
Total GC cycles:        6
Current objects:        7361000
Current memory used:    117776024 bytes
Memory read operations: 64397696
Memory write operations:0

=== GC Roots ===
GC Root pointers (0 roots):

=== Current Heap Space ===
Range: 0x589f60a1e180 - 0x589f687c0560 (Size: 131736544 bytes)
Used memory:  115294840 bytes (87%)
Free memory:  16441704 bytes (12%)
Total memory: 131736544 bytes

Objects in Current:
    Object 0x589f60a1e180: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e190 (current-space)
    Object 0x589f60a1e190: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e1a0 (current-space)
    Object 0x589f60a1e1a0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e1b0 (current-space)
    Object 0x589f60a1e1b0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e1c0 (current-space)
    Object 0x589f60a1e1c0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e1d0 (current-space)
    Object 0x589f60a1e1d0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e1e0 (current-space)
    Object 0x589f60a1e1e0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e1f0 (current-space)
    Object 0x589f60a1e1f0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e200 (current-space)
    Object 0x589f60a1e200: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e210 (current-space)
    Object 0x589f60a1e210: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e178 (ZERO)
    Object 0x589f60a1e220: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e178 (ZERO)
    Object 0x589f60a1e230: TAG=FN, fields=1
    Field[0] = 0x589f60a1890a (global/static)
    Object 0x589f60a1e240: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e250 (current-space)
    Object 0x589f60a1e250: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e260 (current-space)
    Object 0x589f60a1e260: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e270 (current-space)
    Object 0x589f60a1e270: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e280 (current-space)
    Object 0x589f60a1e280: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e290 (current-space)
    Object 0x589f60a1e290: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e2a0 (current-space)
    Object 0x589f60a1e2a0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e2b0 (current-space)
    Object 0x589f60a1e2b0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e2c0 (current-space)
    Object 0x589f60a1e2c0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e2d0 (current-space)
    Object 0x589f60a1e2d0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e2e0 (current-space)
    Object 0x589f60a1e2e0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e2f0 (current-space)
    Object 0x589f60a1e2f0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e300 (current-space)
    Object 0x589f60a1e300: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e310 (current-space)
    Object 0x589f60a1e310: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e320 (current-space)
    Object 0x589f60a1e320: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e330 (current-space)
    Object 0x589f60a1e330: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e340 (current-space)
    Object 0x589f60a1e340: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e350 (current-space)
    Object 0x589f60a1e350: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e360 (current-space)
    Object 0x589f60a1e360: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e370 (current-space)
    Object 0x589f60a1e370: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e380 (current-space)
    Object 0x589f60a1e380: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e390 (current-space)
    Object 0x589f60a1e390: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e3a0 (current-space)
    Object 0x589f60a1e3a0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e3b0 (current-space)
    Object 0x589f60a1e3b0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e3c0 (current-space)
    Object 0x589f60a1e3c0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e3d0 (current-space)
    Object 0x589f60a1e3d0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e3e0 (current-space)
    Object 0x589f60a1e3e0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e3f0 (current-space)
    Object 0x589f60a1e3f0: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e400 (current-space)
    Object 0x589f60a1e400: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e410 (current-space)
    Object 0x589f60a1e410: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e420 (current-space)
    Object 0x589f60a1e420: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e430 (current-space)
    Object 0x589f60a1e430: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e440 (current-space)
    Object 0x589f60a1e440: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e450 (current-space)
    Object 0x589f60a1e450: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e460 (current-space)
    Object 0x589f60a1e460: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e470 (current-space)
    Object 0x589f60a1e470: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e480 (current-space)
    Object 0x589f60a1e480: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e490 (current-space)
    Object 0x589f60a1e490: TAG=SUCC, fields=1
    Field[0] = 0x589f60a1e4a0 (current-space)
  ... and 14411755 more objects

Free blocks in Current:
  One continuous free block: 0x589f678123f8 - 0x589f687c0560 (16441704 bytes)

GC pointers in Current:
  Scan pointer:  0x589f678123f8 (end of objects)
  Free pointer:  0x589f678123f8 (offset: 115294840 bytes)

=== Stella Global Objects ===
the_ZERO:       0x589f60a1e178
the_UNIT:       0x589f60a1e090
the_EMPTY:      0x589f60a1e098
the_EMPTY_TUPLE:0x589f60a1e0a0
the_FALSE:      0x589f60a1e0a8
the_TRUE:       0x589f60a1e0b0

========================================
         END GC STATE DUMP
========================================
```