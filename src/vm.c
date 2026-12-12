#include <math.h>
#include <stdarg.h>

#include "collection/hash_map.h"
#include "collection/vec.h"
#include "instr.h"
#include "utils/drop.h"
#include "utils/log.h"
#include "utils/numeric.h"
#include "vm.h"

define_vec(byte_t);
define_hm(string_slice_t, addr_t);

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
    hm_new(string_slice_t, addr_t)(&vm->labels, hasher(string_slice_t),
                                   eq(string_slice_t), NULL, NULL);
    vec_new(byte_t)(&vm->mem, NULL, 32);
    vm->mem.len = MEMORY_CAPACITY;

    vec_new(byte_t)(&vm->instr, NULL, 32);

    vm_init_flags(vm);
}

void vm_free(vm_t *vm)
{
    hm_free(string_slice_t, addr_t)(&vm->labels);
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

void vm_label_at(vm_t *vm, string_slice_t name, addr_t addr)
{
    hm_insert(string_slice_t, addr_t)(&vm->labels, name, addr);
}

void vm_label(vm_t *vm, string_slice_t name)
{
    addr_t addr = vm->instr.len;
    // nop(&vm->instr);
    vm_label_at(vm, name, addr);
}

addr_t vm_label_addr(vm_t *vm, string_slice_t name)
{
    addr_t const *addr = hm_get(string_slice_t, addr_t)(&vm->labels, &name);
    if (addr == NULL)
        vm_init_fault(vm, "unrecognized label: " slice_fmt, use(name));

    return *addr;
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

static bool vm_jmp(vm_t *vm, op_jmp_t jmp)
{
    switch (jmp)
    {
        case JMP_UC:
            return true;

        case JMP_EQ:
        case JMP_NEQ:
            return jmp == JMP_EQ ? fz : !fz;

        case JMP_LT:
            return fl;
        case JMP_LTE:
            return fl || fz;
        case JMP_GT:
            return !fl && !fz;
        case JMP_GTE:
            return !fl;

        case JMP_B:
            return fb;
        case JMP_BE:
            return fb || fz;
        case JMP_A:
            return !fb && !fz;
        case JMP_AE:
            return !fb;
    }

    return false;
}

static inline qword_t mask_bits(qword_t v, unsigned bits)
{
    return bits == 64 ? v : v & ((1ULL << bits) - 1);
}

static inline int64_t shift_bits(uint64_t v, unsigned bits)
{
    unsigned shift = 64 - bits;
    return (int64_t)(v << shift) >> shift;
}

static void vm_cmp(vm_t *vm, bit_width_t bw, qword_t a, qword_t b)
{
    unsigned bits = pow(2, bw - BW_8) * 8;
    a = mask_bits(a, bits);
    b = mask_bits(b, bits);

    int eq = a == b;
    int lt_s = shift_bits(a, bits) < shift_bits(b, bits);
    int lt_u = a < b;

    vm->cmp_flags =
        (vm->cmp_flags & ~7u) | (eq << 0) | (lt_s << 1) | (lt_u << 2);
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
            addr_t addr = read_32b(&vm->instr, pc_advance(&pc, 4));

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

            addr_t addr = read_32b(&vm->instr, pc_advance(&pc, 4));
            byte_t reg = read_8b(&vm->instr, pc++);

            write(&vm->mem, bw, addr, r(reg));

            println("[store] @mem(0x%016llx) = %zu", addr,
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
        case OP_CMPB_RR:
        case OP_CMP_RR:
        case OP_CMPD_RR:
        case OP_CMPQ_RR:
        {
            bit_width_t bw =
                min(abs((signed)op - OP_CMPB_RI), abs((signed)op - OP_CMPB_RR));
            byte_t base = read_8b(&vm->instr, pc++);

            if (op >= OP_CMPB_RR && op <= OP_CMPQ_RR)
            {
                byte_t target = read_8b(&vm->instr, pc++);
                vm_cmp(vm, bw, r(base), r(target));
            }
            else
            {
                bit_width_t bw = (bit_width_t)(op - OP_CMPB_RI);
                qword_t imm = read(&vm->instr, bw, pc_advance(&pc, pow(2, bw)));

                vm_cmp(vm, bw, r(base), imm);
            }

            println("[cmp] fz=%u; fl=%u; fb=%u", fz, fl, fb);
            break;
        }

        case OP_JMP:
        {
            byte_t jmp = read_8b(&vm->instr, pc++);
            addr_t addr = read_32b(&vm->instr, pc_advance(&pc, 4));

            if (vm_jmp(vm, jmp))
                pc = addr;

            println("[jmp] jmp=%zu %u", jmp, addr);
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

char const *jmp_as_str(op_jmp_t jmp)
{
    return (char const *[]){"jmp", "jeq", "jne", "jlt", "jle", "jgt",
                            "jge", "jmb", "jbe", "jma", "jae"}[jmp];
}

typedef hm_entry(string_slice_t, addr_t) * label_entry_t;
declare_vec(label_entry_t);
define_vec(label_entry_t);

static int label_sort_cmp(const void *a, const void *b)
{
    label_entry_t x = *(label_entry_t const *)a, y = *(label_entry_t const *)b;
    return x->val < y->val ? -1 : 1;
}

void vm_instr_dump(vm_t *vm, FILE *file)
{
#define L_ADDR "0x%08x  "
#define ADDR "0x%08x      "
    drop(vec_free(label_entry_t)) vec(label_entry_t) label_refs;
    vec_new(label_entry_t)(&label_refs, NULL, 4);

    hm_iter(string_slice_t, addr_t, entry, vm->labels,
            { *vec_expand(label_entry_t)(&label_refs) = entry; });

    qsort(label_refs.data, label_refs.len, sizeof(*label_refs.data),
          label_sort_cmp);

    for (size_t ip = 0, l_ptr = 0; ip < vm->instr.len;)
    {
        addr_t addr = ip;
        op_code_t op = *(op_code_t const *)vec_get(byte_t)(&vm->instr, ip++);

        if (l_ptr < label_refs.len && label_refs.data[l_ptr]->val == addr)
        {
            fprintln(file, L_ADDR slice_fmt ":", addr,
                     use(label_refs.data[l_ptr]->key));
            ++l_ptr;
        }

        switch (op)
        {
            case OP_NOP:
                fprintln(file, ADDR "nop", addr);
                break;

            case OP_MOVB:
            case OP_MOV:
            case OP_MOVD:
            case OP_MOVQ:
            {
                bit_width_t bw = (bit_width_t)(op - OP_MOVB);

                byte_t reg = read_8b(&vm->instr, ip++);
                qword_t imm = read(&vm->instr, bw, pc_advance(&ip, pow(2, bw)));

                fprint(file, ADDR "mov r(%u), ", addr, reg);
                fprint(file,
                       bw == BW_8    ? "0x%02x"
                       : bw == BW_16 ? "0x%04x"
                       : bw == BW_32 ? "0x%08x"
                                     : "0x%016llx",
                       imm);
                fprintln(file, " ; %zu", imm);
                break;
            }

            case OP_LOADB:
            case OP_LOAD:
            case OP_LOADD:
            case OP_LOADQ:
            {
                byte_t reg = read_8b(&vm->instr, ip++);
                dword_t addr = read_32b(&vm->instr, pc_advance(&ip, 4));
                fprintln(file, ADDR "load r(%u), [0x%08x]", addr, reg, addr);
                break;
            }

            case OP_STOREB:
            case OP_STORE:
            case OP_STORED:
            case OP_STOREQ:
            {
                dword_t addr = read_32b(&vm->instr, pc_advance(&ip, 4));
                byte_t reg = read_8b(&vm->instr, ip++);
                fprintln(file, ADDR "store [0x%08x], r(%u)", addr, addr, reg);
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

                    fprintln(file, ADDR "%s r(%u), r(%u)", addr,
                             alu_as_str(alu), reg, operand);
                }

                else
                {
                    bit_width_t bw = (bit_width_t)(op - OP_ALUB_RI);
                    qword_t imm = read(&vm->instr, bw, ip);

                    ip += pow(2, bw);

                    fprint(file, ADDR "%s r(%u), ", addr, alu_as_str(alu), reg);
                    fprint(file,
                           bw == BW_8    ? "0x%02x"
                           : bw == BW_16 ? "0x%04x"
                           : bw == BW_32 ? "0x%08x"
                                         : "0x%016llx",
                           imm);
                    fprintln(file, " ; %zu", imm);
                }

                break;
            }

            case OP_CMPB_RI:
            case OP_CMP_RI:
            case OP_CMPD_RI:
            case OP_CMPQ_RI:
            case OP_CMPB_RR:
            case OP_CMP_RR:
            case OP_CMPD_RR:
            case OP_CMPQ_RR:
            {
                byte_t base = read_8b(&vm->instr, ip++);

                if (op >= OP_CMPB_RR)
                {
                    byte_t target = read_8b(&vm->instr, ip++);
                    fprintln(file, ADDR "cmp r(%u), r(%u)", addr, base, target);
                }
                else
                {
                    bit_width_t bw = (bit_width_t)(op - OP_CMPB_RI);
                    qword_t imm =
                        read(&vm->instr, bw, pc_advance(&ip, pow(2, bw)));

                    fprint(file, ADDR "cmp r(%u), ", addr, base);
                    fprintln(file,
                             bw == BW_8    ? "0x%02x"
                             : bw == BW_16 ? "0x%04x"
                             : bw == BW_32 ? "0x%08x"
                                           : "0x%016llx",
                             imm);
                }

                break;
            }

            case OP_JMP:
            {
                op_jmp_t jmp = read_8b(&vm->instr, ip++);
                addr_t j_addr = read_32b(&vm->instr, pc_advance(&ip, 4));
                fprintln(file, ADDR "%s [0x%08x]", addr, jmp_as_str(jmp),
                         j_addr);
                break;
            }

            default:
                panic("unknown operation code provided: %u", op);
        }
    }

#undef ADDR
}
