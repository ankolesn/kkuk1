#include "gc.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"

// Конфигурация памяти
#define GC_HEAP_CAPACITY (128 * 1024 * 1024)
#define GC_DEBUG_PRINT_LIMIT (8 * 1024)

// Две области памяти для копирующего сборщика
char gc_heap_region_a[GC_HEAP_CAPACITY] = {0};
char gc_heap_region_b[GC_HEAP_CAPACITY] = {0};

// Текущее состояние сборщика
void* gc_current_space = gc_heap_region_a;
void* gc_alternate_space = gc_heap_region_b;
void* gc_free_ptr = gc_heap_region_a;
void* gc_scan_ptr = gc_heap_region_a;
void* gc_heap_end = gc_heap_region_a + GC_HEAP_CAPACITY;

// Статистика
int gc_total_collections = 0;
int gc_total_bytes_allocated = 0;
int gc_total_objects_created = 0;
int gc_peak_memory_used = 0;
int gc_peak_objects_count = 0;
int gc_current_bytes_used = 0;
int gc_current_objects_count = 0;
int gc_memory_read_operations = 0;
int gc_memory_write_operations = 0;

// Стек корневых указателей
int gc_root_stack_capacity = 1024;
int gc_root_stack_size = 0;
void** gc_root_stack[1024];
int gc_max_root_stack_depth = 0;

// Вспомогательные функции для работы с указателями
static void* pointer_offset(void* base, ptrdiff_t offset) {
    return (void*)((char*)base + offset);
}

static ptrdiff_t pointer_distance(void* from, void* to) {
    return (char*)from - (char*)to;
}

static bool pointer_in_region(void* ptr, void* region_start) {
    return pointer_distance(ptr, region_start) >= 0 && 
           pointer_distance(ptr, region_start) < GC_HEAP_CAPACITY;
}

// Расчет размера объекта Stella
static size_t calculate_object_size(stella_object* obj) {
    int field_count = STELLA_OBJECT_HEADER_FIELD_COUNT(obj->object_header);
    return sizeof(void*) * (field_count + 1);
}

static const char* tag_to_string(enum TAG tag) {
    static const char* tag_names[] = {
        "ZERO", "SUCC", "FALSE", "TRUE", "FN", "REF", "UNIT", 
        "TUPLE", "INL", "INR", "EMPTY", "CONS"
    };
    return tag_names[tag];
}

static void print_object_debug(stella_object* obj, const char* prefix) {
    int field_count = STELLA_OBJECT_HEADER_FIELD_COUNT(obj->object_header);
    enum TAG tag = STELLA_OBJECT_HEADER_TAG(obj->object_header);
    
    printf("%sObject %p: TAG=%s, fields=%d\n", prefix, obj, tag_to_string(tag), field_count);
    
    for (int i = 0; i < field_count; i++) {
        printf("%s  Field[%d] = %p", prefix, i, obj->object_fields[i]);
        
        // Определяем тип поля
        if (obj->object_fields[i] == NULL) {
            printf(" (NULL)");
        } else if (obj->object_fields[i] == &the_ZERO) {
            printf(" (ZERO)");
        } else if (obj->object_fields[i] == &the_UNIT) {
            printf(" (UNIT)");
        } else if (pointer_in_region(obj->object_fields[i], gc_current_space)) {
            printf(" (current-space)");
        } else if (pointer_in_region(obj->object_fields[i], gc_alternate_space)) {
            printf(" (alternate-space)");
        } else {
            printf(" (global/static)");
        }
        printf("\n");
    }
}

