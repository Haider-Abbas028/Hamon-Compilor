#ifndef HAMON_VM_H
#define HAMON_VM_H

/* Execute generated Hamon instructions.
   Returns 0 on success and non-zero on runtime failure. */
int vm_run(void);

#endif