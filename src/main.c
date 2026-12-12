#include "instr.h"
#include "utils/drop.h"
#include "utils/log.h"
#include "vm.h"

int main()
{
    drop(vm_free) vm_t vm;
    vm_new(&vm);

    vm_label_at(&vm, as_slice("__start"), 0);
    vm_label_at(&vm, as_slice("loop"), 3);
    vm_label_at(&vm, as_slice("end"), UINT32_MAX);

    mov(&vm.instr, BW_8, R1, 0);

    cmp_ri(&vm.instr, BW_8, R1, 3);
    jmp(&vm.instr, JMP_AE, vm_label_addr(&vm, as_slice("end")));

    alu_ri(&vm.instr, BW_8, ALU_ADD, R1, 1);
    jmp(&vm.instr, JMP_UC, vm_label_addr(&vm, as_slice("loop")));

    vec_for_each(byte_t, b, vm.instr, {
        print("%02x ", *b);
        if ((i + 1) % 8 == 0)
            println("");
    });

    println("");
    vm_instr_dump(&vm, stdout);
    vm_execute(&vm);

    return 0;
}
