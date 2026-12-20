#include "isa.h"
/* --------------------------------------------------
   Error handling
   -------------------------------------------------- */
static int cpu_error(
    MY64_CPU *cpu,
    int code,
    const char *message)
{
    size_t i = 0;
    cpu->error = code;
    if (message == NULL)
        message = "";
    while (i + 1 < sizeof(cpu->error_message) && message[i] != '\0') {
        cpu->error_message[i] = message[i];
        i++;
    }
    cpu->error_message[i] = '\0';
    return 0;
}
/* --------------------------------------------------
   Checked address calculation
   -------------------------------------------------- */
static int calculate_address(
    MY64_CPU *cpu,
    uint64_t base,
    int64_t offset,
    uint64_t *address)
{
    if (offset >= 0) {
        uint64_t positive = (uint64_t)offset;
        if (base > UINT64_MAX - positive)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Address calculation overflow"
            );
        *address = base + positive;
    }
    else {
        /* Avoid negating INT64_MIN directly */
        uint64_t negative =
            (uint64_t)(-(offset + 1)) + 1;
        if (base < negative)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Address calculation underflow"
            );
        *address = base - negative;
    }
    return 1;
}
/* --------------------------------------------------
   PC-relative target calculation
   -------------------------------------------------- */
static int calculate_branch_target(
    MY64_CPU *cpu,
    uint64_t base,
    int64_t displacement,
    uint64_t *target)
{
    uint64_t candidate;
    int64_t offset = displacement * MY64_INSN_SIZE;

    if (offset >= 0) {
        uint64_t positive = (uint64_t)offset;
        if (base > UINT64_MAX - positive)
            return cpu_error(
                cpu, MY64_ERROR_PC_RANGE,
                "Branch target overflow"
            );
        candidate = base + positive;
    }
    else {
        uint64_t negative =
            (uint64_t)(-(offset + 1)) + 1;
        if (base < negative)
            return cpu_error(
                cpu, MY64_ERROR_PC_RANGE,
                "Branch target underflow"
            );
        candidate = base - negative;
    }

    if ((candidate & 7) != 0 ||
        candidate > (uint64_t)MY64_MEMORY_SIZE)
        return cpu_error(
            cpu, MY64_ERROR_PC_RANGE,
            "Branch target out of range"
        );

    *target = candidate;
    return 1;
}
/* --------------------------------------------------
   64-bit memory access
   Byte addressing
   Little endian
   8-byte alignment required
   -------------------------------------------------- */
static int memory_read64(
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t *value)
{
    unsigned int i;
    uint64_t result = 0;
    /* Alignment check */
    if ((address & 7) != 0)
        return cpu_error(
            cpu, MY64_ERROR_ALIGNMENT,
            "Unaligned memory read"
        );
    /* Range check */
    if (address > (uint64_t)MY64_MEMORY_SIZE - 8)
        return cpu_error(
            cpu, MY64_ERROR_MEMORY,
            "Memory read out of range"
        );
    for (i = 0; i < 8; i++) {
        result |=
            ((uint64_t)cpu->memory[address + i])
            << (i * 8);
    }
    *value = result;
    return 1;
}
static int memory_write64(
    MY64_CPU *cpu,
    uint64_t address,
    uint64_t value)
{
    unsigned int i;
    /* Alignment check */
    if ((address & 7) != 0)
        return cpu_error(
            cpu, MY64_ERROR_ALIGNMENT,
            "Unaligned memory write"
        );
    /* Range check */
    if (address > (uint64_t)MY64_MEMORY_SIZE - 8)
        return cpu_error(
            cpu, MY64_ERROR_MEMORY,
            "Memory write out of range"
        );
    for (i = 0; i < 8; i++) {
        cpu->memory[address + i] =
            (uint8_t)(value >> (i * 8));
    }
    return 1;
}
/* --------------------------------------------------
   Signed interpretation
   -------------------------------------------------- */
/* Convert a 32-bit two's-complement bit pattern without an
   out-of-range unsigned-to-signed conversion. */
static int64_t sign_extend_32(uint32_t value)
{
    if (value & UINT32_C(0x80000000))
        return -1 - (int64_t)(UINT32_MAX - value);
    return (int64_t)value;
}
static int64_t as_signed(uint64_t value)
{
    int64_t result;
    uint8_t *destination = (uint8_t *)&result;
    const uint8_t *source = (const uint8_t *)&value;
    size_t i;
    for (i = 0; i < sizeof(result); i++)
        destination[i] = source[i];
    return result;
}
/* --------------------------------------------------
   CPU reset and initialization
   -------------------------------------------------- */
