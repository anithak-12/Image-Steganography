#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *dot;
    if(argv[2] == NULL || (dot = strrchr(argv[2], '.')) == NULL || strcmp(dot, ".bmp") != 0){
        printf("Error: stego image must be a .bmp file\n");
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2];

    if(argv[3] != NULL){
      if(strlen(argv[3]) >= MAX_NAME)
        {
            printf("Error: output name is too long\n");
            return e_failure;
        }
        strcpy(decInfo->output_base, argv[3]);
    }
    else{
        strcpy(decInfo->output_base, "decoded");
    }

    decInfo->fptr_output = NULL;
    return e_success;
}

Status open_stego_file(DecodeInfo *decInfo){
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    return e_success;
}

Status skip_bmp_header(FILE *fptr_stego_image){
    if(fseek(fptr_stego_image, 54, SEEK_SET) != 0)
        return e_failure;
    return e_success;
}

char decode_byte_from_lsb(char *arr){
    unsigned char ch = 0;
    for(int i = 0; i < 8; i++)
    {
        ch = ch | ((arr[i] & 1) << i);
    }
    return (char)ch;
}

int decode_int_from_lsb(char *arr){
    unsigned int num = 0;
    for(int i = 0; i < 32; i++)
    {
        num = num | ((unsigned int)(arr[i] & 1) << i);
    }
    return (int)num;
}

Status decode_image_to_data(char *data, int size, FILE *fptr_stego_image){
    char arr[8];
    for(int i = 0; i < size; i++){
        if(fread(arr, 8, 1, fptr_stego_image) != 1)
            return e_failure;
        data[i] = decode_byte_from_lsb(arr);
    }
    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo){
    int len = strlen(magic_string);
    char buf[len + 1];
    if(decode_image_to_data(buf, len, decInfo->fptr_stego_image) == e_failure)
        return e_failure;
    buf[len] = '\0';

    if(strcmp(buf, magic_string) == 0)
        return e_success;
    return e_failure;
}

Status decode_size_extn(DecodeInfo *decInfo){
    char arr[32];
    if(fread(arr, 32, 1, decInfo->fptr_stego_image) != 1)
        return e_failure;
    decInfo->size_extn = decode_int_from_lsb(arr);
    if(decInfo->size_extn <= 0 || decInfo->size_extn >= MAX_FILE_SUFFIX){
        printf("Error: invalid extension size in image\n");
        return e_failure;
    }
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo){
    if(decode_image_to_data(decInfo->extn_output_file, decInfo->size_extn, decInfo->fptr_stego_image) == e_failure)
        return e_failure;
    decInfo->extn_output_file[decInfo->size_extn] = '\0';
    if(strchr(decInfo->extn_output_file, '/') || strchr(decInfo->extn_output_file, '\\')){
        printf("Error: invalid extension in image\n");
        return e_failure;
    }
    snprintf(decInfo->output_fname, sizeof decInfo->output_fname, "%s%s", decInfo->output_base, decInfo->extn_output_file);

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if(decInfo->fptr_output == NULL){
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_fname);
        return e_failure;
    }
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo){
    char arr[32];
    if(fread(arr, 32, 1, decInfo->fptr_stego_image) != 1)
        return e_failure;
    decInfo->size_output_file = decode_int_from_lsb(arr);
    long here = ftell(decInfo->fptr_stego_image);
    fseek(decInfo->fptr_stego_image, 0, SEEK_END);
    long end = ftell(decInfo->fptr_stego_image);
    fseek(decInfo->fptr_stego_image, here, SEEK_SET);

    if(decInfo->size_output_file < 0 || decInfo->size_output_file > (end - here) / 8)
    {
        printf("Error: invalid secret file size in image\n");
        return e_failure;
    }
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo){
    char *str = malloc(decInfo->size_output_file + 1);
    if(str == NULL)
        return e_failure;

    if(decode_image_to_data(str, decInfo->size_output_file, decInfo->fptr_stego_image) == e_failure){
        free(str);
        return e_failure;
    }

    size_t n = fwrite(str, 1, decInfo->size_output_file, decInfo->fptr_output);
    free(str);
    if(n != (size_t)decInfo->size_output_file)
        return e_failure;
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo){
    if(open_stego_file(decInfo) == e_failure)
    {
        printf("Open files is a failure\n");
        return e_failure;
    }
    printf("Open files is completed\n");

    if(skip_bmp_header(decInfo->fptr_stego_image) == e_failure){
        printf("Unable to read the image header\n");
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }

    if(decode_magic_string(MAGIC_STRING, decInfo) == e_failure){
        printf("Error: this image does not contain a hidden message\n");
        fclose(decInfo->fptr_stego_image);
        return e_failure;
    }
    printf("Magic string found\n");

    if(decode_size_extn(decInfo) == e_failure || decode_secret_file_extn(decInfo) == e_failure ||decode_secret_file_size(decInfo) == e_failure || decode_secret_file_data(decInfo) == e_failure)
    {
        printf("Error while decoding\n");
        fclose(decInfo->fptr_stego_image);
        if(decInfo->fptr_output)
        {
            fclose(decInfo->fptr_output);
            remove(decInfo->output_fname);     
        }
        return e_failure;
    }

    printf("Secret data saved to %s\n", decInfo->output_fname);
    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);
    return e_success;
}