################################################################################
# Automatically-generated file. Do not edit!
################################################################################

SHELL = cmd.exe

CG_TOOL_ROOT := C:/ti/ccs1200/ccs/tools/compiler/ti-cgt-arm_20.2.6.LTS

GEN_OPTS__FLAG := 
GEN_CMDS__FLAG := 

ORDERED_OBJS += \
"./main.obj" \
"./DriverLib/adc.obj" \
"./DriverLib/aes.obj" \
"./DriverLib/camera.obj" \
"./DriverLib/cpu.obj" \
"./DriverLib/crc.obj" \
"./DriverLib/des.obj" \
"./DriverLib/flash.obj" \
"./DriverLib/gpio.obj" \
"./DriverLib/hwspinlock.obj" \
"./DriverLib/i2c.obj" \
"./DriverLib/i2s.obj" \
"./DriverLib/interrupt.obj" \
"./DriverLib/pin.obj" \
"./DriverLib/prcm.obj" \
"./DriverLib/sdhost.obj" \
"./DriverLib/shamd5.obj" \
"./DriverLib/spi.obj" \
"./DriverLib/systick.obj" \
"./DriverLib/timer.obj" \
"./DriverLib/uart.obj" \
"./DriverLib/udma.obj" \
"./DriverLib/utils.obj" \
"./DriverLib/wdt.obj" \
"./MicroLib/Src/adc.obj" \
"./MicroLib/Src/audiocodec.obj" \
"./MicroLib/Src/display.obj" \
"./MicroLib/Src/i2c.obj" \
"./MicroLib/Src/i2s.obj" \
"./MicroLib/Src/nonos.obj" \
"./MicroLib/Src/pin.obj" \
"./MicroLib/Src/power.obj" \
"./MicroLib/Src/rtc.obj" \
"./MicroLib/Src/sensor.obj" \
"./MicroLib/Src/sin_lut.obj" \
"./MicroLib/Src/spi.obj" \
"./MicroLib/Src/startup.obj" \
"./MicroLib/Src/system.obj" \
"./MicroLib/Src/timer.obj" \
"./MicroLib/Src/uart.obj" \
"./MicroLib/Src/xprintf.obj" \
"../cc3220sf.cmd" \
$(GEN_CMDS__FLAG) \
-llibc.a \

-include ../makefile.init

RM := DEL /F
RMDIR := RMDIR /S/Q

