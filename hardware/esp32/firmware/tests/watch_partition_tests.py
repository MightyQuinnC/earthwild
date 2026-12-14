"""The watch's larger apps must never overlap either durable save partition."""
from pathlib import Path
import unittest
class WatchLayout(unittest.TestCase):
 def test_bounded_disjoint_slots_and_preserved_saves(self):
  root=Path(__file__).resolve().parents[1];parts={}
  for raw in (root/'partitions.watch206.csv').read_text().splitlines():
   if not raw.strip() or raw.startswith('#'):continue
   name,kind,sub,off,size,*_=raw.split(',');parts[name]=(int(off,0),int(size,0))
  self.assertEqual(parts['game_save'],(0xe20000,0x40000));self.assertEqual(parts['family_archive'],(0xe60000,0x1a0000))
  regions=sorted((off,off+size,name) for name,(off,size) in parts.items())
  for i,(start,end,name) in enumerate(regions):
   self.assertLessEqual(end,32*1024*1024)
   if i:self.assertLessEqual(regions[i-1][1],start)
  self.assertEqual(parts['ota_0'][1],0xd00000);self.assertEqual(parts['ota_1'][1],0xd00000)
 def test_watch_allocator(self):
  root=Path(__file__).resolve().parents[1];defaults=(root/'sdkconfig.watch206.defaults').read_text();self.assertIn('CONFIG_LV_USE_CLIB_MALLOC=y',defaults);self.assertIn('CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=y',defaults);self.assertIn('CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0',defaults);self.assertIn('CONFIG_SPIRAM_MALLOC_RESERVE_INTERNAL=65536',defaults)
 def test_qspi_transport_and_small_dma_buffers(self):
  root=Path(__file__).resolve().parents[1]
  source=(root/'vendor/waveshare__esp32_s3_touch_amoled_2_06/esp32_s3_touch_amoled_2_06.c').read_text()
  self.assertIn('lvgl_port_add_disp(&disp_cfg)',source)
  self.assertNotIn('lvgl_port_add_disp_rgb(&disp_cfg',source)
  self.assertIn('.buff_dma = true',source)
  self.assertIn('CONFIG_BSP_DISPLAY_LVGL_BUF_HEIGHT=12',(root/'sdkconfig.watch206.defaults').read_text())
if __name__=='__main__':unittest.main()
