all:clean | flash

flash: build/main.bin
	@echo "Writing flash ... "
	st-flash --reset write build/main.bin 0x8000000

build/main.bin: build/main.elf
	@echo "Building executable ..."
	arm-none-eabi-objcopy -O binary build/main.elf build/main.bin


build/main.elf: build/main.o
	@echo "Creating ELF ..."
	arm-none-eabi-gcc -T STM32F411CEU6.ld -nostdlib build/main.o -o build/main.elf

build/main.o: main.c | build
	@echo "Compiling ..."
	cd build && arm-none-eabi-gcc -mcpu=cortex-m4 ../main.c -c

build:
	mkdir build

clean:
	rm -rf build
