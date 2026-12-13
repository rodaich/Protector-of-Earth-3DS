"""Return success if the lower option of the observed QA prompt is yellow."""
import sys
from PIL import Image
im=Image.open(sys.argv[1]).convert("RGB").crop((440,199,840,439))
def yellow(top,bottom):
    return sum(r>150 and g>150 and b<100 and abs(r-g)<100 for r,g,b in im.crop((182,top,220,bottom)).getdata())
yes,no=yellow(144,164),yellow(164,185)
sys.exit(0 if no>5 and no>yes*2 else 1)