static void print_heap_space(const char* space_name, void* space_start, 
                            void* free_ptr, void* scan_ptr, void* heap_end) {
    printf("\n=== %s Heap Space ===\n", space_name);
    printf("Range: %p - %p (Size: %td bytes)\n", 
           space_start, heap_end, pointer_distance(heap_end, space_start));
    
    size_t used_memory = pointer_distance(free_ptr, space_start);
    size_t free_memory = pointer_distance(heap_end, free_ptr);
    size_t total_memory = pointer_distance(heap_end, space_start);
    
    printf("Used memory:  %zu bytes (%zu%%)\n", used_memory, (used_memory * 100) / total_memory);
    printf("Free memory:  %zu bytes (%zu%%)\n", free_memory, (free_memory * 100) / total_memory);
    printf("Total memory: %zu bytes\n", total_memory);
    
    printf("\nObjects in %s:\n", space_name);
    void* current = space_start;
    int object_count = 0;
    
    while (pointer_distance(free_ptr, current) > 0) {
        stella_object* obj = (stella_object*)current;
        size_t obj_size = calculate_object_size(obj);
        
        if (pointer_distance(free_ptr, current) < (ptrdiff_t)obj_size) {
            printf("  [INCOMPLETE OBJECT at %p, size would be %zu but only %td bytes available]\n",
                   current, obj_size, pointer_distance(free_ptr, current));
            break;
        }
        
        printf("  ");
        print_object_debug(obj, "  ");
        
        current = pointer_offset(current, obj_size);
        object_count++;
        
        if (object_count >= 50 && pointer_distance(free_ptr, current) > 0) {
            printf("  ... and %td more objects\n", 
                   pointer_distance(free_ptr, current) / sizeof(void*));
            break;
        }
    }

    if (pointer_distance(heap_end, free_ptr) > 0) {
        printf("\nFree blocks in %s:\n", space_name);
        printf("  One continuous free block: %p - %p (%zu bytes)\n",
               free_ptr, heap_end, pointer_distance(heap_end, free_ptr));
    }
    
    printf("\nGC pointers in %s:\n", space_name);
    printf("  Scan pointer:  %p", scan_ptr);
    if (scan_ptr == space_start) {
        printf(" (start)");
    } else if (scan_ptr == free_ptr) {
        printf(" (end of objects)");
    } else {
        printf(" (offset: %td bytes)", pointer_distance(scan_ptr, space_start));
    }
    printf("\n");
    
    printf("  Free pointer:  %p", free_ptr);
    if (free_ptr == space_start) {
        printf(" (start)");
    } else if (free_ptr == heap_end) {
        printf(" (end)");
    } else {
        printf(" (offset: %td bytes)", pointer_distance(free_ptr, space_start));
    }
    printf("\n");
}

// Перемещение указателя выделения памяти
static void advance_free_pointer(ptrdiff_t bytes) {
    gc_free_ptr = pointer_offset(gc_free_ptr, bytes);
    if (pointer_distance(gc_free_ptr, gc_heap_end) > 0) {
        fprintf(stderr, "\n======  Memory allocation failure  ======\n");
        print_gc_state();
        exit(EXIT_FAILURE);
    }
}

// Поверхностное копирование объекта
static stella_object* copy_object(stella_object* original, size_t* bytes_copied) {
    size_t obj_size = calculate_object_size(original);
    stella_object* copy = (stella_object*)gc_free_ptr;
    advance_free_pointer(obj_size);

    gc_current_objects_count++;
    gc_current_bytes_used += obj_size;
    if (gc_current_bytes_used > gc_peak_memory_used) {
        gc_peak_memory_used = gc_current_bytes_used;
    }
    if (gc_current_objects_count > gc_peak_objects_count) {
        gc_peak_objects_count = gc_current_objects_count;
    }

    memcpy(copy, original, obj_size);
    *bytes_copied += obj_size / sizeof(void*);
    original->object_fields[0] = copy;

    return copy;
}

// Обход графа объектов с копированием
static size_t traverse_and_copy(stella_object* start_obj) {
    stella_object* current = start_obj;
    size_t total_bytes_copied = 0;

    while (current != NULL) {
        size_t obj_size = calculate_object_size(current);
        int num_fields = STELLA_OBJECT_HEADER_FIELD_COUNT(current->object_header);

        stella_object* copied_obj = (stella_object*)gc_free_ptr;
        advance_free_pointer(obj_size);
        memcpy(copied_obj, current, obj_size);
        total_bytes_copied += obj_size / sizeof(void*);

        gc_current_objects_count++;
        gc_current_bytes_used += obj_size;
        if (gc_current_bytes_used > gc_peak_memory_used) {
            gc_peak_memory_used = gc_current_bytes_used;
        }
        if (gc_current_objects_count > gc_peak_objects_count) {
            gc_peak_objects_count = gc_current_objects_count;
        }

        stella_object* next_to_copy = NULL;
        for (int i = 0; i < num_fields; i++) {
            stella_object* field_obj = (stella_object*)copied_obj->object_fields[i];
            if (pointer_in_region(field_obj, gc_alternate_space) && 
                !pointer_in_region(field_obj->object_fields[0], gc_current_space)) {
                next_to_copy = field_obj;
            }
        }

        current->object_fields[0] = copied_obj;
        current = next_to_copy;
    }

    return total_bytes_copied;
}

