#
# DC_vid_flip - KallistiOS vid_flip() sample
#

TARGET = vid_flip.elf
BIN    = vid_flip.bin
OBJS   = main.o

all: rm-elf $(TARGET)

include $(KOS_BASE)/Makefile.rules

clean: rm-elf
	-rm -f $(OBJS) $(BIN)

rm-elf:
	-rm -f $(TARGET)

$(TARGET): $(OBJS)
	kos-cc -o $(TARGET) $(OBJS)

# Raw binary (optional)
$(BIN): $(TARGET)
	$(KOS_OBJCOPY) -R .stack -O binary $(TARGET) $(BIN)

run: $(TARGET)
	$(KOS_LOADER) $(TARGET)

dist: $(TARGET)
	-rm -f $(OBJS)
	$(KOS_STRIP) $(TARGET)

.PHONY: all clean rm-elf run dist
