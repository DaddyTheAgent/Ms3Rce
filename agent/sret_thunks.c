#include "ms3agent.h"

__attribute__((naked)) uint64_t th_sret1(void *self, uint32_t vtoff, uint64_t arg) {
    __asm__ volatile(
        "push %ebp\n"
        "mov %esp, %ebp\n"
        "sub $0x10, %esp\n"
        "mov 0x8(%ebp), %ecx\n"
        "mov 0xc(%ebp), %eax\n"
        "add (%ecx), %eax\n"
        "pushl 0x14(%ebp)\n"
        "pushl 0x10(%ebp)\n"
        "lea -8(%ebp), %edx\n"
        "push %edx\n"
        "call *(%eax)\n"
        "mov -8(%ebp), %eax\n"
        "mov -4(%ebp), %edx\n"
        "mov %ebp, %esp\n"
        "pop %ebp\n"
        "ret\n");
}

__attribute__((naked)) uint64_t th_sret2(void *self, uint32_t vtoff, uint64_t a, uint32_t b) {
    __asm__ volatile(
        "push %ebp\n"
        "mov %esp, %ebp\n"
        "sub $0x10, %esp\n"
        "mov 0x8(%ebp), %ecx\n"
        "mov 0xc(%ebp), %eax\n"
        "add (%ecx), %eax\n"
        "pushl 0x18(%ebp)\n"
        "pushl 0x14(%ebp)\n"
        "pushl 0x10(%ebp)\n"
        "lea -8(%ebp), %edx\n"
        "push %edx\n"
        "call *(%eax)\n"
        "mov -8(%ebp), %eax\n"
        "mov -4(%ebp), %edx\n"
        "mov %ebp, %esp\n"
        "pop %ebp\n"
        "ret\n");
}

__attribute__((naked)) uint64_t th_sret0(void *self, uint32_t vtoff) {
    __asm__ volatile(
        "push %ebp\n"
        "mov %esp, %ebp\n"
        "sub $0x10, %esp\n"
        "mov 0x8(%ebp), %ecx\n"
        "mov 0xc(%ebp), %eax\n"
        "add (%ecx), %eax\n"
        "lea -8(%ebp), %edx\n"
        "push %edx\n"
        "call *(%eax)\n"
        "mov -8(%ebp), %eax\n"
        "mov -4(%ebp), %edx\n"
        "mov %ebp, %esp\n"
        "pop %ebp\n"
        "ret\n");
}
