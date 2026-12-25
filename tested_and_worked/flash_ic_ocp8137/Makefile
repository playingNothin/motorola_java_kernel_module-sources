# Convenience wrapper for the out-of-tree module build.
# The object list lives in Kbuild (used by the kernel tree with M=).
KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
