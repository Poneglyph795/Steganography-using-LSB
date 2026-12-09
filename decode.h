#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "encode.h"

typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char *output_fname;
    FILE *fptr_output;

    char extn_secret_file[MAX_FILE_SUFFIX];
    long size_secret_file;
} DecodeInfo;

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

Status do_decoding(DecodeInfo *decInfo);

Status open_decode_files(DecodeInfo *decInfo);

Status decode_magic_string(DecodeInfo *decInfo);

Status decode_secret_file_extn_size(DecodeInfo *decInfo, unsigned int *extension_size);

Status decode_secret_file_extn(DecodeInfo *decInfo, unsigned int extension_size);

Status decode_secret_file_size(DecodeInfo *decInfo);

Status decode_secret_file_data(DecodeInfo *decInfo);

Status decode_data_from_image(unsigned char *data, size_t size, FILE *fptr_stego_image);

Status decode_byte_from_lsb(unsigned char *data, const unsigned char *image_buffer);

Status decode_size_from_lsb(unsigned int *size, const unsigned char *image_buffer);


#endif
