# Python script to display all pixels RGB values
# from an image and output them a row at a time
#
# Import the PIL library - pip3 install Pillow
import numpy as np
from PIL import Image


def image_resize(name):
    # Open our image
    im = Image.open(name)
    pixel_map = im.load()

    # Convert our image to RGB
    rgb_im = im.convert("RGB")

    # Use the .size object to retrieve a tuple contain (width,height) of the image
    # and assign them to width and height variables
    width = rgb_im.size[0]
    height = rgb_im.size[1]

    test_image = np.zeros((height, width, 3), dtype=np.uint8)

    r = 0
    g = 0
    b = 0

    # create an empty output row
    c_array = f"// Bitmap of file: {name} Dimension : {width}x{height} \n\n#include <stdint.h>\n\nconst uint8_t gray[][{width}] = "
    c_array += "{"

    # loop through each pixel in each row outputting RGB value as we go...
    # all the plus and minus ones are to deal with the .getpixel class being
    # zero indexed and we want the output to start at pixel 1,1 not 0,0!
    for i in range(height):
        c_array += "\n    {"
        for j in range(width):
            # getting the RGB pixel value.
            r, g, b = im.getpixel((j, i))

            # Apply formula of grayscale:
            grayscale = 0.299 * r + 0.587 * g + 0.114 * b
            # grayscale = (r + g + b) / 3

            # setting the pixel value.
            pixel_map[j, i] = (int(grayscale), int(grayscale), int(grayscale))

            c_array += f"{int(grayscale)}"

            if j == width - 1:
                c_array += "}"

            if not ((i == height - 1) and (j == width - 1)):
                c_array += ", "

            test_image[i, j] = [int(grayscale), int(grayscale), int(grayscale)]

    c_array += "\n};"

    # Standard RGB to grayscale
    im.save(f"{name}.bmp")

    # test_img = smp.toimage(test_image)
    test_img = Image.fromarray(test_image)
    # test_img.show()

    # output for proof!
    print("Width = " + str(width) + " pixels")
    print("Height = " + str(height) + " pixels")
    print(len(c_array))

    with open("image.h", "w") as f:
        f.write(c_array)
        f.close()


if __name__ == "__main__":
    name = input("Enter full name of the image file: ")
    image_resize(name)
    print("[INFO] Done")