void my64_cpu_reset(MY64_CPU *cpu)
{
    size_t i;
    for (i = 0; i < MY64_REGISTER_COUNT; i++)
        cpu->r[i] = 0;
    cpu->pc = 0;
    /* Stack grows downward */
    cpu->sp = MY64_MEMORY_SIZE;
    cpu->halted = 0;
    cpu->error = MY64_ERROR_NONE;
    cpu->error_message[0] = '\0';
}

void my64_cpu_init(MY64_CPU *cpu)
{
    uint8_t *bytes = (uint8_t *)cpu;
    size_t i;
    for (i = 0; i < sizeof(*cpu); i++)
        bytes[i] = 0;
    /* Stack grows downward. */
    cpu->sp = MY64_MEMORY_SIZE;
}
/* --------------------------------------------------
   Instruction length
   -------------------------------------------------- */
static int get_instruction_length(
    uint8_t opcode,
    uint64_t *length)
{
    if (opcode <= 0xBF) {
        *length = MY64_INSN_SIZE;
        return 1;
    }

    if (opcode == MY64_OP_LDI64) {
        *length = MY64_EXT_INSN_SIZE;
        return 1;
    }

    return 0;
}
/* --------------------------------------------------
   Register validation
   -------------------------------------------------- */
static int validate_registers(
    MY64_CPU *cpu,
    uint8_t opcode,
    uint8_t rd,
    uint8_t ra,
    uint8_t rb)
{
    int valid_rd = 0;
    int valid_ra = 0;
    int valid_rb = 0;
    switch (opcode) {
    case MY64_OP_MOV:
    case MY64_OP_NOT:
    case MY64_OP_LOAD:
        valid_rd = 1;
        valid_ra = 1;
        break;
    case MY64_OP_LDI:
    case MY64_OP_LDI64:
        valid_rd = 1;
        break;
    case MY64_OP_STORE:
        valid_rd = 1;
        valid_ra = 1;
        break;
    case MY64_OP_ADD:
    case MY64_OP_SUB:
    case MY64_OP_MUL:
    case MY64_OP_DIVU:
    case MY64_OP_DIVS:
    case MY64_OP_AND:
    case MY64_OP_OR:
    case MY64_OP_XOR:
    case MY64_OP_SHL:
    case MY64_OP_SHR:
    case MY64_OP_SAR:
        valid_rd = 1;
        valid_ra = 1;
        valid_rb = 1;
        break;
    case MY64_OP_BEQ:
    case MY64_OP_BNE:
    case MY64_OP_BLT:
    case MY64_OP_BGT:
    case MY64_OP_BLE:
    case MY64_OP_BGE:
    case MY64_OP_BLTU:
    case MY64_OP_BGTU:
    case MY64_OP_BLEU:
    case MY64_OP_BGEU:
        valid_ra = 1;
        valid_rb = 1;
        break;
    case MY64_OP_NOP:
    case MY64_OP_HALT:
    case MY64_OP_JMP:
    case MY64_OP_CALL:
    case MY64_OP_RET:
    case MY64_OP_ADJSP:
        break;
    case MY64_OP_PUSH:
    case MY64_OP_POP:
        valid_rd = 1;
        break;
    default:
        return 1;
    }
    if ((valid_rd && rd >= MY64_REGISTER_COUNT) ||
        (valid_ra && ra >= MY64_REGISTER_COUNT) ||
        (valid_rb && rb >= MY64_REGISTER_COUNT)) {
        return cpu_error(
            cpu, MY64_ERROR_BAD_REGISTER,
            "Invalid register number"
        );
    }
    return 1;
}
/* --------------------------------------------------
   Instruction execution
   -------------------------------------------------- */
