"""Art conversion contract: one transform per species/growth row, 300 frames."""
import json,unittest
from pathlib import Path
class MoodAssets(unittest.TestCase):
 def test_roster_and_shared_transform(self):
  source=Path(__file__).resolve().parents[1]/'art/moods'
  frames=json.loads((source/'conversion-manifest.json').read_text())
  self.assertEqual(len(frames),300)
  groups={}
  for f in frames:groups.setdefault((f['species'],f['stage']),[]).append(f)
  self.assertEqual(len(groups),60)
  for key,row in groups.items():
   with self.subTest(monster=key):
    self.assertEqual({f['mood'] for f in row},{'happy','not-happy','sad','angry','sleeping'})
    self.assertEqual(len({f['sha256'] for f in row}),5)
    self.assertEqual(len({f['scale'] for f in row}),1)
    self.assertTrue(all(f['canvas']==[96,96] and f['baseline']==92 and (source/f['source']).is_file() for f in row))
  # Encoded mood art must leave room for the existing art and application
  # in a 7 MiB OTA slot; a real device link still validates final app size.
  self.assertLess(sum(f['encoded_bytes'] for f in frames),4500000)
if __name__=='__main__':unittest.main()
