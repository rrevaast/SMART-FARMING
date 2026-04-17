import os
import shutil
from pathlib import Path

brain_dir = Path(r"C:\Users\ASUS\.gemini\antigravity\brain\6b13288e-6056-44e7-9991-3ae3344ffb65")
images = list(brain_dir.glob("*.png"))
images.sort(key=lambda x: x.stat().st_mtime, reverse=True)

# Find the newest image that is NOT the screenshot sizes
for img in images:
    size = img.stat().st_size
    # Skip screenshot sizes (around 178KB and 302KB)
    if size not in (178045, 302281):
        src = str(img)
        print(f"Chosen image: {src} ({size} bytes)")
        dst = r"c:\Users\ASUS\.gemini\antigravity\scratch\smart_agriculture\static\images\logo.png"
        shutil.copy2(src, dst)
        print("Copied successfully.")
        break