// Перемещение объекта между пространствами
static void* relocate_object(void* obj_ptr, size_t* bytes_moved) {
    *bytes_moved = 0;

    if (pointer_in_region(obj_ptr, gc_alternate_space)) {
        stella_object* obj = (stella_object*)obj_ptr;
        if (!pointer_in_region(obj->object_fields[0], gc_current_space)) {
            *bytes_moved = traverse_and_copy(obj);
        }
        return obj->object_fields[0];
    }
    return obj_ptr;
}

// Переключение пространств памяти
static size_t switch_memory_spaces() {
    gc_total_collections++;

    gc_current_objects_count = 0;
    gc_current_bytes_used = 0;

    void* temp_space = gc_current_space;
    gc_current_space = gc_alternate_space;
    gc_alternate_space = temp_space;

    gc_heap_end = pointer_offset(gc_current_space, GC_HEAP_CAPACITY);
    gc_free_ptr = gc_current_space;
    gc_scan_ptr = gc_current_space;

    size_t total_bytes_relocated = 0;

    for (int i = 0; i < gc_root_stack_size; i++) {
        void** root_ptr = gc_root_stack[i];
        size_t bytes_moved = 0;
        *root_ptr = relocate_object(*root_ptr, &bytes_moved);
        total_bytes_relocated += bytes_moved;
    }

    return total_bytes_relocated;
}

// Обработка полей объекта после копирования
static size_t process_object_references(stella_object* obj) {
    size_t total_bytes_processed = 0;
    int field_count = STELLA_OBJECT_HEADER_FIELD_COUNT(obj->object_header);

    for (int i = 0; i < field_count; i++) {
        size_t bytes_processed = 0;
        obj->object_fields[i] = relocate_object(obj->object_fields[i], &bytes_processed);
        total_bytes_processed += bytes_processed;
    }

    return total_bytes_processed;
}

// Принудительное копирование всех объектов
static size_t complete_garbage_collection() {
    size_t total_collected_bytes = 0;

    while (pointer_distance(gc_free_ptr, gc_scan_ptr) > 0) {
        stella_object* obj = (stella_object*)gc_scan_ptr;
        total_collected_bytes += process_object_references(obj);
        gc_scan_ptr = pointer_offset(gc_scan_ptr, calculate_object_size(obj));
    }

    return total_collected_bytes;
}

void* gc_alloc(size_t size_in_bytes) {
    // Инкрементальное копирование во время выделения
    if (gc_scan_ptr != gc_free_ptr) {
        size_t bytes_processed = 0;
        while (bytes_processed == 0 && pointer_distance(gc_free_ptr, gc_scan_ptr) > 0) {
            stella_object* obj = (stella_object*)gc_scan_ptr;
            bytes_processed = process_object_references(obj);
            gc_scan_ptr = pointer_offset(gc_scan_ptr, calculate_object_size(obj));
        }
    }

    // Проверка наличия достаточного места
    if (pointer_distance(gc_heap_end, gc_free_ptr) < (ptrdiff_t)size_in_bytes) {
        if (gc_scan_ptr != gc_free_ptr) {
            complete_garbage_collection();
        }
        switch_memory_spaces();

        if (pointer_distance(gc_heap_end, gc_free_ptr) < size_in_bytes) {
            fprintf(stderr, "\n======  Memory allocation failure  ======\n");
            print_gc_state();
            exit(EXIT_FAILURE);
        }
    }

    // Выделение памяти
    gc_total_bytes_allocated += size_in_bytes;
    gc_total_objects_created++;
    gc_current_bytes_used += size_in_bytes;
    gc_current_objects_count++;
    if (gc_current_bytes_used > gc_peak_memory_used) {
        gc_peak_memory_used = gc_current_bytes_used;
    }
    if (gc_current_objects_count > gc_peak_objects_count) {
        gc_peak_objects_count = gc_current_objects_count;
    }

    gc_heap_end = pointer_offset(gc_heap_end, -((ptrdiff_t)size_in_bytes));
    void* new_memory_block = gc_heap_end;
    memset(new_memory_block, 0, size_in_bytes);

    return new_memory_block;
}

