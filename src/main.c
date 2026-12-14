#include "instr.h"
#include "utils/drop.h"
#include "utils/log.h"
#include "vm.h"

void sample_instr(vm_t *vm)
{
    __DEBUG = false;
    vm_label_at(vm, as_slice("__start"), 0);

    // write something in memory
    addr_t rand = UINT16_MAX;
    char const *sample = "hello, world";
    size_t n = strlen(sample);

    vm_label(vm, as_slice("__write_hello_world"));
    for (size_t i = 0; i < n; ++i)
    {
        // write_8b(&vm->mem, rand + i, sample[i]);
        mov(&vm->instr, BW_8, R1, sample[i]);
        store(&vm->instr, BW_8, rand + i, R1);
    }

    // write_8b(&vm->mem, rand + n, '\0');
    mov(&vm->instr, BW_8, R1, '\0');
    store(&vm->instr, BW_8, rand + n, R1);

    vm_label(vm, as_slice("__write_hello_world_end"));

    mov(&vm->instr, BW_32, R1, rand);

    vm_label(vm, as_slice("print_hello_world"));
    mov(&vm->instr, BW_8, XA, 1);
    mov(&vm->instr, BW_8, XB, 5);
    mov_r(&vm->instr, BW_32, XC, R1);

    syscall(&vm->instr, SYS_WRITE);

    vm_label(vm, as_slice("new_line"));
    mov(&vm->instr, BW_8, XB, 4);
    mov(&vm->instr, BW_32, XC, '\n');

    syscall(&vm->instr, SYS_WRITE);

    vm_label(vm, as_slice("address"));
    mov(&vm->instr, BW_8, XB, 1);
    mov_r(&vm->instr, BW_32, XC, R1);

    syscall(&vm->instr, SYS_WRITE);

    vm_label(vm, as_slice("new_line_1"));
    mov(&vm->instr, BW_8, XB, 4);
    mov(&vm->instr, BW_32, XC, '\n');

    syscall(&vm->instr, SYS_WRITE);

    // force exit
    vm_label(vm, as_slice("force_exit"));
    mov(&vm->instr, BW_8, XA, 1);
    syscall(&vm->instr, SYS_EXIT);
}

int main()
{
    drop(vm_free) vm_t vm;
    vm_new(&vm);

    sample_instr(&vm);

    vm_instr_dump(&vm, stdout);
    vm_execute(&vm);

    return 0;
}
