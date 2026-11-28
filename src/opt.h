/* TAC optimizer: basic blocks, CFG and six small optimization passes. */
#ifndef HAMON_OPT_H
#define HAMON_OPT_H

/* Run all passes in place on the current TAC list. */
void opt_run(void);

/* Print how many changes each technique made. */
void opt_print_stats(void);

/* Print basic blocks and the control-flow graph. */
void opt_print_blocks(void);
void opt_print_cfg(void);

#endif
