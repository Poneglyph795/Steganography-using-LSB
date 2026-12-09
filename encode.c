#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "types.h"
#include"common.h"

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{ 
    char extension[]=".bmp";
    char extension1[]=".txt";
    char *copy=strstr(argv[2],extension);
    char *copy1=strstr(argv[3],extension1);
    if(copy!=NULL && strcmp(copy,extension)==0)
    {
          printf("It's .Bmp file copied to src_image_fnaem\n");
          encInfo->src_image_fname = argv[2];
          if(copy1!=NULL && strcmp(copy1,extension1)==0)
          {
            printf("It's .text file copied to src_image_fnaem\n");
            encInfo-> secret_fname = argv[3];
            return e_success;
          }
           else
          {
            printf("Secret File is not a text %s\n",argv[3]);
            return e_failure;
          }    
    }
    else
    {
        printf("File is not a bmp %s\n",argv[2]);
        return e_failure;
    }

}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)   // Read remaining bytes
    {
        fwrite(&ch, 1, 1, fptr_dest);       // Write to destination
    }

    if(ftell(fptr_src) == ftell(fptr_dest))  // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}
uint get_file_size(FILE *fptr)
{
     fseek(fptr, 0, SEEK_END);
     return ftell(fptr);
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }
    // No failure return e_success
    return e_success;
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    // step 1 -> rewind source file pointer
    rewind(fptr_src_image);
    // declare one character buffer of size 54
    char header[54];
    // step 2 -> read 54 bytes from source file
    if (fread(header, 1, 54, fptr_src_image) != 54)
    {
        // Return failure if 54 bytes couldn't be read (e.g., file too small)
        return e_failure; 
    }
    // step 3 -> write 54 bytes to dest file
    if (fwrite(header, 1, 54, fptr_dest_image) != 54)
    {
        // Return failure if 54 bytes couldn't be written successfully
        return e_failure;
    }
    // return e_success
    return e_success;
}
Status check_capacity(EncodeInfo *encInfo)
{
    const char *extension = strrchr(encInfo->secret_fname, '.');
    long required_capacity;

    if (extension == NULL)
    {
        printf("Secret file needs an extension\n");
        return e_failure;
    }

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    required_capacity = strlen(MAGIC_STRING) * 8 + 32 + strlen(extension) * 8 + 32 + encInfo->size_secret_file * 8;

    if (encInfo->image_capacity >= required_capacity)
    {
        return e_success;
    }
    else
    {
        printf("Secret file is too large for this image\n");
        return e_failure;
    }
}


Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // char buffer[8];
    char buffer[8];
    //step 1 -> read 8 bytes from source file
     for(int i =0;i <strlen(magic_string);i++)
    {
    //step 2 -> call encode_byte_to_lsb(magic_string[i], buffer)
         if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
         {
             return e_failure;
         }
    //step 3 -> write the buffer into dest file
        encode_byte_to_lsb(magic_string[i],buffer);
    // repeat this for strlen(magic_string) times from step 1
         if (fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
         {
             return e_failure;
         }
    }
    return e_success;
}
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // Repeat for 8 bits 
    // Extract LSB from data
    // Clear LSB of image byte
    // Put data bit into image LSB
    // Shift data right
   int i;
   //usigned char value = (unsigned char)data;
   for( i =0 ; i < 8 ; i++)
   {
            image_buffer[i] = (image_buffer[i] & 0xFE) | (((unsigned char)data >> (7 - i)) & 1);
   }
     return e_success;
}
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    unsigned int value = (unsigned int)size;
    for (int i = 0; i < 32; i++)
    {
        imageBuffer[i] = (imageBuffer[i] & 0xFE) | ((value >> (31 - i)) & 1U);
    }
    return e_success;
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    int i ;
    char buffer[8];
    //step 1 -> read 8 bytes from source file
     for (i = 0; file_extn[i] != '\0'; i++)
    {
        if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        encode_byte_to_lsb(file_extn[i], buffer);

        if (fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success; 
}
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    // char buffer[32];
    char str[32];
    //step 1 -> read 32 bytes from source file
    if (fread(str, 1, 32, encInfo->fptr_src_image) != 32)
   {
     return e_failure;
   }
    //step 2 -> call encode_size_to_lsb(file_size, buffer)
     if (encode_size_to_lsb(file_size, str) != e_success)
     {
        return e_failure;
     }
    //step 3 -> write the buffer into dest file
    if (fwrite(str, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }
    return e_success;
} 
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];

    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
        return e_failure;

    if (encode_size_to_lsb(size, buffer) != e_success)
        return e_failure;

    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
        return e_failure;

    return e_success;
}
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    long i;

    rewind(encInfo->fptr_secret);

    for (i = 0; i < encInfo->size_secret_file; i++)
    {
        if (fread(encInfo->secret_data, 1, 1, encInfo->fptr_secret) != 1)
        {
            return e_failure;
        }

        if (fread(encInfo->image_data, 1, 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        if (encode_byte_to_lsb(encInfo->secret_data[0], encInfo->image_data) != e_success)
        {
            return e_failure;
        }

        if (fwrite(encInfo->image_data, 1, 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}
Status do_encoding(EncodeInfo *encInfo)
{
    const char *extension;
    if (open_files(encInfo) != e_success)
    {
        return e_failure;
    }
    if (check_capacity(encInfo) != e_success)
    {
        return e_failure;
    }

    extension=strrchr(encInfo->secret_fname, '.');

    if (extension == NULL || strlen(extension) >= MAX_FILE_SUFFIX)
    {
        return e_failure;
    }

    strcpy(encInfo->extn_secret_file, extension);

    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }

    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    {
        return e_failure;
    }

    if (encode_secret_file_extn_size((int)strlen(encInfo->extn_secret_file), encInfo) != e_success)
    {
        return e_failure;
    }

    if (encode_secret_file_extn( encInfo->extn_secret_file, encInfo) != e_success)
    {
        return e_failure;
    }

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) != e_success)
    {
        return e_failure;
    }

    if (encode_secret_file_data(encInfo) != e_success)
    {
        return e_failure;
    }

    if (copy_remaining_img_data(encInfo->fptr_src_image,  encInfo->fptr_stego_image) != e_success)
    {
        return e_failure;
    }
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);
    return e_success;
}

