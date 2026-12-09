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
    OP_NOP, // nop

    OP_MOVB, // mov [reg], [imm] ; byte
    OP_MOV,  // mov [reg], [imm] ; word
    OP_MOVD, // mov [reg], [imm] ; dword
    OP_MOVQ, // mov [reg], [imm] ; qword

    OP_LOADB, // load [reg], [addr] ; byte
    OP_LOAD,  // load [reg], [addr] ; word
    OP_LOADD, // load [reg], [addr] ; dword
    OP_LOADQ, // load [reg], [addr] ; qword

    OP_STOREB, // store [addr], [reg] ; byte
    OP_STORE,  // store [addr], [reg] ; word
    OP_STORED, // store [addr], [reg] ; dword
    OP_STOREQ, // store [addr], [reg] ; qword

    OP_ALUB_RI, // [alu] [reg], [imm] ; byte
    OP_ALU_RI,  // [alu] [reg], [imm] ; word
    OP_ALUD_RI, // [alu] [reg], [imm] ; dword
    OP_ALUQ_RI, // [alu] [reg], [imm] ; qword
    OP_ALU_RR,  // [alu] [reg], [reg]

    OP_CMPB_RI, // cmp [reg], [imm] ; byte
    OP_CMP_RI,  // cmp [reg], [imm] ; word
    OP_CMPD_RI, // cmp [reg], [imm] ; dword
    OP_CMPQ_RI, // cmp [reg], [imm] ; qword
    OP_CMP_RR,  // cmp [reg], [reg]
} op_code_t;

#define NOP(bytes) (*vec_expand(byte_t)(&(bytes)) = OP_NOP)
#define MOVB(bytes, reg, byte)                                                 \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_MOVB;                               \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_8b(&(bytes), (bytes).len, n);                                    \
    }

#define MOV(bytes, reg, word)                                                  \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_MOV;                                \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_16b(&(bytes), (bytes).len, word);                                \
    }

#define MOVD(bytes, reg, dword)                                                \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_MOVD;                               \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, dword);                               \
    }

#define MOVQ(bytes, reg, qword)                                                \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_MOVQ;                               \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_64b(&(bytes), (bytes).len, qword);                               \
    }

#define LOADB(bytes, reg, addr)                                                \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_LOADB;                              \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, addr);                                \
    }

#define LOAD(bytes, reg, addr)                                                 \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_LOAD;                               \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, addr);                                \
    }
#define LOADD(bytes, reg, addr)                                                \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_LOADD;                              \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, addr);                                \
    }

#define LOADQ(bytes, reg, addr)                                                \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_LOADQ;                              \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, addr);                                \
    }

#define STOREB(bytes, addr, reg)                                               \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_STOREB;                             \
        write_32b(&(bytes), (bytes).len, addr);                                \
        write_8b(&(bytes), (bytes).len, reg);                                  \
    }

#define STORE(bytes, addr, reg)                                                \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_STORE;                              \
        write_32b(&(bytes), (bytes).len, addr);                                \
        write_8b(&(bytes), (bytes).len, reg);                                  \
    }
#define STORED(bytes, addr, reg)                                               \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_STORED;                             \
        write_32b(&(bytes), (bytes).len, addr);                                \
        write_8b(&(bytes), (bytes).len, reg);                                  \
    }

#define STOREQ(bytes, addr, reg)                                               \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_STOREQ;                             \
        write_32b(&(bytes), (bytes).len, addr);                                \
        write_8b(&(bytes), (bytes).len, reg);                                  \
    }

#define ALUB_RI(bytes, alu, reg, byte)                                         \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_ALUB_RI;                            \
        write_8b(&(bytes), (bytes).len, alu);                                  \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_8b(&(bytes), (bytes).len, byte);                                 \
    }

#define ALU_RI(bytes, alu, reg, word)                                          \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_ALU_RI;                             \
        write_8b(&(bytes), (bytes).len, alu);                                  \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_16b(&(bytes), (bytes).len, word);                                \
    }
#define ALUD_RI(bytes, alu, reg, dword)                                        \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_ALUD_RI;                            \
        write_8b(&(bytes), (bytes).len, alu);                                  \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, dword);                               \
    }
#define ALUQ_RI(bytes, alu, reg, qword)                                        \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_ALUQ_RI;                            \
        write_8b(&(bytes), (bytes).len, alu);                                  \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_64b(&(bytes), (bytes).len, qword);                               \
    }
#define ALU_RR(bytes, alu, target, operand)                                    \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_ALU_RR;                             \
        write_8b(&(bytes), (bytes).len, alu);                                  \
        write_8b(&(bytes), (bytes).len, target);                               \
        write_8b(&(bytes), (bytes).len, operand);                              \
    }

#define CMPB_RI(bytes, reg, byte)                                              \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_CMPB_RI;                            \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_8b(&(bytes), (bytes).len, byte);                                 \
    }

#define CMP_RI(bytes, reg, word)                                               \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_CMP_RI;                             \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_16b(&(bytes), (bytes).len, word);                                \
    }

#define CMPD_RI(bytes, reg, dword)                                             \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_CMPD_RI;                            \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_32b(&(bytes), (bytes).len, dword);                               \
    }

#define CMPQ_RI(bytes, reg, qword)                                             \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_CMPQ_RI;                            \
        write_8b(&(bytes), (bytes).len, reg);                                  \
        write_64b(&(bytes), (bytes).len, qword);                               \
    }

#define CMP_RR(bytes, base, target)                                            \
    {                                                                          \
        *vec_expand(byte_t)(&(bytes)) = OP_CMP_RR;                             \
        write_8b(&(bytes), (bytes).len, base);                                 \
        write_8b(&(bytes), (bytes).len, target);                               \
    }

#endif
