################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Service/Src/button_service.c \
../Core/Service/Src/device_fsm.c \
../Core/Service/Src/event_queue.c \
../Core/Service/Src/led_service.c \
../Core/Service/Src/pc_comm_service.c \
../Core/Service/Src/uart_service.c 

OBJS += \
./Core/Service/Src/button_service.o \
./Core/Service/Src/device_fsm.o \
./Core/Service/Src/event_queue.o \
./Core/Service/Src/led_service.o \
./Core/Service/Src/pc_comm_service.o \
./Core/Service/Src/uart_service.o 

C_DEPS += \
./Core/Service/Src/button_service.d \
./Core/Service/Src/device_fsm.d \
./Core/Service/Src/event_queue.d \
./Core/Service/Src/led_service.d \
./Core/Service/Src/pc_comm_service.d \
./Core/Service/Src/uart_service.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Service/Src/%.o Core/Service/Src/%.su Core/Service/Src/%.cyclo: ../Core/Service/Src/%.c Core/Service/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L431xx -c -I../Core/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -I"D:/Code/ST/SMOKECALIB_BOARD/Core/Service/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Service-2f-Src

clean-Core-2f-Service-2f-Src:
	-$(RM) ./Core/Service/Src/button_service.cyclo ./Core/Service/Src/button_service.d ./Core/Service/Src/button_service.o ./Core/Service/Src/button_service.su ./Core/Service/Src/device_fsm.cyclo ./Core/Service/Src/device_fsm.d ./Core/Service/Src/device_fsm.o ./Core/Service/Src/device_fsm.su ./Core/Service/Src/event_queue.cyclo ./Core/Service/Src/event_queue.d ./Core/Service/Src/event_queue.o ./Core/Service/Src/event_queue.su ./Core/Service/Src/led_service.cyclo ./Core/Service/Src/led_service.d ./Core/Service/Src/led_service.o ./Core/Service/Src/led_service.su ./Core/Service/Src/pc_comm_service.cyclo ./Core/Service/Src/pc_comm_service.d ./Core/Service/Src/pc_comm_service.o ./Core/Service/Src/pc_comm_service.su ./Core/Service/Src/uart_service.cyclo ./Core/Service/Src/uart_service.d ./Core/Service/Src/uart_service.o ./Core/Service/Src/uart_service.su

.PHONY: clean-Core-2f-Service-2f-Src

