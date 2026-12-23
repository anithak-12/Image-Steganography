#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

#ifndef MAX_FILE_SUFFIX
#define MAX_FILE_SUFFIX 8         
#endif
#define MAX_NAME 100

typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char output_base[MAX_NAME];                      
    char output_fname[MAX_NAME + MAX_FILE_SUFFIX];   
    FILE *fptr_output;
    char extn_output_file[MAX_FILE_SUFFIX];
    int  size_extn;
    long size_output_file;

} DecodeInfo;

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

Status do_decoding(DecodeInfo *decInfo);

Status open_stego_file(DecodeInfo *decInfo);

Status skip_bmp_header(FILE *fptr_stego_image);

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

Status decode_size_extn(DecodeInfo *decInfo);

Status decode_secret_file_extn(DecodeInfo *decInfo);

Status decode_secret_file_size(DecodeInfo *decInfo);

Status decode_secret_file_data(DecodeInfo *decInfo);

Status decode_image_to_data(char *data, int size, FILE *fptr_stego_image);

char decode_byte_from_lsb(char *arr);

int decode_int_from_lsb(char *arr);

#endif