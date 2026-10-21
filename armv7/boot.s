@ The firmware enters the image in hypervisor mode, on all four cores, and leaves no
@ defined stack, none of which a Micron module body can handle today.
@ Everything else of the machine access is Micron. 

    .arch armv7ve @ the virtualization extensions, for the hypervisor mode entry
    .section .text.boot, "ax"
    .global _boot
_boot:
    b hyp
marker:
    .word 0x4D494352
    .word 0x4E535442
imgend:
    .word 0x800000  @ end of the image, patched by mkimage.py

hyp:
    mrs r0, cpsr
    and r1, r0, #0x1f
    cmp r1, #0x1a   @ hypervisor mode
    bne park
    adr r2, park
    mov r1, #0x1d3  @ supervisor mode, interrupts disabled
    msr spsr_hyp, r1
    msr elr_hyp, r2
    eret

park:
    mrc p15, 0, r0, c0, c0, 5   @ MPIDR
    ands r0, r0, #3
    beq boot
wait:
    wfi        @ the secondary cores are not used
    b wait

boot:
    ldr r0, imgend
    mov r1, #8
    str r0, [r1]    @ the memory layout of the machine, see Kernel.Init
    add sp, r0, #0x50000   @ the IRQ stack and the system stack follow the image
    b _start
    

