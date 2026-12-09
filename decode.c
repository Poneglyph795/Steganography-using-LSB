#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "decode.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *extension;
    if (argv == NULL || decInfo == NULL || argv[2] == NULL)   // argv[0] = "./decode",argv[1] = "-d",argv[2] = "stego.bmp",argv[3] = "output.txt"
    {
        return e_failure;
    }
    extension = strrchr(argv[2], '.');  // find last "." in the file name
    if (extension == NULL || strcmp(extension, ".bmp") != 0)
    {
        printf("ERROR: Stego image must have a .bmp extension\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];   // arg[2] which is stego image name 
    decInfo->output_fname = argv[3]; // arg[3] which is output file name 
    decInfo->fptr_stego_image = NULL; 
    decInfo->fptr_output = NULL; 
    decInfo->extn_secret_file[0] = '\0';
    decInfo->size_secret_file = 0;
    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    if (decInfo == NULL||decInfo->stego_image_fname == NULL)
    {
        return e_failure;
    }

    decInfo->fptr_stego_image =fopen(decInfo->stego_image_fname, "rb"); // Opening the stegno file in read binary mode
    if (decInfo->fptr_stego_image == NULL)
    {
        printf("Unable to open stego image");
        return e_failure;
    }

    return e_success;
}

Status decode_byte_from_lsb(unsigned char *data, const unsigned char *image_buffer)
{
    unsigned int bit;
    unsigned char value = 0;

    if (data == NULL||image_buffer == NULL)
    {
        return e_failure;
    }

    for (bit = 0; bit < 8; bit++)   // For each of the byte we are decoding, first byte will be stored in the 0th position of the image buffe
    {
        value = (unsigned char)((value << 1) | (image_buffer[bit] & 1U));   // shifting the value to the left by 1 and taking the last bit of the image buffer 
    }

    *data = value; // store value in data 
    return e_success;
}

Status decode_size_from_lsb(unsigned int *size, const unsigned char *image_buffer)
{
    unsigned int bit;
    unsigned int value = 0;

    if (size == NULL || image_buffer == NULL)
    {
        return e_failure;
    }

    for (bit = 0;bit < 32;bit++) // The size of the secret file is stored in the first 32 bytes of the image buffer
    {
        value = (value << 1)|(image_buffer[bit] & 1U); // shifting the value to the left by 1 and taking the last bit of the image buffer 
    }

    *size = value;  // store value in size 
    return e_success;
}

Status decode_data_from_image(unsigned char *data, size_t size, FILE *fptr_stego_image)
{
    unsigned char image_buffer[8];
    size_t index;

    if ((data == NULL&&size != 0) || fptr_stego_image == NULL)
    {
        return e_failure;
    }

    for (index = 0;index < size;index++) // Reading and decoding the data from the image 
    {
        if (fread(image_buffer, 1, sizeof(image_buffer), fptr_stego_image) != sizeof(image_buffer) ||
            decode_byte_from_lsb(&data[index], image_buffer) != e_success) // Reading the data from the image and decoding it
        {
            return e_failure;
        }
    }

    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo)
{
    unsigned char magic_string[sizeof(MAGIC_STRING)];

    if (decInfo == NULL || decInfo->fptr_stego_image == NULL ||
        decode_data_from_image(magic_string, strlen(MAGIC_STRING), decInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }

    if (memcmp(magic_string, MAGIC_STRING, strlen(MAGIC_STRING)) != 0)
    {
        printf("ERROR: Stego image does not contain the expected magic string\n");
        return e_failure;
    }

    return e_success;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo, unsigned int *extension_size)
{
    unsigned char image_buffer[32]; // Reading the size of the secret file from the image buffer

    if (decInfo == NULL || decInfo->fptr_stego_image == NULL || extension_size == NULL ||
        fread(image_buffer, 1, sizeof(image_buffer), decInfo->fptr_stego_image) != sizeof(image_buffer) ||
        decode_size_from_lsb(extension_size, image_buffer) != e_success ||
        *extension_size == 0 || *extension_size >= MAX_FILE_SUFFIX)
    {
        printf("ERROR: Invalid or unreadable secret file extension size\n");
        return e_failure;
    }

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo, unsigned int extension_size)
{
    if (decInfo == NULL || decInfo->fptr_stego_image == NULL || extension_size == 0 || extension_size >= MAX_FILE_SUFFIX ||
        decode_data_from_image((unsigned char *)decInfo->extn_secret_file,extension_size, decInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }

    if (decInfo->extn_secret_file[0] != '.' || memchr(decInfo->extn_secret_file, '\0', extension_size) != NULL)
    {
        printf("ERROR: Invalid secret file extension in stego image\n");
        return e_failure;
    }

    decInfo->extn_secret_file[extension_size] = '\0';
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    unsigned char image_buffer[32];
    unsigned int decoded_size;
    long current_position;
    long image_end;

    if (decInfo == NULL || decInfo->fptr_stego_image == NULL ||
        fread(image_buffer, 1, sizeof(image_buffer), decInfo->fptr_stego_image) != sizeof(image_buffer) ||
        decode_size_from_lsb(&decoded_size, image_buffer) != e_success ||
        decoded_size > (unsigned long)LONG_MAX)    // for if decoded size is greater than the maximum size of the file
    {
        printf("ERROR: Invalid or unreadable secret file size\n");
        return e_failure;
    }

    current_position = ftell(decInfo->fptr_stego_image);  // store the current position for the file
    if (current_position < 0 || fseek(decInfo->fptr_stego_image, 0, SEEK_END) != 0)
    {
        return e_failure;
    }

    image_end = ftell(decInfo->fptr_stego_image);
    if (image_end < current_position ||
        (unsigned long)decoded_size > (unsigned long)(image_end - current_position) / 8UL ||
        fseek(decInfo->fptr_stego_image, current_position, SEEK_SET) != 0)   // if image end is less then current position then return failure
    {
        printf("ERROR: Secret file size exceeds the data available in the stego image\n");
        return e_failure;
    }

    decInfo->size_secret_file = (long)decoded_size; // store the decoded size in the size_secret_file of the decodeInfo object
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char default_output_name[sizeof("decoded") + MAX_FILE_SUFFIX];
    long index;

    if (decInfo == NULL || decInfo->fptr_stego_image == NULL)
    {
        return e_failure;
    }

    if (decInfo->output_fname == NULL)
    {
        if (snprintf(default_output_name, sizeof(default_output_name), "decoded%s",
            decInfo->extn_secret_file) >= (int)sizeof(default_output_name))
        {
            return e_failure;
        }
        decInfo->output_fname = default_output_name;
    }

    if (strcmp(decInfo->output_fname, decInfo->stego_image_fname) == 0)
    {
        printf("ERROR: Output file must not overwrite the stego image\n");
        return e_failure;
    }

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_output == NULL)
    {
        perror("Unable to create decoded output file");
        return e_failure;
    }

    for (index = 0; index < decInfo->size_secret_file; index++)
    {
        unsigned char decoded_byte;

        if (decode_data_from_image(&decoded_byte, 1, decInfo->fptr_stego_image) != e_success ||
            fwrite(&decoded_byte, 1, 1, decInfo->fptr_output) != 1)
        {
            printf("ERROR: Failed while writing decoded data\n");
            return e_failure;
        }
        printf("%c", decoded_byte);
    }
    printf("\n");
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    unsigned int extension_size;
    Status status = e_failure;

    if (decInfo == NULL)
    {
        return e_failure;
    }

    if (open_decode_files(decInfo) != e_success)
    {
        return e_failure;
    }

    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        printf("ERROR: Unable to seek past BMP header\n");
    }
    else if (decode_magic_string(decInfo) != e_success)
    {
        printf("ERROR: Magic string decoding failed\n");
    }
    else if (decode_secret_file_extn_size(decInfo, &extension_size) != e_success)
    {
        printf("ERROR: Extension size decoding failed\n");
    }
    else if (decode_secret_file_extn(decInfo, extension_size) != e_success)
    {
        printf("ERROR: Extension decoding failed\n");
    }
    else if (decode_secret_file_size(decInfo) != e_success)
    {
        printf("ERROR: Secret file size decoding failed\n");
    }
    else if (decode_secret_file_data(decInfo) != e_success)
    {
        printf("ERROR: Secret file data decoding failed\n");
    }
    else
    {
        status = e_success;
    }

    if (decInfo->fptr_output != NULL)
    {
        if (fclose(decInfo->fptr_output) != 0)
        {
            printf("ERROR: Failed to close output file\n");
            status = e_failure;
        }

        decInfo->fptr_output = NULL;
    }

    if (decInfo->fptr_stego_image != NULL)
    {
        if (fclose(decInfo->fptr_stego_image) != 0)
        {
            printf("ERROR: Failed to close stego image\n");
            status = e_failure;
        }

        decInfo->fptr_stego_image = NULL;
    }

    return status;
}
