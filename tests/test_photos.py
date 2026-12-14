from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from PIL import Image
from photos import slide


class AlbumTest(unittest.TestCase):
    def test_rotation(self):
        with TemporaryDirectory() as tmp:
            folder = Path(tmp)
            self.assertIsNone(slide(folder, 0))
            (folder/"a.jpg").write_bytes(b"partial upload")
            Image.new("RGB", (80, 180), "red").save(folder/"b.PNG")
            Image.new("RGB", (200, 80), "blue").save(folder/"c.jpeg")
            (folder/"z.png").symlink_to(folder/"b.PNG")
            index, pixels = slide(folder, 0)
            self.assertEqual(len(pixels), 640*360*3)
            self.assertEqual(pixels[:3], bytes([255, 0, 0]))
            index, pixels = slide(folder, index)
            self.assertGreater(pixels[2], 250)
            self.assertEqual(index, 0)
            (folder/"b.PNG").unlink()
            (folder/"c.jpeg").unlink()
            self.assertIsNone(slide(folder, 10))


if __name__ == "__main__":
    unittest.main()
