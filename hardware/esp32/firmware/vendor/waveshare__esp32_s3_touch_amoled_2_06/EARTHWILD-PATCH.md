# Earthwild watch display patch

Based on Waveshare esp32_s3_touch_amoled_2_06 BSP 2.0.1, copied from the
pinned component registry package; original copyright and LICENSE retained.

The watch panel uses QSPI, not an RGB parallel interface. Register it through
lvgl_port_add_disp so panel-IO completion releases the LVGL flush. Allocate two
DMA-capable draw buffers at startup, disable unused display software rotation,
and use a 12-row draw height in the watch target. This avoids late SPI private
TX bounce-buffer allocations, which failed on the physical watch and left a
white screen. Board pinouts, initialization commands, touch and brightness
interfaces remain the vendor implementations.

The application uses the official power-key IRQ mapping: short PWR sleeps the
screen while motion sensing continues; long PWR saves then powers off.
