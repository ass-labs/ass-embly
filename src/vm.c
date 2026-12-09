#include <math.h>
#include <stdarg.h>

#include "collection/vec.h"
#include "instr.h"
#include "utils/log.h"
#include "utils/numeric.h"
#include "vm.h"

define_vec(byte_t);

void write(vec(byte_t) * bytes, bit_width_t bw, size_t offset, qword_t n)
{
    switch (bw)
    {
        case BW_8:
            return write_8b(bytes, offset, n);
        case BW_16:
            return write_16b(bytes, offset, n);
        case BW_32:
            return write_32b(bytes, offset, n);
        case BW_64:
            return write_64b(bytes, offset, n);
    }
}

qword_t read(vec(byte_t) * bytes, bit_width_t bw, size_t offset)
{
    switch (bw)
    {
        case BW_8:
            return read_8b(bytes, offset);
        case BW_16:
            return read_16b(bytes, offset);
        case BW_32:
            return read_32b(bytes, offset);
        case BW_64:
            return read_64b(bytes, offset);
    }

    return UINT64_MAX;
}

void write_8b(vec(byte_t) * bytes, size_t offset, byte_t n)
{
    if (offset >= MEMORY_CAPACITY)
        panic("[write] out of bounds");
    while (offset >= bytes->cap)
        vec_update_cap(byte_t)(bytes, bytes->cap * 2);

    bytes->data[offset] = n;
    bytes->len = max(bytes->len, offset + 1);
}

byte_t read_8b(vec(byte_t) * bytes, size_t offset)
{
    if (offset >= bytes->len)
        panic("[read] out of bounds");
    return *vec_get(byte_t)(bytes, offset);
}

void write_16b(vec(byte_t) * bytes, size_t offset, word_t n)
{
    write_8b(bytes, offset, (n >> 8) & UINT8_MAX);
    write_8b(bytes, offset + 1, n & UINT8_MAX);
}

word_t read_16b(vec(byte_t) * bytes, size_t offset)
{
    return ((word_t)read_8b(bytes, offset) << 8) |
           (word_t)read_8b(bytes, offset + 1);
}

void write_32b(vec(byte_t) * bytes, size_t offset, dword_t n)
{
    write_16b(bytes, offset, (n >> 16) & UINT16_MAX);
    write_16b(bytes, offset + 2, n & UINT16_MAX);
}

dword_t read_32b(vec(byte_t) * bytes, size_t offset)
{
    return ((dword_t)read_16b(bytes, offset) << 16) |
           (dword_t)read_16b(bytes, offset + 2);
}

void write_64b(vec(byte_t) * bytes, size_t offset, qword_t n)
{
    write_32b(bytes, offset, (n >> 32) & UINT32_MAX);
    write_32b(bytes, offset + 4, n & UINT32_MAX);
}

qword_t read_64b(vec(byte_t) * bytes, size_t offset)
{
    return ((qword_t)read_32b(bytes, offset) << 32) |
           (qword_t)read_32b(bytes, offset + 4);
}

#define r(reg) (vm->regs[reg])
#define pc (vm->regs[PC])

#define vme (byte_t) BTEST(vm->g_flags, 7)
#define fl (byte_t) BTEST(vm->cmp_flags, 2)
#define fb (byte_t) BTEST(vm->cmp_flags, 1)
#define fz (byte_t) BTEST(vm->cmp_flags, 0)

size_t pc_advance(size_t *pctr, size_t n)
{
    size_t cp = *pctr;
    *pctr += n;
    return cp;
}

void vm_new(vm_t *vm)
{
    vec_new(byte_t)(&vm->mem, NULL, 32);
    vm->mem.len = MEMORY_CAPACITY;

    vec_new(byte_t)(&vm->instr, NULL, 32);

    vm_init_flags(vm);
}

void vm_free(vm_t *vm)
{
    vec_free(byte_t)(&vm->mem);
    vec_free(byte_t)(&vm->instr);
}

void vm_init_flags(vm_t *vm)
{
    pc = 0;

    BSET(vm->g_flags, 7);
    vm->cmp_flags = 0;
}

void vm_init_fault(vm_t *vm, char const *msg, ...)
{
    va_list args;
    va_start(args, msg);
    vprintln(msg, args);
    va_end(args);

    println("fault at pc=%zu", pc);
    BCLEAR(vm->g_flags, 7);
}

