#include <stdio.h>
#include <string.h>        
#include <stdlib.h>        
#include "encode.h"
#include "types.h"
#include "common.h"        

uint get_image_size_for_bmp(FILE *fptr_image){
    uint width, height;
    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    return width * height * 3;
}

uint get_file_size(FILE *fptr){
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
    rewind(fptr);
    return size;
}

Status open_files(EncodeInfo *encInfo){
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");   
    if (encInfo->fptr_src_image == NULL){
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
    	return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");         
    if (encInfo->fptr_secret == NULL){
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
    	fclose(encInfo->fptr_src_image);                              
    	return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb"); 
    if (encInfo->fptr_stego_image == NULL){
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
    	fclose(encInfo->fptr_src_image);                              
    	fclose(encInfo->fptr_secret);
    	return e_failure;
    }
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo){
    int size_src_image = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    int size_secret_file = encInfo->size_secret_file;
    int data_size = strlen(MAGIC_STRING) + sizeof(int) + strlen(encInfo->extn_secret_file) + sizeof(int) + size_secret_file;

    if(data_size*8 < size_src_image){
        return e_success;
    }
    else{
        return e_failure;
    }
}


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *dot;
    if(argv[2] == NULL || (dot = strrchr(argv[2], '.')) == NULL || strcmp(dot, ".bmp") != 0)
    {
        printf("Error: source image must be a .bmp file\n");
        return e_failure;
    }
    encInfo->src_image_fname = argv[2];
    if(argv[3] == NULL || (dot = strrchr(argv[3], '.')) == NULL){
        printf("Error: secret file must have an extension\n");
        return e_failure;
    }
    if(strlen(dot) >= MAX_FILE_SUFFIX){
        printf("Error: secret file extension is too long\n");
        return e_failure;
    }
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file, dot);         

    if(argv[4] != NULL){
        if((dot = strrchr(argv[4], '.')) != NULL && strcmp(dot, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            printf("Error: stego image must be a .bmp file\n");
            return e_failure;
        }
    }
    else{
        encInfo->stego_image_fname = "stego.bmp";
    }
    return e_success;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image){
    rewind(fptr_src_image);
    char arr[54];
    if(fread(arr, 54, 1, fptr_src_image) != 1)
        return e_failure;
    if(fwrite(arr, 54, 1, fptr_dest_image) != 1)
        return e_failure;
    return e_success;
}

Status encode_magic_string(char *magic_string, EncodeInfo *encInfo)
{
    return encode_string_to_image(magic_string, strlen(magic_string), encInfo);
}

Status encode_size_extn(EncodeInfo *encInfo)
{
    char arr[32];
    if(fread(arr, 32, 1, encInfo->fptr_src_image) != 1)
        return e_failure;
    encode_int_to_image(strlen(encInfo->extn_secret_file), arr);
    if(fwrite(arr, 32, 1, encInfo->fptr_stego_image) != 1)
        return e_failure;
    return e_success;                               
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    return encode_string_to_image((char *)file_extn, strlen(file_extn), encInfo);
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char arr[32];
    if(fread(arr, 32, 1, encInfo->fptr_src_image) != 1)
        return e_failure;
    encode_int_to_image(file_size, arr);             
    if(fwrite(arr, 32, 1, encInfo->fptr_stego_image) != 1)
        return e_failure;
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo){
    char *str = malloc(encInfo->size_secret_file + 1);  
    if(str == NULL)
        return e_failure;
    rewind(encInfo->fptr_secret);
    if(fread(str, encInfo->size_secret_file, 1, encInfo->fptr_secret) != 1){
        free(str);
        return e_failure;
    }
    Status ret = encode_string_to_image(str, encInfo->size_secret_file, encInfo);
    free(str);
    return ret;
}
static void close_files(EncodeInfo *encInfo)
{
    if(encInfo->fptr_src_image)    fclose(encInfo->fptr_src_image);
    if(encInfo->fptr_secret)       fclose(encInfo->fptr_secret);
    if(encInfo->fptr_stego_image)  fclose(encInfo->fptr_stego_image);
}

Status do_encoding(EncodeInfo *encInfo){
    if(open_files(encInfo) == e_success){
        printf("Open files is completed\n");          
    }
    else{
        printf("Open files is a failure\n");
        return e_failure;
    }

    if(check_capacity(encInfo) == e_success){
        printf("Success\n");
    }
    else{
        printf("Error: image is too small to hold the secret file\n");
        close_files(encInfo);
        remove(encInfo->stego_image_fname);        // FIX: don't leave an empty stego file behind
        return e_failure;
    }
    if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure || encode_magic_string(MAGIC_STRING, encInfo) == e_failure || encode_size_extn(encInfo) == e_failure ||
       encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure || encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure || encode_secret_file_data(encInfo) == e_failure ||
       copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("Error while encoding\n");
        close_files(encInfo);
        remove(encInfo->stego_image_fname);      
        return e_failure;
    }
    close_files(encInfo);
    return e_success;
}

Status encode_string_to_image(char *str, int size, EncodeInfo *encInfo){
    char arr[8];
    for(int i = 0; i < size ; i++){
        if(fread(arr, 8, 1, encInfo->fptr_src_image) != 1)
            return e_failure;
        encode_byte_to_lsb(str[i], arr);
        if(fwrite(arr, 8, 1, encInfo->fptr_stego_image) != 1)
            return e_failure;
    }
    return e_success;
}

void encode_byte_to_lsb(char ch, char *arr){
    for(int i = 0; i < 8; i++){
        char get = (ch >> i) & 1;
        arr[i] = (arr[i] & (~1)) | get;
    }
}

void encode_int_to_image(int size, char *arr){
    for(int i = 0; i < 32; i++){
        char get = (size >> i) & 1;                  
        arr[i] = (arr[i] & (~1)) | get;
    }
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest){
    char buf[4096];
    size_t n;
    while((n = fread(buf, 1, sizeof buf, fptr_src)) > 0){
        if(fwrite(buf, 1, n, fptr_dest) != n)
            return e_failure;
    }
    return e_success;
}