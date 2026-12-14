#ifndef __INSTR_H__
#define __INSTR_H__

#include <stdint.h>

#include "vm.h"

typedef enum : uint8_t
{
    ALU_ADD,
    ALU_SUB,
    ALU_MUL,
    ALU_DIV,
    ALU_MOD,
    ALU_AND,
    ALU_OR,
    ALU_XOR,
    ALU_SHL,
    ALU_SHR,
} op_alu_t;

typedef enum : uint8_t
{
    JMP_UC,  // unconditional
    JMP_EQ,  // ==
    JMP_NEQ, // !=

    JMP_LT,  // <  ; signed
    JMP_LTE, // <= ; signed
    JMP_GT,  // >
    JMP_GTE, // >=

    JMP_B,  // <  ; unsigned
    JMP_BE, // <= ; unsigned
    JMP_A,  // >  ; unsigned
    JMP_AE, // >= ; unsigned
} op_jmp_t;

typedef enum : uint8_t
{
    SYS_READ,  // in[xb: input type], out[xa: input read]
    SYS_WRITE, // in[xa: file descriptor, xb: output type, xc: output value]
    SYS_EXIT,  // in[xa: exit code]
} op_syscall_t;

typedef enum : uint8_t
{
    OP_NOP,  // nop
    OP_HALT, // halt

    OP_MOVB,   // mov [reg], [imm] ; byte
    OP_MOV,    // mov [reg], [imm] ; word
    OP_MOVD,   // mov [reg], [imm] ; dword
    OP_MOVQ,   // mov [reg], [imm] ; qword
    OP_MOVB_R, // mov [reg], [reg] ; byte
    OP_MOV_R,  // mov [reg], [reg] ; word
    OP_MOVD_R, // mov [reg], [reg] ; dword
    OP_MOVQ_R, // mov [reg], [reg] ; qword

    OP_LOADB, // load [reg], [addr] ; byte
    OP_LOAD,  // load [reg], [addr] ; word
    OP_LOADD, // load [reg], [addr] ; dword
    OP_LOADQ, // load [reg], [addr] ; qword

    OP_STOREB, // store [addr], [reg] ; byte
    OP_STORE,  // store [addr], [reg] ; word
    OP_STORED, // store [addr], [reg] ; dword
    OP_STOREQ, // store [addr], [reg] ; qword

    OP_ALU_RR,  // [alu] [reg], [reg]
    OP_ALUB_RI, // [alu] [reg], [imm] ; byte
    OP_ALU_RI,  // [alu] [reg], [imm] ; word
    OP_ALUD_RI, // [alu] [reg], [imm] ; dword
    OP_ALUQ_RI, // [alu] [reg], [imm] ; qword

    OP_CMPB_RR, // cmp [reg], [reg] ; byte
    OP_CMP_RR,  // cmp [reg], [reg] ; word
    OP_CMPD_RR, // cmp [reg], [reg] ; dword
    OP_CMPQ_RR, // cmp [reg], [reg] ; qword
    OP_CMPB_RI, // cmp [reg], [imm] ; byte
    OP_CMP_RI,  // cmp [reg], [imm] ; word
    OP_CMPD_RI, // cmp [reg], [imm] ; dword
    OP_CMPQ_RI, // cmp [reg], [imm] ; qword

    OP_JMP, // [jmp] [addr]

    OP_PUSHB, // push [reg] ; byte
    OP_PUSH,  // push [reg] ; word
    OP_PUSHD, // push [reg] ; dword
    OP_PUSHQ, // push [reg] ; qword

    OP_POPB, // pop [reg] ; byte
    OP_POP,  // pop [reg] ; word
    OP_POPD, // pop [reg] ; dword
    OP_POPQ, // pop [reg] ; qword

    OP_SYSCALL, // syscall [code]
} op_code_t;

static inline void nop(vec(byte_t) * bytes)
{
    write_8b(bytes, bytes->len, OP_NOP);
}

static inline void halt(vec(byte_t) * bytes)
{
    write_8b(bytes, bytes->len, OP_HALT);
}

