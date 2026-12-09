/*
Description:Steganography using LSB

Input:./a.out -e beautiful.bmp secret.txt stego.bmp
Output:Selected encoding
      ******Encode operation has been selected*********
      It's .Bmp file copied to src_image_fnaem
      It's .text file copied to src_image_fnaem
      <--------Started encoding-------->
      width = 1024
      height = 768
      <--------Completed encoding-------->

Input:./a.out -d stego.bmp decode.txt
Output:Selected decoding
        ***************Decode operation has been  selected***********
        <-------------Started decoding----------->
        What the heck is going on in the world ?????????????!!!!!!!!!111
        <-----------Completed decoding------------->
*/


#include <stdio.h>
#include<string.h>
#include "encode.h"
#include"decode.h"
#include "types.h"
OperationType check_operation_type(char *argv[]);

int main(int argc,char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;
    OperationType operation;
    Status status;

    if (argc<2)
    {
        printf("%s -e <src.bmp> <secret.txt> [stego.bmp] | -d <stego.bmp> [decoded_file]\n", argv[0]);
        return e_failure;
    }

    operation=check_operation_type(argv);

    if (operation==e_encode)
    {
        if (argc <4||argc> 5)   // If the argument is less than 4 and more than 5 
        {
            printf( "Usage: %s -e <src.bmp> <secret.txt> [stego.bmp]\n", argv[0]);
            return e_failure;
        }
      
        encInfo.src_image_fname ="beautiful.bmp";   //Storing  the file
        encInfo.secret_fname ="secret.txt";
        encInfo.stego_image_fname =(argc == 5) ? argv[4] : "stego_img.bmp";

        printf("******Encode operation has been selected*********\n");

        status=read_and_validate_encode_args(argv, &encInfo);

        if (status!=e_success)
        {
            printf( "Failed to validate encoding arguments\n");
            return e_failure;
        }

        printf("<--------Started encoding-------->\n");
        if (do_encoding(&encInfo) != e_success)
        {
            printf("Failed to encode\n");
            return e_failure;
        }
        printf("<--------Completed encoding-------->\n");
    }

    else if (operation==e_decode)
    {
        if (argc<3||argc>4)
        {
            printf("Usage: %s -d <stego.bmp> [decoded_file]\n", argv[0]);
            return e_failure;
        }

        printf("***************Decode operation has been  selected***********\n");

        status =read_and_validate_decode_args(argv, &decInfo);
        if (status!= e_success)
        {
            printf("Failed for the  validation of decoding arguments\n");
            return e_failure;
        }

        printf("<-------------Started decoding----------->\n");
        if (do_decoding(&decInfo) !=e_success)
        {
            printf( "Failed to decode\n");
            return e_failure;
        }
        printf("<-----------Completed decoding------------->\n");
    }
    else
    {
        printf( "Invalid operation. Use -e to encode or -d to decode.\n");
        return e_failure;
    }

    return e_success;
}

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e")==0)
    {
        return e_encode;
    }
    else if(strcmp(argv[1],"-d")==0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}