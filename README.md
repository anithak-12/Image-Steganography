# Image Steganography

Hide a secret file inside a BMP image using the Least Significant Bit (LSB) method, and recover it later. Written in C.

## Build
```
gcc main_1.c encode.c decode.c -o stego
```

## Hide a file
```
./stego -e input.bmp secret.txt stego.bmp
```

## Recover it
```
./stego -d stego.bmp output
```

Use a 24-bit BMP image. The recovered file keeps its original extension.