int my64_cpu_step(MY64_CPU *cpu)
{
    uint64_t instruction_pc;
    uint64_t instruction_length;
    uint64_t word;
    uint64_t extended = 0;
    uint64_t next_pc;
    uint64_t address;
    uint64_t result;
    uint8_t opcode;
    uint8_t rd;
    uint8_t ra;
    uint8_t rb;
    uint32_t immediate;
    int64_t signed_immediate;
    unsigned int shift;
    if (cpu->halted)
        return 1;
    if (cpu->error)
        return 0;
    /* Reaching the byte immediately after memory is normal termination. */
    if (cpu->pc == (uint64_t)MY64_MEMORY_SIZE) {
        cpu->halted = 1;
        return 1;
    }
    /* PC alignment */
    if (cpu->pc & 7)
        return cpu_error(
            cpu, MY64_ERROR_ALIGNMENT,
            "PC is not 8-byte aligned"
        );
    /* PC range */
    if (cpu->pc > (uint64_t)MY64_MEMORY_SIZE - 8)
        return cpu_error(
            cpu, MY64_ERROR_PC_RANGE,
            "PC out of memory range"
        );
    /* Preserve the instruction address while PC advances through fetch. */
    instruction_pc = cpu->pc;
    /* Fetch first word */
    if (!memory_read64(cpu, instruction_pc, &word))
        return 0;

    /* Advance PC as the first word has been fetched. */
    cpu->pc = instruction_pc + MY64_INSN_SIZE;

    opcode = (uint8_t)(word & 0xFF);
    rd = (uint8_t)(word >> 8);
    ra = (uint8_t)(word >> 16);
    rb = (uint8_t)(word >> 24);
    immediate = (uint32_t)(word >> 32);
    signed_immediate = sign_extend_32(immediate);

    /* Determine instruction length */
    if (!get_instruction_length(opcode, &instruction_length))
        return cpu_error(
                cpu, MY64_ERROR_UNKNOWN_INSN_LENGTH,
                "Unknown instruction length"
                );

    /* Fetch remaining words */
    if (instruction_length == MY64_EXT_INSN_SIZE) {
        if (cpu->pc >
                (uint64_t)MY64_MEMORY_SIZE - MY64_INSN_SIZE)
            return cpu_error(
                    cpu, MY64_ERROR_PC_RANGE,
                    "Extended instruction out of range"
                    );

        if (!memory_read64(cpu, cpu->pc, &extended))
            return 0;

        cpu->pc += MY64_INSN_SIZE;
    }

    /* PC now points immediately after the instruction. */
    next_pc = cpu->pc;
    if (!validate_registers(cpu, opcode, rd, ra, rb))
        return 0;
    /* Execute */
    switch (opcode) {
    case MY64_OP_NOP:
        break;
    case MY64_OP_HALT:
        cpu->halted = 1;
        break;
    case MY64_OP_MOV:
        cpu->r[rd] = cpu->r[ra];
        break;
    case MY64_OP_LDI:
        cpu->r[rd] = (uint64_t)immediate;
        break;
    case MY64_OP_LDI64:
        cpu->r[rd] = extended;
        break;
    /* Memory */
    case MY64_OP_LOAD:
        if (!calculate_address(
            cpu,
            cpu->r[ra],
            signed_immediate,
            &address))
            return 0;
        if (!memory_read64(
            cpu, address, &result))
            return 0;
        cpu->r[rd] = result;
        break;
    case MY64_OP_STORE:
        if (!calculate_address(
            cpu,
            cpu->r[ra],
            signed_immediate,
            &address))
            return 0;
        if (!memory_write64(
            cpu, address, cpu->r[rd]))
            return 0;
        break;
    /* Stack operations */
    case MY64_OP_PUSH:
        /* Check stack pointer */
        if (cpu->sp < 8 ||
            cpu->sp > MY64_MEMORY_SIZE)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Stack overflow"
            );
        address = cpu->sp - 8;
        /* Store before committing SP */
        if (!memory_write64(
            cpu, address, cpu->r[rd]))
            return 0;
        cpu->sp = address;
        break;
    case MY64_OP_POP:
        /* Check stack pointer */
        if (cpu->sp > (uint64_t)MY64_MEMORY_SIZE - 8)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Stack underflow"
            );
        /* Read before committing SP */
        if (!memory_read64(
            cpu, cpu->sp, &result))
            return 0;
        cpu->r[rd] = result;
        cpu->sp += 8;
        break;
    /* Stack pointer adjustment */
    case MY64_OP_ADJSP:
    {
        uint64_t new_sp;
        uint64_t amount;
        /* Validate current stack pointer */
        if (cpu->sp > MY64_MEMORY_SIZE)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Invalid stack pointer"
            );
        if ((cpu->sp & 7) != 0)
            return cpu_error(
                cpu, MY64_ERROR_ALIGNMENT,
                "Stack pointer is not 8-byte aligned"
            );
        /*
         * Validate adjustment alignment first.
         *
         * Both allocation and release must be
         * multiples of 8 bytes.
         */
        if ((signed_immediate % 8) != 0)
            return cpu_error(
                cpu, MY64_ERROR_ALIGNMENT,
                "ADJSP requires 8-byte alignment"
            );
        /* Calculate new stack pointer */
        if (signed_immediate < 0) {
            /* Allocate stack space */
            amount =
                (uint64_t)(-(signed_immediate + 1)) + 1;
            if (amount > cpu->sp)
                return cpu_error(
                    cpu, MY64_ERROR_MEMORY,
                    "Stack underflow"
                );
            new_sp = cpu->sp - amount;
        }
        else {
            /* Release stack space */
            amount = (uint64_t)signed_immediate;
            if (amount > MY64_MEMORY_SIZE - cpu->sp)
                return cpu_error(
                    cpu, MY64_ERROR_MEMORY,
                    "Stack overflow"
                );
            new_sp = cpu->sp + amount;
        }
        /* Commit SP only after all checks succeed */
        cpu->sp = new_sp;
        break;
    }
    /* Arithmetic */
    case MY64_OP_ADD:
        cpu->r[rd] =
            cpu->r[ra] + cpu->r[rb];
        break;
    case MY64_OP_SUB:
        cpu->r[rd] =
            cpu->r[ra] - cpu->r[rb];
        break;
    case MY64_OP_MUL:
        cpu->r[rd] =
            cpu->r[ra] * cpu->r[rb];
        break;
    case MY64_OP_DIVU:
        if (cpu->r[rb] == 0)
            return cpu_error(
                cpu, MY64_ERROR_DIV_ZERO,
                "Division by zero"
            );
        cpu->r[rd] =
            cpu->r[ra] / cpu->r[rb];
        break;
    case MY64_OP_DIVS:
    {
        int64_t a = as_signed(cpu->r[ra]);
        int64_t b = as_signed(cpu->r[rb]);
        if (b == 0)
            return cpu_error(
                cpu, MY64_ERROR_DIV_ZERO,
                "Division by zero"
            );
        if (a == INT64_MIN && b == -1)
            return cpu_error(
                cpu, MY64_ERROR_DIV_OVERFLOW,
                "Signed division overflow"
            );
        cpu->r[rd] = (uint64_t)(a / b);
        break;
    }
    /* Bit operations */
    case MY64_OP_AND:
        cpu->r[rd] =
            cpu->r[ra] & cpu->r[rb];
        break;
    case MY64_OP_OR:
        cpu->r[rd] =
            cpu->r[ra] | cpu->r[rb];
        break;
    case MY64_OP_XOR:
        cpu->r[rd] =
            cpu->r[ra] ^ cpu->r[rb];
        break;
    case MY64_OP_NOT:
        cpu->r[rd] = ~cpu->r[ra];
        break;
    /* Shift operations */
    case MY64_OP_SHL:
        shift = (unsigned int)(cpu->r[rb] & 63);
        cpu->r[rd] = cpu->r[ra] << shift;
        break;
    case MY64_OP_SHR:
        shift = (unsigned int)(cpu->r[rb] & 63);
        cpu->r[rd] = cpu->r[ra] >> shift;
        break;
    case MY64_OP_SAR:
    {
        uint64_t value = cpu->r[ra];
        shift = (unsigned int)(cpu->r[rb] & 63);
        if (shift == 0) {
            result = value;
        }
        else {
            result = value >> shift;
            if (value & 0x8000000000000000ULL) {
                result |=
                    UINT64_MAX << (64 - shift);
            }
        }
        cpu->r[rd] = result;
        break;
    }
    /* Branches */
    case MY64_OP_BEQ:
        if (cpu->r[ra] == cpu->r[rb]) {
            if (!calculate_branch_target(
                        cpu, next_pc,
                        signed_immediate,
                        &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BNE:
        if (cpu->r[ra] != cpu->r[rb]) {
            if (!calculate_branch_target(
                        cpu, next_pc,
                        signed_immediate,
                        &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BLT:
        if (as_signed(cpu->r[ra]) <
            as_signed(cpu->r[rb])) {
            if (!calculate_branch_target(
                        cpu, next_pc,
                        signed_immediate,
                        &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BGT:
        if (as_signed(cpu->r[ra]) >
            as_signed(cpu->r[rb])) {
            if (!calculate_branch_target(
                        cpu, next_pc,
                        signed_immediate,
                        &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BLE:
        if (as_signed(cpu->r[ra]) <=
            as_signed(cpu->r[rb])) {
            if (!calculate_branch_target(
                        cpu, next_pc,
                        signed_immediate,
                        &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BGE:
        if (as_signed(cpu->r[ra]) >=
            as_signed(cpu->r[rb])) {
            if (!calculate_branch_target(
                        cpu, next_pc,
                        signed_immediate,
                        &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_JMP:
        if (!calculate_branch_target(
                    cpu, next_pc,
                    signed_immediate,
                    &cpu->pc))
            return 0;
        break;
    /* Subroutine call */
    case MY64_OP_CALL:
    {
        uint64_t target;
        uint64_t new_sp;
        /* Validate stack pointer */
        if (cpu->sp > MY64_MEMORY_SIZE ||
            cpu->sp < 8)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Invalid stack pointer"
            );
        if ((cpu->sp & 7) != 0)
            return cpu_error(
                cpu, MY64_ERROR_ALIGNMENT,
                "Stack pointer is not 8-byte aligned"
            );
        new_sp = cpu->sp - 8;
        /* Calculate target before modifying stack */
        if (!calculate_branch_target(
                cpu,
                next_pc,
                signed_immediate,
                &target))
            return 0;
        /* Push return address */
        if (!memory_write64(
                cpu, new_sp, next_pc))
            return 0;
        cpu->sp = new_sp;
        cpu->pc = target;
        break;
    }
    /* Subroutine return */
    case MY64_OP_RET:
    {
        uint64_t return_address;
        /* Validate stack pointer range */
        if (cpu->sp > MY64_MEMORY_SIZE)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Invalid stack pointer"
            );
        /* Keep alignment errors distinct from range errors */
        if ((cpu->sp & 7) != 0)
            return cpu_error(
                cpu, MY64_ERROR_ALIGNMENT,
                "Stack pointer is not 8-byte aligned"
            );
        /* Check stack underflow */
        if (cpu->sp >= MY64_MEMORY_SIZE)
            return cpu_error(
                cpu, MY64_ERROR_MEMORY,
                "Stack underflow"
            );
        /* Pop return address */
        if (!memory_read64(
                cpu, cpu->sp, &return_address))
            return 0;
        /* Validate return address */
        if ((return_address & 7) != 0 ||
            return_address >
                (uint64_t)MY64_MEMORY_SIZE)
            return cpu_error(
                cpu, MY64_ERROR_PC_RANGE,
                "Invalid return address"
            );
        cpu->sp += 8;
        cpu->pc = return_address;
        break;
    }
    /* Unsigned branches */
    case MY64_OP_BLTU:
        if (cpu->r[ra] < cpu->r[rb]) {
            if (!calculate_branch_target(
                    cpu, next_pc,
                    signed_immediate,
                    &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BGTU:
        if (cpu->r[ra] > cpu->r[rb]) {
            if (!calculate_branch_target(
                    cpu, next_pc,
                    signed_immediate,
                    &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BLEU:
        if (cpu->r[ra] <= cpu->r[rb]) {
            if (!calculate_branch_target(
                    cpu, next_pc,
                    signed_immediate,
                    &cpu->pc))
                return 0;
        }
        break;
    case MY64_OP_BGEU:
        if (cpu->r[ra] >= cpu->r[rb]) {
            if (!calculate_branch_target(
                    cpu, next_pc,
                    signed_immediate,
                    &cpu->pc))
                return 0;
        }
        break;
    default:
        return cpu_error(
            cpu, MY64_ERROR_BAD_OPCODE,
            "Unknown or reserved opcode"
        );
    }
    if (cpu->pc == (uint64_t)MY64_MEMORY_SIZE)
        cpu->halted = 1;
    return 1;
}
/* --------------------------------------------------
   Run
   -------------------------------------------------- */
int my64_cpu_run(
    MY64_CPU *cpu,
    uint64_t max_steps)
{
    uint64_t steps = 0;
    if (cpu->pc == (uint64_t)MY64_MEMORY_SIZE)
        cpu->halted = 1;
    while (!cpu->halted && !cpu->error) {
        if (steps >= max_steps)
            return cpu_error(
                cpu, MY64_ERROR_STEP_LIMIT,
                "Maximum step count exceeded"
            );
        if (!my64_cpu_step(cpu))
            return 0;
        steps++;
    }
    return cpu->error == MY64_ERROR_NONE;
}
