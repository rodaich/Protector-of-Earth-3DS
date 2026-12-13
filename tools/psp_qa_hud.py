"""Conservative test-only candidate detector; human confirmation required."""
import sys
from PIL import Image
im=Image.open(sys.argv[1]).convert("RGB").crop((440,199,840,439))
green=sum(g>115 and g>r*1.5 and g>b*1.3 for r,g,b in im.crop((5,4,66,48)).getdata())
red=sum(r>120 and r>g*1.6 and r>b*1.6 for r,g,b in im.crop((50,5,135,45)).getdata())
sys.exit(0 if 70<=green<=700 and red>=120 else 1)
