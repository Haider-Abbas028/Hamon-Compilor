/* Tiny simulator that executes the generated target instructions. */
#ifndef HAMON_VM_H
#define HAMON_VM_H

/* Run the current instruction list. Returns 0 on normal HALT. */
int vm_run(void);

#endif
