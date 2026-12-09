#include "instr.h"
#include "utils/drop.h"
#include "utils/log.h"
#include "vm.h"

int main()
{
    drop(vm_free) vm_t vm;
    vm_new(&vm);

    MOV(vm.instr, R1, 122);
    MOV(vm.instr, R2, 123);
    CMP_RR(vm.instr, R1, R2);

    MOVQ(vm.instr, R4, UINT32_MAX);
    ALU_RI(vm.instr, ALU_ADD, R4, 1);

    vec_for_each(byte_t, b, vm.instr, {
        print("%02x ", *b);
        if ((i + 1) % 8 == 0)
            println("");
    });

    println("");
    vm_execute(&vm);
    vm_instr_dump(&vm, stdout);

    return 0;
}
