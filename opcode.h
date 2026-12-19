#ifndef MY64_OPCODE_H
#define MY64_OPCODE_H
/* 64-bit instructions: 0x00 - 0xBF */
#define MY64_OP_NOP       0x00
#define MY64_OP_MOV       0x01
#define MY64_OP_LDI       0x02
#define MY64_OP_LOAD      0x03
#define MY64_OP_STORE     0x07
#define MY64_OP_PUSH      0x08
#define MY64_OP_POP       0x09
#define MY64_OP_ADJSP     0x0A
/* Integer arithmetic */
#define MY64_OP_ADD       0x20
#define MY64_OP_SUB       0x21
#define MY64_OP_MUL       0x22
#define MY64_OP_DIVU      0x23
#define MY64_OP_DIVS      0x24
/* Bit operations */
#define MY64_OP_AND       0x40
#define MY64_OP_OR        0x41
#define MY64_OP_XOR       0x42
#define MY64_OP_NOT       0x43
/* Shift operations */
#define MY64_OP_SHL       0x50
#define MY64_OP_SHR       0x51
#define MY64_OP_SAR       0x52
/* Conditional branches */
#define MY64_OP_BEQ       0x60
#define MY64_OP_BNE       0x61
#define MY64_OP_BLT       0x62
#define MY64_OP_BGT       0x63
#define MY64_OP_BLE       0x64
#define MY64_OP_BGE       0x65
/* Unsigned conditional branches */
#define MY64_OP_BLTU      0x66
#define MY64_OP_BGTU      0x67
#define MY64_OP_BLEU      0x68
#define MY64_OP_BGEU      0x69
/* Control */
#define MY64_OP_JMP       0x70
#define MY64_OP_HALT      0x71
#define MY64_OP_CALL      0x72
#define MY64_OP_RET       0x73
/* 128-bit instructions */
#define MY64_OP_LDI64     0xC0
/* Instruction length */
#endif