void gc_read_barrier(void* object, int field_index) {
    stella_object* obj = (stella_object*)object;
    if (pointer_in_region(obj->object_fields[field_index], gc_alternate_space)) {
        size_t bytes_moved = 0;
        obj->object_fields[field_index] = relocate_object(obj->object_fields[field_index], &bytes_moved);
    }
    gc_memory_read_operations++;
}

void gc_write_barrier(void* object, int field_index, void* contents) {
    gc_memory_write_operations++;
}

void gc_push_root(void** object) {
    gc_root_stack[gc_root_stack_size++] = object;
    if (gc_root_stack_size > gc_max_root_stack_depth) {
        gc_max_root_stack_depth = gc_root_stack_size;
    }
}

void gc_pop_root(void** object) {
    gc_root_stack_size--;
}

void print_gc_roots() {
    printf("GC Root pointers (%d roots):\n", gc_root_stack_size);
    for (int i = 0; i < gc_root_stack_size; i++) {
        printf("  Root[%d] = %p", i, *gc_root_stack[i]);
        
        void* obj = *gc_root_stack[i];
        if (obj == NULL) {
            printf(" (NULL)");
        } else if (obj == &the_ZERO) {
            printf(" (ZERO)");
        } else if (obj == &the_UNIT) {
            printf(" (UNIT)");
        } else if (pointer_in_region(obj, gc_current_space)) {
            printf(" (current-space)");
            stella_object* stella_obj = (stella_object*)obj;
            enum TAG tag = STELLA_OBJECT_HEADER_TAG(stella_obj->object_header);
            printf(" [TAG=%s]", tag_to_string(tag));
        } else if (pointer_in_region(obj, gc_alternate_space)) {
            printf(" (alternate-space)");
        } else {
            printf(" (global/static)");
        }
        printf("\n");
    }
}

void print_gc_alloc_stats() {
    printf("Total memory allocation: %'d bytes (%'d objects)\n",
           gc_total_bytes_allocated, gc_total_objects_created);
    printf("Maximum residency:       %'d bytes (%'d objects)\n",
           gc_peak_memory_used, gc_peak_objects_count);
    printf("Total memory use:        %'d reads and %'d writes\n", 
           gc_memory_read_operations, gc_memory_write_operations);
    printf("Total GC cycles:         %'d\n", gc_total_collections);
}

void print_gc_state() {
    printf("\n========================================\n");
    printf("         GC STATE DUMP\n");
    printf("========================================\n");
    
    // 1. Состояние внутренних переменных сборщика
    printf("\n=== GC Internal State ===\n");
    printf("Total GC cycles:        %d\n", gc_total_collections);
    printf("Current objects:        %d\n", gc_current_objects_count);
    printf("Current memory used:    %d bytes\n", gc_current_bytes_used);
    printf("Memory read operations: %d\n", gc_memory_read_operations);
    printf("Memory write operations:%d\n", gc_memory_write_operations);
    
    // 2. Множество корней программы
    printf("\n=== GC Roots ===\n");
    print_gc_roots();
    
    // 3. Состояние кучи для текущего пространства
    print_heap_space("Current", gc_current_space, gc_free_ptr, gc_scan_ptr, gc_heap_end);
    
    // 4. Глобальные объекты Stella
    printf("\n=== Stella Global Objects ===\n");
    printf("the_ZERO:       %p\n", &the_ZERO);
    printf("the_UNIT:       %p\n", &the_UNIT);
    printf("the_EMPTY:      %p\n", &the_EMPTY);
    printf("the_EMPTY_TUPLE:%p\n", &the_EMPTY_TUPLE);
    printf("the_FALSE:      %p\n", &the_FALSE);
    printf("the_TRUE:       %p\n", &the_TRUE);
    
    printf("\n========================================\n");
    printf("         END GC STATE DUMP\n");
    printf("========================================\n");
}