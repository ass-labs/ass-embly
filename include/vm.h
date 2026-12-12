#ifndef __VM_H__
#define __VM_H__

#include <stdbool.h>
#include <stdint.h>

#include "collection/hash_map.h"
#include "collection/vec.h"
#include "string/slice.h"
#include "utils/general.h"

typedef uint8_t byte_t;
typedef uint16_t word_t;
typedef uint32_t dword_t;
typedef uint32_t addr_t;
typedef uint64_t qword_t;

declare_vec(byte_t);

typedef enum : uint8_t
{
    BW_8,
    BW_16,
    BW_32,
    BW_64,
} bit_width_t;

void write(vec(byte_t) * bytes, bit_width_t bw, size_t offset, qword_t n);
qword_t read(vec(byte_t) * bytes, bit_width_t bw, size_t offset);

void write_8b(vec(byte_t) * bytes, size_t offset, byte_t n);
byte_t read_8b(vec(byte_t) * bytes, size_t offset);

void write_16b(vec(byte_t) * bytes, size_t offset, word_t n);
word_t read_16b(vec(byte_t) * bytes, size_t offset);

void write_32b(vec(byte_t) * bytes, size_t offset, dword_t n);
dword_t read_32b(vec(byte_t) * bytes, size_t offset);

void write_64b(vec(byte_t) * bytes, size_t offset, qword_t n);
qword_t read_64b(vec(byte_t) * bytes, size_t offset);

#define MEMORY_CAPACITY UINT32_MAX
#define MAX_ITER UINT32_MAX

typedef enum : uint8_t
{
    PC, // Program Counter Register
    R1, // R1..RF - Random General Purpose Registers
    R2,
    R3,
    R4,
    R5,
    R6,
    R7,
    R8,
    R9,
    RA,
    RB,
    RC,
    RD,
    RE,
    RF,

    __REG_COUNT,
} reg_t;

declare_hm(string_slice_t, addr_t);

typedef struct
{
    qword_t regs[(__REG_COUNT - 8) + ((__REG_COUNT / 4) - 2)];
    hash_map(string_slice_t, addr_t) labels;
    vec(byte_t) mem;
    vec(byte_t) instr;
    byte_t g_flags, // [vme] | xxxxxxx
        cmp_flags;  // xxxxx | [fb] | [fl] | [fz]
} vm_t;

#define BSET(num, bit) num |= (1 << bit)
#define BCLEAR(num, bit) num ^= (num & (1 << bit))
#define BTEST(num, bit) !!(num & (1 << bit))

void vm_new(vm_t *vm);
void vm_free(vm_t *vm);

void vm_init_flags(vm_t *vm);
PRINTF_FMT(2, 3) void vm_init_fault(vm_t *vm, char const *msg, ...);

void vm_label_at(vm_t *vm, string_slice_t name, addr_t addr);
void vm_label(vm_t *vm, string_slice_t name);
addr_t vm_label_addr(vm_t *vm, string_slice_t name);

void vm_execute(vm_t *vm);

void vm_instr_dump(vm_t *vm, FILE *file);

#endif