static qword_t vm_alu(vm_t *vm, op_alu_t alu, qword_t a, qword_t b)
{
    switch (alu)
    {
        case ALU_ADD:
            return a + b;
        case ALU_SUB:
            return a - b;
        case ALU_MUL:
            return a * b;
        case ALU_DIV:
        case ALU_MOD:
        {
            if (b == 0)
            {
                vm_init_fault(vm, "division by zero");
                break;
            }

            return alu == ALU_DIV ? a / b : a % b;
        }

        case ALU_AND:
            return a & b;
        case ALU_OR:
            return a | b;
        case ALU_XOR:
            return a ^ b;

        case ALU_SHL:
            return a << b;
        case ALU_SHR:
            return a >> b;
    }

    return UINT64_MAX;
}

static void vm_cmp(vm_t *vm, qword_t a, qword_t b)
{
    a == b ? (BSET(vm->cmp_flags, 0)) : (BCLEAR(vm->cmp_flags, 0));
    (int64_t)a < (int64_t)b ? (BSET(vm->cmp_flags, 1))
                            : (BCLEAR(vm->cmp_flags, 1));
    a < b ? (BSET(vm->cmp_flags, 2)) : (BCLEAR(vm->cmp_flags, 2));
}

bool vm_exec_instr(vm_t *vm)
{
    if (!vme)
        return false;
    if (pc >= vm->instr.len)
        return true;

    op_code_t op = *(op_code_t const *)vec_get(byte_t)(&vm->instr, pc++);
    switch (op)
    {
        case OP_NOP:
            break;

        case OP_MOVB:
        case OP_MOV:
        case OP_MOVD:
        case OP_MOVQ:
        {
            bit_width_t bw = (bit_width_t)(op - OP_MOVB);

            byte_t reg = read_8b(&vm->instr, pc++);
            qword_t imm = read(&vm->instr, bw, pc_advance(&pc, pow(2, bw)));

            r(reg) = imm;

            println("[mov] @r(%u) = %zu", reg, r(reg));
            break;
        }

        case OP_LOADB:
        case OP_LOAD:
        case OP_LOADD:
        case OP_LOADQ:
        {
            bit_width_t bw = (bit_width_t)(op - OP_LOADB);

            byte_t reg = read_8b(&vm->instr, pc++);
            dword_t addr = read_32b(&vm->instr, pc_advance(&pc, 4));

            r(reg) = read(&vm->mem, bw, addr);

            println("[load] @r(%u) = %zu", reg, r(reg));
            break;
        }

        case OP_STOREB:
        case OP_STORE:
        case OP_STORED:
        case OP_STOREQ:
        {
            bit_width_t bw = (bit_width_t)(op - OP_STOREB);

            dword_t addr = read_32b(&vm->instr, pc_advance(&pc, 4));
            byte_t reg = read_8b(&vm->instr, pc++);

            write(&vm->mem, bw, addr, r(reg));

            println("[store] @mem(%#016llx) = %zu", addr,
                    read(&vm->mem, bw, addr));
            break;
        }

        case OP_ALUB_RI:
        case OP_ALU_RI:
        case OP_ALUD_RI:
        case OP_ALUQ_RI:
        case OP_ALU_RR:
        {
            byte_t alu = read_8b(&vm->instr, pc++);
            byte_t reg = read_8b(&vm->instr, pc++);

            if (op == OP_ALU_RR)
            {
                byte_t operand = read_8b(&vm->instr, pc++);
                if (operand >= __REG_COUNT)
                    vm_init_fault(vm,
                                  "invalid operand register provided (r(%u))",
                                  operand);

                r(reg) = vm_alu(vm, alu, r(reg), r(operand));
                println("[alu_rr] @r(%u) = %zu", reg, r(reg));
            }

            else
            {
                bit_width_t bw = (bit_width_t)(op - OP_ALUB_RI);
                qword_t imm = read(&vm->instr, bw, pc);

                pc += pow(2, bw);
                r(reg) = vm_alu(vm, alu, r(reg), imm);

                println("[alu_ri] @r(%u) = %zu", reg, r(reg));
            }

            break;
        }

        case OP_CMPB_RI:
        case OP_CMP_RI:
        case OP_CMPD_RI:
        case OP_CMPQ_RI:
        case OP_CMP_RR:
        {
            byte_t base = read_8b(&vm->instr, pc++);

            if (op == OP_CMP_RR)
            {
                byte_t target = read_8b(&vm->instr, pc++);
                vm_cmp(vm, r(base), r(target));
            }
            else
            {
                bit_width_t bw = (bit_width_t)(op - OP_CMPB_RI);
                qword_t imm = read(&vm->instr, bw, pc_advance(&pc, pow(2, bw)));

                vm_cmp(vm, r(base), imm);
            }

            println("[cmp] fz=%u; fl=%u; fb=%u", fz, fl, fb);
            break;
        }

        default:
            panic("unknown operation code provided: %u", op);
    }

    return pc >= vm->instr.len;
}