static inline void mov(vec(byte_t) * bytes, bit_width_t bw, byte_t reg,
                       qword_t n)
{
    write_8b(bytes, bytes->len, OP_MOVB + bw);
    write_8b(bytes, bytes->len, reg);

    switch (bw)
    {
        case BW_8:
            write_8b(bytes, bytes->len, n);
            break;

        case BW_16:
            write_16b(bytes, bytes->len, n);
            break;

        case BW_32:
            write_32b(bytes, bytes->len, n);
            break;

        case BW_64:
            write_64b(bytes, bytes->len, n);
            break;
    }
}

static inline void mov_r(vec(byte_t) * bytes, bit_width_t bw, byte_t dest,
                         byte_t src)
{
    write_8b(bytes, bytes->len, OP_MOVB_R + bw);
    write_8b(bytes, bytes->len, dest);
    write_8b(bytes, bytes->len, src);
}

static inline void load(vec(byte_t) * bytes, bit_width_t bw, byte_t reg,
                        addr_t addr)
{
    write_8b(bytes, bytes->len, OP_LOADB + bw);
    write_8b(bytes, bytes->len, reg);
    write_32b(bytes, bytes->len, addr);
}

static inline void store(vec(byte_t) * bytes, bit_width_t bw, addr_t addr,
                         byte_t reg)
{
    write_8b(bytes, bytes->len, OP_STOREB + bw);
    write_32b(bytes, bytes->len, addr);
    write_8b(bytes, bytes->len, reg);
}

static inline void alu_rr(vec(byte_t) * bytes, byte_t target, byte_t operand)
{
    write_8b(bytes, bytes->len, OP_ALU_RR);
    write_8b(bytes, bytes->len, target);
    write_8b(bytes, bytes->len, operand);
}

static inline void alu_ri(vec(byte_t) * bytes, bit_width_t bw, op_alu_t alu,
                          byte_t reg, qword_t n)
{
    write_8b(bytes, bytes->len, OP_ALUB_RI + bw);
    write_8b(bytes, bytes->len, alu);
    write_8b(bytes, bytes->len, reg);

    switch (bw)
    {
        case BW_8:
            write_8b(bytes, bytes->len, n);
            break;

        case BW_16:
            write_16b(bytes, bytes->len, n);
            break;

        case BW_32:
            write_32b(bytes, bytes->len, n);
            break;

        case BW_64:
            write_64b(bytes, bytes->len, n);
            break;
    }
}

static inline void cmp_rr(vec(byte_t) * bytes, bit_width_t bw, byte_t base,
                          byte_t target)
{
    write_8b(bytes, bytes->len, OP_CMPB_RR + bw);
    write_8b(bytes, bytes->len, base);
    write_8b(bytes, bytes->len, target);
}

static inline void cmp_ri(vec(byte_t) * bytes, bit_width_t bw, byte_t reg,
                          qword_t n)
{
    write_8b(bytes, bytes->len, OP_CMPB_RI + bw);
    write_8b(bytes, bytes->len, reg);

    switch (bw)
    {
        case BW_8:
            write_8b(bytes, bytes->len, n);
            break;

        case BW_16:
            write_16b(bytes, bytes->len, n);
            break;

        case BW_32:
            write_32b(bytes, bytes->len, n);
            break;

        case BW_64:
            write_64b(bytes, bytes->len, n);
            break;
    }
}

static inline void jmp(vec(byte_t) * bytes, op_jmp_t jmp, addr_t addr)
{
    write_8b(bytes, bytes->len, OP_JMP);
    write_8b(bytes, bytes->len, jmp);
    write_32b(bytes, bytes->len, addr);
}

static inline void push(vec(byte_t) * bytes, bit_width_t bw, byte_t reg)
{
    write_8b(bytes, bytes->len, OP_PUSHB + bw);
    write_8b(bytes, bytes->len, reg);
}

static inline void pop(vec(byte_t) * bytes, bit_width_t bw, byte_t reg)
{
    write_8b(bytes, bytes->len, OP_POPB + bw);
    write_8b(bytes, bytes->len, reg);
}

static inline void syscall(vec(byte_t) * bytes, op_syscall_t code)
{
    write_8b(bytes, bytes->len, OP_SYSCALL);
    write_8b(bytes, bytes->len, code);
}

#endif
