# Usage: make TARGET=sky CONTIKI=/path/to/contiki-ng [ADAPTIVE=0]
CONTIKI_PROJECT = sink-node sensor-node
all: $(CONTIKI_PROJECT)

CONTIKI ?= ../../contiki-ng

# 1 = send only when readings change enough, 0 = send every sample
ADAPTIVE ?= 1
CFLAGS += -DADAPTIVE=$(ADAPTIVE)

# CSMA keeps the radio on all the time. TSCH, which lets it sleep, does not fit
# in the 48 KB of flash on a Tmote Sky together with RPL and UDP.
MAKE_MAC = MAKE_MAC_CSMA

include $(CONTIKI)/Makefile.include
