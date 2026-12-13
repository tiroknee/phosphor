"""Decode one private album entry for the display. No network or disk cache."""
from pathlib import Path
import sys
import warnings

from PIL import Image, ImageOps


def slide(folder, index):
    files = sorted(p for p in folder.iterdir()
                   if p.suffix.lower() in {".jpg", ".jpeg", ".png"}
                   and not p.name.startswith(".") and not p.is_symlink() and p.is_file())
    for offset in range(len(files)):
        pos = (index + offset) % len(files)
        try:
            with Image.open(files[pos], formats=("JPEG", "PNG")) as image:
                if image.width * image.height > 50000000:
                    continue
                image.draft("RGB", (1280, 720))
                image = ImageOps.exif_transpose(image)
                image = ImageOps.fit(image.convert("RGB"), (640, 360), method=Image.Resampling.LANCZOS)
                return (pos+1) % len(files), image.tobytes()
        except (OSError, ValueError, SyntaxError, Image.DecompressionBombError):
            continue
    return None


if __name__ == "__main__":
    warnings.simplefilter("ignore", UserWarning)
    try:
        item = slide(Path.home()/"Pictures"/"PHOSPHOR", int(sys.argv[1]))
        if not item:
            sys.exit(1)
        index, rgb = item
        sys.stdout.buffer.write(index.to_bytes(4, "big")+rgb)
    except Exception:
        sys.exit("Photo decoding failed. Check album access and image format.")
