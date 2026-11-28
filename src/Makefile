CC      = cc
CFLAGS  = -Wall -Wextra -O2 -D_POSIX_C_SOURCE=200809L

TARGETS = demo_signal_vs_sigaction demo_block_pending demo_unblock_nested demo_proc_sigchld controller

all: $(TARGETS)

demo_signal_vs_sigaction: demo_signal_vs_sigaction.c
	$(CC) $(CFLAGS) -o $@ $<

demo_block_pending: demo_block_pending.c
	$(CC) $(CFLAGS) -o $@ $<

demo_unblock_nested: demo_unblock_nested.c
	$(CC) $(CFLAGS) -o $@ $<

demo_proc_sigchld: demo_proc_sigchld.c
	$(CC) $(CFLAGS) -o $@ $<

controller: controller.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS)

.PHONY: all clean