void vm_execute(vm_t *vm)
{
    size_t i = 0;
    while (vme)
    {
        if (++i > MAX_ITER)
        {
            vm_init_fault(vm, "maximum iteration reached (%u)", MAX_ITER);
            break;
        }

        if (vm_exec_instr(vm))
            break;
    }
}

char const *alu_as_str(op_alu_t alu)
{
    return (char const *[]){"add", "sub", "mul", "div", "mod",
                            "and", "or",  "xor", "shl", "shr"}[alu];
}

void vm_instr_dump(vm_t *vm, FILE *file)
{
#define ADDR "%#08x    "
    fprintln(file, "_start:");
    for (size_t ip = 0; ip < vm->instr.len;)
    {
        op_code_t op = *(op_code_t const *)vec_get(byte_t)(&vm->instr, ip++);
        switch (op)
        {
            case OP_NOP:
                fprintln(file, ADDR "nop", ip);
                break;

            case OP_MOVB:
            case OP_MOV:
            case OP_MOVD:
            case OP_MOVQ:
            {
                bit_width_t bw = (bit_width_t)(op - OP_MOVB);

                byte_t reg = read_8b(&vm->instr, ip++);
                qword_t imm = read(&vm->instr, bw, pc_advance(&ip, pow(2, bw)));

                fprint(file, ADDR "mov r(%u), ", ip, reg);
                fprintln(file,
                         bw == BW_8    ? "%#02x"
                         : bw == BW_16 ? "%#04x"
                         : bw == BW_32 ? "%#08x"
                                       : "%#016llx",
                         imm);
                break;
            }

            case OP_LOADB:
            case OP_LOAD:
            case OP_LOADD:
            case OP_LOADQ:
            {
                byte_t reg = read_8b(&vm->instr, ip++);
                dword_t addr = read_32b(&vm->instr, pc_advance(&ip, 4));
                fprintln(file, ADDR "load r(%u), [%#08x]", ip, reg, addr);
                break;
            }

            case OP_STOREB:
            case OP_STORE:
            case OP_STORED:
            case OP_STOREQ:
            {
                dword_t addr = read_32b(&vm->instr, pc_advance(&ip, 4));
                byte_t reg = read_8b(&vm->instr, ip++);
                fprintln(file, ADDR "store [%#08x], r(%u)", ip, addr, reg);
                break;
            }

            case OP_ALUB_RI:
            case OP_ALU_RI:
            case OP_ALUD_RI:
            case OP_ALUQ_RI:
            case OP_ALU_RR:
            {
                byte_t alu = read_8b(&vm->instr, ip++);
                byte_t reg = read_8b(&vm->instr, ip++);

                if (op == OP_ALU_RR)
                {
                    byte_t operand = read_8b(&vm->instr, ip++);
                    if (operand >= __REG_COUNT)
                        vm_init_fault(
                            vm, "invalid operand register provided (r(%u))",
                            operand);

                    fprintln(file, ADDR "alu [%s] r(%u), r(%u)", ip,
                             alu_as_str(alu), reg, operand);
                }

                else
                {
                    bit_width_t bw = (bit_width_t)(op - OP_ALUB_RI);
                    qword_t imm = read(&vm->instr, bw, ip);

                    ip += pow(2, bw);

                    fprint(file, ADDR "alu [%s] r(%u), ", ip, alu_as_str(alu),
                           reg);
                    fprintln(file,
                             bw == BW_8    ? "%#02x"
                             : bw == BW_16 ? "%#04x"
                             : bw == BW_32 ? "%#08x"
                                           : "%#016llx",
                             imm);
                }

                break;
            }

            case OP_CMPB_RI:
            case OP_CMP_RI:
            case OP_CMPD_RI:
            case OP_CMPQ_RI:
            case OP_CMP_RR:
            {
                byte_t base = read_8b(&vm->instr, ip++);

                if (op == OP_CMP_RR)
                {
                    byte_t target = read_8b(&vm->instr, ip++);
                    fprintln(file, ADDR "cmp r(%u), r(%u)", ip, base, target);
                }
                else
                {
                    bit_width_t bw = (bit_width_t)(op - OP_CMPB_RI);
                    qword_t imm =
                        read(&vm->instr, bw, pc_advance(&ip, pow(2, bw)));

                    fprint(file, ADDR "cmp r(%u), ", ip, base);
                    fprintln(file,
                             bw == BW_8    ? "%#02x"
                             : bw == BW_16 ? "%#04x"
                             : bw == BW_32 ? "%#08x"
                                           : "%#016llx",
                             imm);
                }

                break;
            }

            default:
                panic("unknown operation code provided: %u", op);
        }
    }
}
