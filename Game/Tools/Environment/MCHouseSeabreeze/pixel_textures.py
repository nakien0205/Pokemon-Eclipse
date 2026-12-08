"""Paint small original, deterministic pixel textures; no reference pixels are copied."""

from pathlib import Path
import random
from PIL import Image, ImageDraw


PALETTES = {
    'plaster': ['#e5d9b9','#e9ddbd','#dfd2b1','#e2d6b6','#eee3c8'],
    'roof': ['#b65f43','#bf6c49','#c87a52','#d38a5d','#a9533b','#e1a06e'],
    'roof_cap': ['#aa533e','#b86145','#cd7c51','#d68b5e'],
    'timber': ['#694f3a','#73583f','#806448','#5f4837','#8b7050'],
    'planks': ['#98764f','#a68459','#b59264','#8b6a49','#c19d6e'],
    'stone': ['#858a82','#96998b','#a5a694','#737d77','#b3b3a0'],
    'sandstone': ['#b8ad8d','#c9bc9a','#d5c8a9','#aa9f83'],
    'ivory': ['#e7ddbd','#f0e7cb','#d6caab','#e0d4b6'],
    'teal': ['#4d8380','#568e89','#659993','#3e716f','#72a29a'],
    'teal_dark': ['#315e5b','#3b6b66','#497c74','#284f4d'],
    'glass': ['#517f94','#6899a8','#85b3bb','#a9cdca','#bcd7d1'],
    'brass': ['#bf9148','#d4ac60','#e1c17a','#a87b3c'],
}


def paint_texture(name, path):
    rng = random.Random(20261023 + list(PALETTES).index(name))
    palette = PALETTES[name]
    image = Image.new('RGB',(128,128),palette[0])
    draw = ImageDraw.Draw(image)
    if name in ('roof','roof_cap'):
        for row,y in enumerate(range(0,128,32)):
            offset = 16 if row%2 else 0
            for x in range(-offset,128,32):
                draw.rectangle((x,y,x+31,y+31), fill=rng.choice(palette[:4]))
                draw.rectangle((x+2,y+2,x+28,y+4),fill=palette[-1])
                draw.rectangle((x+3,y+5,x+5,y+25),fill=palette[2])
                draw.rectangle((x+30,y,x+31,y+31),fill=palette[0])
                draw.rectangle((x,y+28,x+31,y+31),fill=palette[0])
                draw.rectangle((x+7,y+11,x+14,y+13),fill=palette[1])
                draw.rectangle((x+19,y+20,x+25,y+22),fill=palette[2])
    elif name == 'stone':
        for row,y in enumerate(range(0,128,32)):
            offset=32 if row%2 else 0
            for x in range(-offset,128,64):
                draw.rectangle((x,y,x+63,y+31),fill=rng.choice(palette[:3]))
                draw.rectangle((x,y,x+63,y+2),fill=palette[4])
                draw.rectangle((x,y+29,x+63,y+31),fill=palette[3])
                draw.rectangle((x,y,x+2,y+31),fill=palette[3])
                for _ in range(4):
                    px,py=x+rng.randrange(8,54),y+rng.randrange(6,24)
                    draw.rectangle((px,py,px+5,py+2),fill=rng.choice(palette))
    elif name in ('planks','timber','teal','teal_dark'):
        for y in range(0,128,16):
            draw.rectangle((0,y,127,y+15),fill=rng.choice(palette[:3]))
            draw.line((0,y,127,y),fill=palette[-1],width=1)
            draw.line((0,y+15,127,y+15),fill=palette[3],width=1)
            for _ in range(6):
                x,yy=rng.randrange(128),y+rng.randrange(3,12)
                draw.rectangle((x,yy,min(x+rng.randrange(4,15),127),yy+1),fill=rng.choice(palette[:3]))
            # Offset joints avoid one uninterrupted grid across the house.
            joint=(y//16*37+19)%128
            draw.line((joint,y,joint,y+15),fill=palette[3],width=1)
    elif name == 'glass':
        draw.rectangle((2,2,125,125),fill=palette[1])
        draw.rectangle((2,2,125,10),fill=palette[0])
        for index in range(-10,128,32):
            draw.polygon([(index,127),(index+14,127),(index+86,0),(index+72,0)],fill=palette[2])
        for x,y,w,h in [(12,13,17,7),(64,26,21,9),(91,68,19,6),(25,97,13,5)]:
            draw.rectangle((x,y,x+w,y+h),fill=palette[3])
        draw.rectangle((4,116,123,124),fill=palette[0])
    else:
        for _ in range(105):
            x,y=rng.randrange(64)*2,rng.randrange(64)*2
            w,h=rng.choice([(2,2),(4,2),(6,3),(3,5)])
            draw.rectangle((x,y,x+w-1,y+h-1),fill=rng.choice(palette))
    image.save(path)


def write_textures(directory):
    directory = Path(directory)
    directory.mkdir(parents=True,exist_ok=True)
    for name in PALETTES:
        paint_texture(name,directory/('T_Seabreeze_'+name+'.png'))
    return len(PALETTES)


if __name__ == '__main__':
    import sys
    print('Original pixel textures created:',write_textures(sys.argv[1]))
