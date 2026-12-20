#ifndef MY64_ISA_H
#define MY64_ISA_H

#include <stdint.h>
#include <stddef.h>
#include "opcode.h"

#define MY64_REGISTER_COUNT 32
#define MY64_MEMORY_SIZE    65536
#define MY64_INSN_SIZE      8
#define MY64_EXT_INSN_SIZE  16

#if (MY64_MEMORY_SIZE % MY64_INSN_SIZE) != 0
#error "MY64_MEMORY_SIZE must be a multiple of MY64_INSN_SIZE"
#endif

typedef struct {
    uint64_t r[MY64_REGISTER_COUNT];
    uint64_t pc;
    uint64_t sp;
    uint8_t memory[MY64_MEMORY_SIZE];
    int halted;
    int error;
    char error_message[128];
} MY64_CPU;

/* Error codes */
enum {
    MY64_ERROR_NONE = 0,
    MY64_ERROR_BAD_OPCODE,
    MY64_ERROR_BAD_REGISTER,
    MY64_ERROR_MEMORY,
    MY64_ERROR_DIV_ZERO,
    MY64_ERROR_DIV_OVERFLOW,
    MY64_ERROR_ALIGNMENT,
    MY64_ERROR_PC_RANGE,
    MY64_ERROR_STEP_LIMIT,
    MY64_ERROR_UNKNOWN_INSN_LENGTH
};

/* Instruction fields */
typedef struct {
    uint8_t opcode;
    uint8_t rd;
    uint8_t ra;
    uint8_t rb;
    uint32_t immediate;
} MY64_INSN;

/* CPU API */
/* Initialize all state, including memory, to zero. */
void my64_cpu_init(MY64_CPU *cpu);
/* Reset execution state while preserving memory contents. */
void my64_cpu_reset(MY64_CPU *cpu);
int my64_cpu_step(MY64_CPU *cpu);
int my64_cpu_run(MY64_CPU *cpu, uint64_t max_steps);

#endif
