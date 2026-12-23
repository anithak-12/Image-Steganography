#ifndef ENCODE_H
#define ENCODE_H

#include <stdio.h>        
#include "types.h"


#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 8  

typedef struct _EncodeInfo
{
    char *src_image_fname;
    FILE *fptr_src_image;
    char *secret_fname;
    FILE *fptr_secret;
    char extn_secret_file[MAX_FILE_SUFFIX];
    long size_secret_file;
    char *stego_image_fname;
    FILE *fptr_stego_image;
} EncodeInfo;



OperationType check_operation_type(char *argv[]);

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo);

Status do_encoding(EncodeInfo *encInfo);

Status open_files(EncodeInfo *encInfo);

Status check_capacity(EncodeInfo *encInfo);

uint get_image_size_for_bmp(FILE *fptr_image);

uint get_file_size(FILE *fptr);

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image);

Status encode_string_to_image(char *str, int size, EncodeInfo *encInfo); 

Status encode_magic_string(char *magic_string, EncodeInfo *encInfo);

Status encode_size_extn(EncodeInfo *encInfo);

void encode_int_to_image(int size, char *arr);

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo);

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo);

Status encode_secret_file_data(EncodeInfo *encInfo);

void encode_byte_to_lsb(char data, char *arr);   

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest);

#endif