# All of the sources participating in the build are defined here
-include sources.mk
-include subdir_vars.mk
-include DriverLib/subdir_vars.mk
-include MicroLib/Src/subdir_vars.mk
-include subdir_rules.mk
-include DriverLib/subdir_rules.mk
-include MicroLib/Src/subdir_rules.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(C55_DEPS)),)
-include $(C55_DEPS)
endif
ifneq ($(strip $(C_UPPER_DEPS)),)
-include $(C_UPPER_DEPS)
endif
ifneq ($(strip $(S67_DEPS)),)
-include $(S67_DEPS)
endif
ifneq ($(strip $(S62_DEPS)),)
-include $(S62_DEPS)
endif
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(OPT_DEPS)),)
-include $(OPT_DEPS)
endif
ifneq ($(strip $(C??_DEPS)),)
-include $(C??_DEPS)
endif
ifneq ($(strip $(ASM_UPPER_DEPS)),)
-include $(ASM_UPPER_DEPS)
endif
ifneq ($(strip $(S??_DEPS)),)
-include $(S??_DEPS)
endif
ifneq ($(strip $(C64_DEPS)),)
-include $(C64_DEPS)
endif
ifneq ($(strip $(CXX_DEPS)),)
-include $(CXX_DEPS)
endif
ifneq ($(strip $(S64_DEPS)),)
-include $(S64_DEPS)
endif
ifneq ($(strip $(INO_DEPS)),)
-include $(INO_DEPS)
endif
ifneq ($(strip $(CLA_DEPS)),)
-include $(CLA_DEPS)
endif
ifneq ($(strip $(S55_DEPS)),)
-include $(S55_DEPS)
endif
ifneq ($(strip $(SV7A_DEPS)),)
-include $(SV7A_DEPS)
endif
ifneq ($(strip $(C62_DEPS)),)
-include $(C62_DEPS)
endif
ifneq ($(strip $(C67_DEPS)),)
-include $(C67_DEPS)
endif
ifneq ($(strip $(PDE_DEPS)),)
-include $(PDE_DEPS)
endif
ifneq ($(strip $(K_DEPS)),)
-include $(K_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
ifneq ($(strip $(CC_DEPS)),)
-include $(CC_DEPS)
endif
ifneq ($(strip $(C++_DEPS)),)
-include $(C++_DEPS)
endif
ifneq ($(strip $(C43_DEPS)),)
-include $(C43_DEPS)
endif
ifneq ($(strip $(S43_DEPS)),)
-include $(S43_DEPS)
endif
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(CPP_DEPS)),)
-include $(CPP_DEPS)
endif
ifneq ($(strip $(SA_DEPS)),)
-include $(SA_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
EXE_OUTPUTS += \
P3.3-TimerInterrupt.out \

EXE_OUTPUTS__QUOTED += \
"P3.3-TimerInterrupt.out" \

BIN_OUTPUTS += \
P3.3-TimerInterrupt.bin \

BIN_OUTPUTS__QUOTED += \
"P3.3-TimerInterrupt.bin" \


# All Target
all: $(OBJS) $(CMD_SRCS) $(GEN_CMDS)
	@$(MAKE) --no-print-directory -Onone "P3.3-TimerInterrupt.out"

# Tool invocations
P3.3-TimerInterrupt.out: $(OBJS) $(CMD_SRCS) $(GEN_CMDS)
	@echo 'Building target: "$@"'
	@echo 'Invoking: ARM Linker'
	"C:/ti/ccs1200/ccs/tools/compiler/ti-cgt-arm_20.2.6.LTS/bin/armcl" -mv7M4 --code_state=16 --float_support=none -me --define=DeviceFamily_CC3220 --define=ccs --define=NORTOS_SUPPORT -g --diag_warning=225 --diag_warning=255 --diag_wrap=off --display_error_number --gen_func_subsections=on -z -m"P3.3-TimerInterrupt.map" -i"C:/MCT/P3.3-TimerInterrupt/source" -i"C:/MCT/P3.3-TimerInterrupt/kernel/nortos" -i"C:/ti/ccs1200/ccs/tools/compiler/ti-cgt-arm_20.2.6.LTS/lib" --diag_suppress=10063 --diag_wrap=off --display_error_number --warn_sections --xml_link_info="P3.3-TimerInterrupt_linkInfo.xml" --entry_point=resetISR --rom_model -o "P3.3-TimerInterrupt.out" $(ORDERED_OBJS)
	@echo 'Finished building target: "$@"'
	@echo ' '
	@$(MAKE) --no-print-directory post-build

P3.3-TimerInterrupt.bin: $(EXE_OUTPUTS)
	@echo 'Building secondary target: "$@"'
	@echo 'Invoking: ARM Hex Utility'
	"C:/ti/ccs1200/ccs/tools/compiler/ti-cgt-arm_20.2.6.LTS/bin/armhex" --diag_wrap=off -o "P3.3-TimerInterrupt.bin" $(EXE_OUTPUTS__QUOTED)
	@echo 'Finished building secondary target: "$@"'
	@echo ' '
	@$(MAKE) --no-print-directory post-build

# Other Targets
clean:
	-$(RM) $(BIN_OUTPUTS__QUOTED)$(EXE_OUTPUTS__QUOTED)
	-$(RM) "main.obj" "DriverLib\adc.obj" "DriverLib\aes.obj" "DriverLib\camera.obj" "DriverLib\cpu.obj" "DriverLib\crc.obj" "DriverLib\des.obj" "DriverLib\flash.obj" "DriverLib\gpio.obj" "DriverLib\hwspinlock.obj" "DriverLib\i2c.obj" "DriverLib\i2s.obj" "DriverLib\interrupt.obj" "DriverLib\pin.obj" "DriverLib\prcm.obj" "DriverLib\sdhost.obj" "DriverLib\shamd5.obj" "DriverLib\spi.obj" "DriverLib\systick.obj" "DriverLib\timer.obj" "DriverLib\uart.obj" "DriverLib\udma.obj" "DriverLib\utils.obj" "DriverLib\wdt.obj" "MicroLib\Src\adc.obj" "MicroLib\Src\audiocodec.obj" "MicroLib\Src\display.obj" "MicroLib\Src\i2c.obj" "MicroLib\Src\i2s.obj" "MicroLib\Src\nonos.obj" "MicroLib\Src\pin.obj" "MicroLib\Src\power.obj" "MicroLib\Src\rtc.obj" "MicroLib\Src\sensor.obj" "MicroLib\Src\sin_lut.obj" "MicroLib\Src\spi.obj" "MicroLib\Src\startup.obj" "MicroLib\Src\system.obj" "MicroLib\Src\timer.obj" "MicroLib\Src\uart.obj" "MicroLib\Src\xprintf.obj" 
	-$(RM) "main.d" "DriverLib\adc.d" "DriverLib\aes.d" "DriverLib\camera.d" "DriverLib\cpu.d" "DriverLib\crc.d" "DriverLib\des.d" "DriverLib\flash.d" "DriverLib\gpio.d" "DriverLib\hwspinlock.d" "DriverLib\i2c.d" "DriverLib\i2s.d" "DriverLib\interrupt.d" "DriverLib\pin.d" "DriverLib\prcm.d" "DriverLib\sdhost.d" "DriverLib\shamd5.d" "DriverLib\spi.d" "DriverLib\systick.d" "DriverLib\timer.d" "DriverLib\uart.d" "DriverLib\udma.d" "DriverLib\utils.d" "DriverLib\wdt.d" "MicroLib\Src\adc.d" "MicroLib\Src\audiocodec.d" "MicroLib\Src\display.d" "MicroLib\Src\i2c.d" "MicroLib\Src\i2s.d" "MicroLib\Src\nonos.d" "MicroLib\Src\pin.d" "MicroLib\Src\power.d" "MicroLib\Src\rtc.d" "MicroLib\Src\sensor.d" "MicroLib\Src\sin_lut.d" "MicroLib\Src\spi.d" "MicroLib\Src\startup.d" "MicroLib\Src\system.d" "MicroLib\Src\timer.d" "MicroLib\Src\uart.d" "MicroLib\Src\xprintf.d" 
	-@echo 'Finished clean'
	-@echo ' '

post-build:
	-C:/ti/ccs1200/ccs/utils/tiobj2bin/tiobj2bin P3.3-TimerInterrupt.out P3.3-TimerInterrupt.bin C:/ti/ccs1200/ccs/tools/compiler/ti-cgt-arm_20.2.6.LTS/bin/armofd C:/ti/ccs1200/ccs/tools/compiler/ti-cgt-arm_20.2.6.LTS/bin/armhex C:/ti/ccs1200/ccs/utils/tiobj2bin/mkhex4bin
	-@echo ' '

.PHONY: all clean dependents
.SECONDARY:

-include ../makefile.targets

