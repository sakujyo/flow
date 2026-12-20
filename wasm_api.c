#include "isa.h"
#include "wasm_api.h"

/* The WebAssembly adapter owns one emulator instance. */
static MY64_CPU cpu;

#if defined(__wasm__)
#define MY64_WASM_EXPORT(name) __attribute__((export_name(name)))
#else
#define MY64_WASM_EXPORT(name)
#endif

MY64_WASM_EXPORT("my64_init")
void my64_wasm_init(void)
{
    my64_cpu_init(&cpu);
}

/* Pointer to the emulator's byte-addressed memory in WASM linear memory. */
MY64_WASM_EXPORT("my64_memory_ptr")
uint32_t my64_wasm_memory_ptr(void)
{
    return (uint32_t)(uintptr_t)&cpu.memory[0];
}

/* Start execution at an aligned address; memory is deliberately preserved. */
MY64_WASM_EXPORT("my64_start")
int my64_wasm_start(uint32_t entry_point)
{
    if (entry_point > MY64_MEMORY_SIZE ||
        (entry_point & (MY64_INSN_SIZE - 1)) != 0) {
        return 0;
    }

    my64_cpu_reset(&cpu);
    cpu.pc = entry_point;
    if (cpu.pc == MY64_MEMORY_SIZE)
        cpu.halted = 1;
    return 1;
}

MY64_WASM_EXPORT("my64_reset")
void my64_wasm_reset(void)
{
    my64_cpu_reset(&cpu);
}

MY64_WASM_EXPORT("my64_step")
int my64_wasm_step(void)
{
    return my64_cpu_step(&cpu);
}

MY64_WASM_EXPORT("my64_run")
int my64_wasm_run(uint64_t max_steps)
{
    return my64_cpu_run(&cpu, max_steps);
}

MY64_WASM_EXPORT("my64_get_register")
uint64_t my64_wasm_get_register(uint32_t index)
{
    if (index >= MY64_REGISTER_COUNT)
        return 0;
    return cpu.r[index];
}

MY64_WASM_EXPORT("my64_get_pc")
uint64_t my64_wasm_get_pc(void)
{
    return cpu.pc;
}

MY64_WASM_EXPORT("my64_get_sp")
uint64_t my64_wasm_get_sp(void)
{
    return cpu.sp;
}

MY64_WASM_EXPORT("my64_get_halted")
int my64_wasm_get_halted(void)
{
    return cpu.halted;
}

MY64_WASM_EXPORT("my64_get_error")
int my64_wasm_get_error(void)
{
    return cpu.error;
}

MY64_WASM_EXPORT("my64_error_message_ptr")
uint32_t my64_wasm_error_message_ptr(void)
{
    return (uint32_t)(uintptr_t)&cpu.error_message[0];
}
