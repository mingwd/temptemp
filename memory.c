#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MEMSIZE 80

typedef struct {
    int start;
    int size;
    char process;
} Allocation;

typedef struct {
    char memory[MEMSIZE];
    Allocation allocations[MEMSIZE];
    int num_allocations;
} MemoryAllocator;

typedef struct {
    int start;
    int size;
} FreeBlock;

// Initialize memory allocator
void init_allocator(MemoryAllocator* allocator) {
    int i;
    for (i = 0; i < MEMSIZE; i++) {
        allocator->memory[i] = '.';
    }
    allocator->num_allocations = 0;
}

// Find free blocks in memory
int findFreeBlocks(MemoryAllocator* allocator, FreeBlock* freeBlocks) {
    int num_blocks = 0;
    int inFreeBlock = 0;
    int start = -1;
    int i;
    
    for (i = 0; i < MEMSIZE; i++) {
        if (allocator->memory[i] == '.') {
            if (!inFreeBlock) {
                start = i;
                inFreeBlock = 1;
            }
        } else {
            if (inFreeBlock) {
                freeBlocks[num_blocks].start = start;
                freeBlocks[num_blocks].size = i - start;
                num_blocks++;
                inFreeBlock = 0;
            }
        }
    }
    
    if (inFreeBlock) {
        freeBlocks[num_blocks].start = start;
        freeBlocks[num_blocks].size = MEMSIZE - start;
        num_blocks++;
    }
    
    return num_blocks;
}

// Update memory representation based on allocations
void updateMemory(MemoryAllocator* allocator) {
    int i, j;
    
    // Clear memory
    for (i = 0; i < MEMSIZE; i++) {
        allocator->memory[i] = '.';
    }
    
    // Mark allocated blocks
    for (i = 0; i < allocator->num_allocations; i++) {
        Allocation* alloc = &allocator->allocations[i];
        for (j = alloc->start; j < alloc->start + alloc->size && j < MEMSIZE; j++) {
            allocator->memory[j] = alloc->process;
        }
    }
}

// First-Fit: Find first free block that fits
int firstFit(MemoryAllocator* allocator, int size) {
    FreeBlock freeBlocks[MEMSIZE];
    int num_blocks;
    int i;
    
    updateMemory(allocator);
    num_blocks = findFreeBlocks(allocator, freeBlocks);
    
    for (i = 0; i < num_blocks; i++) {
        if (freeBlocks[i].size >= size) {
            return freeBlocks[i].start;
        }
    }
    return -1;
}

// Best-Fit: Find smallest free block that fits
int bestFit(MemoryAllocator* allocator, int size) {
    FreeBlock freeBlocks[MEMSIZE];
    int num_blocks;
    int i;
    int bestStart = -1;
    int bestSize = MEMSIZE + 1;
    
    updateMemory(allocator);
    num_blocks = findFreeBlocks(allocator, freeBlocks);
    
    for (i = 0; i < num_blocks; i++) {
        if (freeBlocks[i].size >= size && freeBlocks[i].size < bestSize) {
            bestSize = freeBlocks[i].size;
            bestStart = freeBlocks[i].start;
        }
    }
    
    return bestStart;
}

// Worst-Fit: Find largest free block
int worstFit(MemoryAllocator* allocator, int size) {
    FreeBlock freeBlocks[MEMSIZE];
    int num_blocks;
    int i;
    int worstStart = -1;
    int worstSize = -1;
    
    updateMemory(allocator);
    num_blocks = findFreeBlocks(allocator, freeBlocks);
    
    for (i = 0; i < num_blocks; i++) {
        if (freeBlocks[i].size >= size && freeBlocks[i].size > worstSize) {
            worstSize = freeBlocks[i].size;
            worstStart = freeBlocks[i].start;
        }
    }
    
    return worstStart;
}

// Allocate memory
int allocate(MemoryAllocator* allocator, char process, int size, char algo) {
    int start;
    
    if (size <= 0 || size > MEMSIZE) {
        return 0;
    }
    
    if (allocator->num_allocations >= MEMSIZE) {
        return 0;
    }
    
    switch (algo) {
        case 'F':
            start = firstFit(allocator, size);
            break;
        case 'B':
            start = bestFit(allocator, size);
            break;
        case 'W':
            start = worstFit(allocator, size);
            break;
        default:
            return 0;
    }
    
    if (start == -1) {
        return 0; // No space available
    }
    
    allocator->allocations[allocator->num_allocations].start = start;
    allocator->allocations[allocator->num_allocations].size = size;
    allocator->allocations[allocator->num_allocations].process = process;
    allocator->num_allocations++;
    updateMemory(allocator);
    return 1;
}

