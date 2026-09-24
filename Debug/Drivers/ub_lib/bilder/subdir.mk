################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/ub_lib/bilder/GUI1.c \
../Drivers/ub_lib/bilder/GUI2.c 

OBJS += \
./Drivers/ub_lib/bilder/GUI1.o \
./Drivers/ub_lib/bilder/GUI2.o 

C_DEPS += \
./Drivers/ub_lib/bilder/GUI1.d \
./Drivers/ub_lib/bilder/GUI2.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/ub_lib/bilder/%.o Drivers/ub_lib/bilder/%.su Drivers/ub_lib/bilder/%.cyclo: ../Drivers/ub_lib/bilder/%.c Drivers/ub_lib/bilder/subdir.mk
	@arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DUSE_HAL_DRIVER -DARM_MATH_CM4 -DDEBUG -DSTM32F429xx -c -I../Drivers/CMSIS/Include -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/DSP/Include -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I"../Drivers/ub_lib/inc" -O0 -ffunction-sections -fdata-sections -Wall -Wfatal-errors -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-ub_lib-2f-bilder

clean-Drivers-2f-ub_lib-2f-bilder:
	-$(RM) ./Drivers/ub_lib/bilder/GUI1.cyclo ./Drivers/ub_lib/bilder/GUI1.d ./Drivers/ub_lib/bilder/GUI1.o ./Drivers/ub_lib/bilder/GUI1.su ./Drivers/ub_lib/bilder/GUI2.cyclo ./Drivers/ub_lib/bilder/GUI2.d ./Drivers/ub_lib/bilder/GUI2.o ./Drivers/ub_lib/bilder/GUI2.su

.PHONY: clean-Drivers-2f-ub_lib-2f-bilder

