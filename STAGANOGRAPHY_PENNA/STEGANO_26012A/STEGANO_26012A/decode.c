#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "decode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (strlen(argv[2]) >= 4 && strcmp(argv[2] + strlen(argv[2]) - 4, ".bmp") == 0)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    if (argv[3] != NULL)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        return e_failure;
    }

    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    // reading from stego file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);

        return e_failure;
    }

    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    //open output file
    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    // Do Error handling
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_fname);

        fclose(decInfo->fptr_stego_image);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{

    char buffer[8];

    char ch;

    for (int i = 0; i < strlen(magic_string); i++)
    {
        /* Read 8 bytes from stego image */
        if (fread(buffer, sizeof(char), 8,decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        /* Decode one character */
        ch = decode_byte_to_lsb(buffer);

        /* Compare with expected magic string */
        if (ch != magic_string[i])
        {
            return e_failure;
        }
    }

    return e_success;
}
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{

    char buffer[32];

    if(fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
        return e_failure;

    decInfo->extn_size = decode_size_to_lsb(buffer);


    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{

    char buffer[8];

    int i;

    for (i = 0; i < decInfo->extn_size; i++)
    {
        if(fread(buffer, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
            return e_failure;

        decInfo->extn_secret_file[i] = decode_byte_to_lsb(buffer);
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];

    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }

    decInfo->size_secret_file = decode_size_to_lsb(buffer);

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        /* Read 8 bytes */
        if (fread(buffer, sizeof(char), 8,
                  decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        /* Decode one character */
        decInfo->secret_data[i % 100] = decode_byte_to_lsb(buffer);

        /* Write decoded character to output file */
        if(fwrite(&decInfo->secret_data[i % 100],sizeof(char),1,decInfo->fptr_output) != 1)
        {
            return e_failure;
        }
    }
    return e_success;
}

/* Decode one byte from 8 LSBs */

char decode_byte_to_lsb(char *image_buffer)
{
    char data = 0;

    for (int i = 0; i < 8; i++)
    {
        data = (data << 1) |
               (image_buffer[i] & 1);
    }

    return data;
}

/* Decode one byte from 32 LSBs */
int decode_size_to_lsb(char *buffer)
{
    int size = 0;

    for (int i = 0; i < 32; i++)
    {
        size = (size << 1) |
               (buffer[i] & 1);
    }

    return size;
}

Status decode_size_from_lsb(char *imageBuffer)
{
    int size = 0;
    for (int i = 0; i < 32; i++)
    {
        size = size | (unsigned int)(((imageBuffer)[i] & 1) << i);
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{

    // step 1
    Status opentype = open_decode_files(decInfo);

    if (opentype == e_failure)
    {
        printf("Unable to open the files\n");
        return e_failure;
    }
    else
    {
        printf("Files opened successfully\n");
    }

    //  fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    //step2  Decode magic string 
    if (decode_magic_string(MAGIC_STRING, decInfo) == e_success)
    {
        printf("Magic string verified successfully\n");
    }
    else
    {
        printf("Magic string verification failed\n");
        return e_failure;
    }

    //Step 3 Decode extension size 
    if (decode_secret_file_extn_size(decInfo) == e_success)
    {
        printf("Secret file extension size decoded successfully\n");
    }
    else
    {
        printf("Secret file extension size decoding failed\n");
        return e_failure;
    }

    //Step 4 Decode extension 
    if (decode_secret_file_extn(decInfo) == e_success)
    {
        printf("Secret file extension decoded successfully\n");
        printf("Extension : %s\n",decInfo->extn_secret_file);
    }
    else
    {
        printf("Secret file extension decoding failed\n");
        return e_failure;
    }

    //Step 5 Decode secret file size 
    if (decode_secret_file_size(decInfo) == e_success)
    {
        printf("Secret file size decoded successfully\n");
        printf("Secret file size : %ld\n",
               decInfo->size_secret_file);
    }
    else
    {
        printf("Secret file size decoding failed\n");
        return e_failure;
    }

    //Step 6 Decode secret data
    if (decode_secret_file_data(decInfo) == e_success)
    {
        printf("Secret file data decoded successfully\n");
    }
    else
    {
        printf("Secret file data decoding failed\n");
        return e_failure;
    }

    return e_success;
}
