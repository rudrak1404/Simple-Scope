################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/ub_lib/src/stm32_ub_button.c \
../Drivers/ub_lib/src/stm32_ub_font.c \
../Drivers/ub_lib/src/stm32_ub_graphic2d.c \
../Drivers/ub_lib/src/stm32_ub_lcd_ili9341.c \
../Drivers/ub_lib/src/stm32_ub_sdram.c \
../Drivers/ub_lib/src/stm32_ub_touch_stmpe811.c \
../Drivers/ub_lib/src/stm32_ub_uart.c 

OBJS += \
./Drivers/ub_lib/src/stm32_ub_button.o \
./Drivers/ub_lib/src/stm32_ub_font.o \
./Drivers/ub_lib/src/stm32_ub_graphic2d.o \
./Drivers/ub_lib/src/stm32_ub_lcd_ili9341.o \
./Drivers/ub_lib/src/stm32_ub_sdram.o \
./Drivers/ub_lib/src/stm32_ub_touch_stmpe811.o \
./Drivers/ub_lib/src/stm32_ub_uart.o 

C_DEPS += \
./Drivers/ub_lib/src/stm32_ub_button.d \
./Drivers/ub_lib/src/stm32_ub_font.d \
./Drivers/ub_lib/src/stm32_ub_graphic2d.d \
./Drivers/ub_lib/src/stm32_ub_lcd_ili9341.d \
./Drivers/ub_lib/src/stm32_ub_sdram.d \
./Drivers/ub_lib/src/stm32_ub_touch_stmpe811.d \
./Drivers/ub_lib/src/stm32_ub_uart.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/ub_lib/src/%.o Drivers/ub_lib/src/%.su Drivers/ub_lib/src/%.cyclo: ../Drivers/ub_lib/src/%.c Drivers/ub_lib/src/subdir.mk
	@arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DUSE_HAL_DRIVER -DARM_MATH_CM4 -DDEBUG -DSTM32F429xx -c -I../Drivers/CMSIS/Include -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/DSP/Include -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I"../Drivers/ub_lib/inc" -O0 -ffunction-sections -fdata-sections -Wall -Wfatal-errors -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-ub_lib-2f-src

clean-Drivers-2f-ub_lib-2f-src:
	-$(RM) ./Drivers/ub_lib/src/stm32_ub_button.cyclo ./Drivers/ub_lib/src/stm32_ub_button.d ./Drivers/ub_lib/src/stm32_ub_button.o ./Drivers/ub_lib/src/stm32_ub_button.su ./Drivers/ub_lib/src/stm32_ub_font.cyclo ./Drivers/ub_lib/src/stm32_ub_font.d ./Drivers/ub_lib/src/stm32_ub_font.o ./Drivers/ub_lib/src/stm32_ub_font.su ./Drivers/ub_lib/src/stm32_ub_graphic2d.cyclo ./Drivers/ub_lib/src/stm32_ub_graphic2d.d ./Drivers/ub_lib/src/stm32_ub_graphic2d.o ./Drivers/ub_lib/src/stm32_ub_graphic2d.su ./Drivers/ub_lib/src/stm32_ub_lcd_ili9341.cyclo ./Drivers/ub_lib/src/stm32_ub_lcd_ili9341.d ./Drivers/ub_lib/src/stm32_ub_lcd_ili9341.o ./Drivers/ub_lib/src/stm32_ub_lcd_ili9341.su ./Drivers/ub_lib/src/stm32_ub_sdram.cyclo ./Drivers/ub_lib/src/stm32_ub_sdram.d ./Drivers/ub_lib/src/stm32_ub_sdram.o ./Drivers/ub_lib/src/stm32_ub_sdram.su ./Drivers/ub_lib/src/stm32_ub_touch_stmpe811.cyclo ./Drivers/ub_lib/src/stm32_ub_touch_stmpe811.d ./Drivers/ub_lib/src/stm32_ub_touch_stmpe811.o ./Drivers/ub_lib/src/stm32_ub_touch_stmpe811.su ./Drivers/ub_lib/src/stm32_ub_uart.cyclo ./Drivers/ub_lib/src/stm32_ub_uart.d ./Drivers/ub_lib/src/stm32_ub_uart.o ./Drivers/ub_lib/src/stm32_ub_uart.su

.PHONY: clean-Drivers-2f-ub_lib-2f-src

