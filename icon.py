from PIL import Image, ImageDraw, ImageFont
import math

size = 512
img = Image.new('RGBA', (size, size), (0, 0, 0, 0))
draw = ImageDraw.Draw(img)

# Красный круг фон
draw.ellipse([20, 20, 492, 492], fill='#e63946', outline='#c1121f', width=8)

# Белый руль
cx, cy = 256, 256
r_outer = 160
r_inner = 60
r_grip = 18

draw.ellipse([cx-r_outer, cy-r_outer, cx+r_outer, cy+r_outer], outline='white', width=22)
draw.ellipse([cx-r_inner, cy-r_inner, cx+r_inner, cy+r_inner], fill='white')

for angle in [90, 210, 330]:
    rad = math.radians(angle)
    x1 = cx + r_inner * math.cos(rad)
    y1 = cy + r_inner * math.sin(rad)
    x2 = cx + r_outer * math.cos(rad)
    y2 = cy + r_outer * math.sin(rad)
    draw.line([x1, y1, x2, y2], fill='white', width=22)

img.save('/Users/sashabakirov/pdd_trainer/icon.png')
print("готово")
