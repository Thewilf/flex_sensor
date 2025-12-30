sudo openocd -s /usr/share/openocd/scripts \
  -f interface/stlink.cfg \
  -f target/stm32f7x.cfg \
  -c "adapter speed 1000; program build/nucleo_f767zi_flexforce.elf verify reset exit"