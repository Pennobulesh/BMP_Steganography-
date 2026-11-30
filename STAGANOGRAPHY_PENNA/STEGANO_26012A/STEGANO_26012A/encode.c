#include <stdio.h>
#include <string.h>

#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */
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
    // Find the size of secret file data
    // return secret file size

    // moving the file pointer to the end od the file
    fseek(fptr, 0, SEEK_END);

    // after seek with ftell sking where the file pointer is now
    uint size = ftell(fptr);

    // print the size of the file
    printf("Secret file size %d\n", size);

    // after moving to EOF we have to go start of the file
    rewind(fptr);

    // return file size
    return size;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if (strlen(argv[2]) >= 4 && strcmp(argv[2] + strlen(argv[2]) - 4, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    if (strlen(argv[3]) >= 4 && strcmp(argv[3] + strlen(argv[3]) - 4, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
    }
    else
    {
        return e_failure;
    }

    if (argv[4] != NULL)
    {
        if (strlen(argv[4]) >= 4 && strcmp(argv[4] + strlen(argv[4]) - 4, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status open_encode_files(EncodeInfo *encInfo)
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
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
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

Status check_capacity(EncodeInfo *encInfo)
{
    // step 1 -> encInfo -> image_capacity = call get_image_size_for_bmp(encoInfo -> fptr_src_image)

    // step 2 -> encInfo -> size_secret_file = call get_file_size(encInfo -> fptr_secret)

    // step 3 -> check encInfo -> image_capacity > 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8)
    // t -> return e_success;
    // f -> return e_failure

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    if (encInfo->image_capacity >= ((strlen(MAGIC_STRING) * 8) + 32 + (strlen(encInfo->extn_secret_file) * 8) + 32 + (encInfo->size_secret_file * 8)))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];

    rewind(fptr_src_image);

    fread(buffer, 54, 1, fptr_src_image);

    fwrite(buffer, 54, 1, fptr_dest_image);

    return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];

    int size = strlen(magic_string);

    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);

        encode_byte_to_lsb(magic_string[i], buffer);

        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];

    fread(buffer, 32, 1, encInfo->fptr_src_image);

    encode_size_to_lsb(size, buffer);

    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8];

    int size = strlen(file_extn);

    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);

        encode_byte_to_lsb(file_extn[i], buffer);

        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{

    char buffer[32];

    fread(buffer, 32, 1, encInfo->fptr_src_image);

    encode_size_to_lsb(file_size, buffer);

    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    int ch;
    int i = 0;

    while ((ch = fgetc(encInfo->fptr_secret)) != EOF)
    {
        encInfo->secret_data[i] = ch;
        i++;
    }

    encInfo->secret_data[i] = '\0';

    char buffer[8];

    int size = encInfo->size_secret_file;

    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, encInfo->fptr_src_image);

        encode_byte_to_lsb(encInfo->secret_data[i], buffer);

        fwrite(buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1024]; // write your logic
    int bytes_read;

    while ((bytes_read = fread(buffer, sizeof(char), 1024, fptr_src)) > 0)
    {
        fwrite(buffer, sizeof(char), bytes_read, fptr_dest);
    }

    return e_success; // return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // write logic to encode the char

    for (int i = 0; i < 8; i++)
    {
        int bit = (data >> (7 - i)) & 1;

        image_buffer[i] = (image_buffer[i] & 0xFE) | bit;
    }

    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    // write logic to encode the int

    for (int i = 0; i < 32; i++)
    {
        int bit = (size >> (31 - i)) & 1;

        imageBuffer[i] = (imageBuffer[i] & 0xFE) | bit;
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    // step 1
    Status opentype = open_encode_files(encInfo);

    if (opentype == e_failure)
    {
        printf("Unable to open the files\n");
        return e_failure;
    }
    else
    {
        printf("Files opened successfully\n");
    }

    // step 2
    Status capacity = check_capacity(encInfo);

    if (capacity == e_failure)
    {
        printf("Image is not capable to store the secret data\n");
        return e_failure;
    }
    else
    {
        printf("Image is capable to store the secret data\n");
    }

    // step 3
    Status copy_header = copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);

    if (copy_header == e_failure)
    {
        printf("Error: Failed to copy bmp header\n");
        return e_failure;
    }
    else
    {
        printf("bmp header copied successfully\n");
    }

    // step 4
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
    {
        printf("magic\n");
    }

    // step 5
    encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo);
    // step 6
    encode_secret_file_extn(encInfo->extn_secret_file, encInfo);

    // step 7
    encode_secret_file_size(encInfo->size_secret_file, encInfo);

    // step 8
    encode_secret_file_data(encInfo);

    // step 9
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
    {
        printf("RGB data copied successfully\n");
    }
    else
    {
        printf("RGB data failed to copy\n");
    }
}