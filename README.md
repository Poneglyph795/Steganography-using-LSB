# BMP Image Steganography

A C command-line tool that hides a text file inside a BMP image using the Least Significant Bit (LSB) technique and recovers the original file later.

## Files

- `beautiful.bmp` - source image
- `secret.txt` - text file to hide
- `stego_img.bmp` - image containing the hidden data
- `decoded.txt` - recovered secret file

## Build

```bash
gcc test_encode.c encode.c decode.c -o a.out
```

## Usage

Encode:

```bash
./a.out -e beautiful.bmp secret.txt stego_img.bmp
```

If the output BMP name is omitted, the tool creates `stego_img.bmp`.

Decode:

```bash
./a.out -d stego_img.bmp decoded.txt
```

The decoded secret is written to the output file and printed to the terminal.
