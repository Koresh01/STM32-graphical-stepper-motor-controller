################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Libraries/ST7789/Src/fonts.c \
../Libraries/ST7789/Src/st7789.c 

OBJS += \
./Libraries/ST7789/Src/fonts.o \
./Libraries/ST7789/Src/st7789.o 

C_DEPS += \
./Libraries/ST7789/Src/fonts.d \
./Libraries/ST7789/Src/st7789.d 


# Each subdirectory must supply rules for building sources it contributes
Libraries/ST7789/Src/%.o Libraries/ST7789/Src/%.su Libraries/ST7789/Src/%.cyclo: ../Libraries/ST7789/Src/%.c Libraries/ST7789/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I"C:/Users/KoreshNoyt/Desktop/Проекты STM/STM32-graphical-stepper-motor-controller/Libraries/ST7789/Inc" -I"C:/Users/KoreshNoyt/Desktop/Проекты STM/STM32-graphical-stepper-motor-controller/Libraries/Encoder/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Libraries-2f-ST7789-2f-Src

clean-Libraries-2f-ST7789-2f-Src:
	-$(RM) ./Libraries/ST7789/Src/fonts.cyclo ./Libraries/ST7789/Src/fonts.d ./Libraries/ST7789/Src/fonts.o ./Libraries/ST7789/Src/fonts.su ./Libraries/ST7789/Src/st7789.cyclo ./Libraries/ST7789/Src/st7789.d ./Libraries/ST7789/Src/st7789.o ./Libraries/ST7789/Src/st7789.su

.PHONY: clean-Libraries-2f-ST7789-2f-Src

