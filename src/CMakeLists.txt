add_executable(pico-blink
    main.c
)

target_link_libraries(pico-blink
	pico_stdlib

	hardware_pwm
)

pico_set_binary_type(pico-blink copy_to_ram)
pico_add_extra_outputs(pico-blink)

