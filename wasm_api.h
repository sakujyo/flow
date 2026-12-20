#ifndef MY64_WASM_API_H
#define MY64_WASM_API_H

#include <stdint.h>

/* Thin C ABI for a single MY64_CPU instance hosted by WebAssembly. */
void my64_wasm_init(void);
uint32_t my64_wasm_memory_ptr(void);
int my64_wasm_start(uint32_t entry_point);
void my64_wasm_reset(void);
int my64_wasm_step(void);
int my64_wasm_run(uint64_t max_steps);
uint64_t my64_wasm_get_register(uint32_t index);
uint64_t my64_wasm_get_pc(void);
uint64_t my64_wasm_get_sp(void);
int my64_wasm_get_halted(void);
int my64_wasm_get_error(void);
uint32_t my64_wasm_error_message_ptr(void);

#endif