// Free all allocations for a process
void free_process(MemoryAllocator* allocator, char process) {
    int i, j;
    
    for (i = allocator->num_allocations - 1; i >= 0; i--) {
        if (allocator->allocations[i].process == process) {
            // Remove this allocation by shifting remaining ones
            for (j = i; j < allocator->num_allocations - 1; j++) {
                allocator->allocations[j] = allocator->allocations[j + 1];
            }
            allocator->num_allocations--;
        }
    }
    updateMemory(allocator);
}

// Show memory state
void show(MemoryAllocator* allocator) {
    int i;
    updateMemory(allocator);
    for (i = 0; i < MEMSIZE; i++) {
        printf("%c", allocator->memory[i]);
    }
    printf("\n");
}

// Comparison function for qsort
int compare_allocations(const void* a, const void* b) {
    Allocation* alloc_a = (Allocation*)a;
    Allocation* alloc_b = (Allocation*)b;
    return alloc_a->start - alloc_b->start;
}

// Compact memory
void compact(MemoryAllocator* allocator) {
    int i;
    int currentPos = 0;
    
    // Sort allocations by start address
    qsort(allocator->allocations, allocator->num_allocations, 
          sizeof(Allocation), compare_allocations);
    
    // Move all allocations to the beginning
    for (i = 0; i < allocator->num_allocations; i++) {
        allocator->allocations[i].start = currentPos;
        currentPos += allocator->allocations[i].size;
    }
    
    updateMemory(allocator);
}

// Trim whitespace from string
void trim(char* str) {
    int start = 0;
    int end = strlen(str) - 1;
    int i;
    
    // Find start of non-whitespace
    while (isspace((unsigned char)str[start]) && str[start] != '\0') {
        start++;
    }
    
    // Find end of non-whitespace
    while (end >= start && isspace((unsigned char)str[end])) {
        end--;
    }
    
    // Shift string to beginning
    for (i = 0; i <= end - start; i++) {
        str[i] = str[start + i];
    }
    str[i] = '\0';
}

// Process a command
void processCommand(MemoryAllocator* allocator, const char* line) {
    char cmd[10];
    char process;
    int size;
    char algo;
    char filename[64];
    
    if (sscanf(line, "%s", cmd) != 1) {
        return;
    }
    
    if (strcmp(cmd, "A") == 0) {
        if (sscanf(line, "%s %c %d %c", cmd, &process, &size, &algo) == 4) {
            if (!allocate(allocator, process, size, algo)) {
                fprintf(stderr, "Error: Cannot allocate %d bytes for process %c\n", size, process);
            }
        }
    } else if (strcmp(cmd, "F") == 0) {
        if (sscanf(line, "%s %c", cmd, &process) == 2) {
            free_process(allocator, process);
        }
    } else if (strcmp(cmd, "S") == 0) {
        show(allocator);
    } else if (strcmp(cmd, "C") == 0) {
        compact(allocator);
    } else if (strcmp(cmd, "R") == 0) {
        if (sscanf(line, "%s %s", cmd, filename) == 2) {
            FILE* file = fopen(filename, "r");
            char scriptLine[64];
            while (fgets(scriptLine, sizeof(scriptLine), file) != NULL) {
                trim(scriptLine);
                if (strlen(scriptLine) > 0) {
                    processCommand(allocator, scriptLine);
                }
            }
            fclose(file);
        }
    } else if (strcmp(cmd, "E") == 0) {
        // Exit handled by main loop
    }
}

int main() {
    MemoryAllocator allocator;
    char line[64];
    
    init_allocator(&allocator);
    
    while (fgets(line, sizeof(line), stdin) != NULL) {
        trim(line);
        if (strlen(line) == 0) {
            continue;
        }
        
        if (line[0] == 'E') {
            break;
        }
        
        processCommand(&allocator, line);
    }
    
    return 0;
}

