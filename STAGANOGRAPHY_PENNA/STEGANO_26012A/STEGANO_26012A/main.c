#include <stdio.h>
#include <string.h>

#include "decode.h"
#include "encode.h"
#include "types.h"

// Function prototype to check the operation type
OperationType check_operation_type(char *symbol);

int main(int argc, char *argv[])
{
    // Check whether minimum argument is provided
    if (argc < 2)
    {
        printf("Entered insufficient arguments\n");
        return e_failure;
    }

    // Check whether operation is encode or decode
    OperationType operation = check_operation_type(argv[1]);

    // Create structure variable for encoding information
    EncodeInfo encInfo;

    // Create structure variable for decoding information
    DecodeInfo decInfo;

    //---------------ENCODE---------------

    // Check whether the operation is encoding
    if (operation == e_encode)
    {
        // Check whether required encoding arguments are provided
        if (argc < 4)
        {
            printf("Insufficient arguments for encoding\n");
            printf("Usage: ./a.out -e source.bmp secret.txt [stego.bmp]\n");
            return e_failure;
        }

        // Validate the command line arguments for encoding
        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("Entered command line arguments are not in order\n");
            return e_failure;
        }

        // Print successful argument validation message
        printf("Entered command line arguments are in order\n");

        // Start the encoding process
        if (do_encoding(&encInfo) == e_failure)
        {
            printf("Encoding Failed\n");
            return e_failure;
        }

        // Print successful encoding message
        printf("Encoding Successful\n");
    }

    //---------------DECODE---------------

    // Check whether the operation is decoding
    else if (operation == e_decode)
    {
        // Check whether required decoding arguments are provided
        if (argc < 3)
        {
            printf("Insufficient arguments for decoding\n");
            printf("Usage: ./a.out -d stego.bmp output.txt\n");
            return e_failure;
        }

        // Validate the command line arguments for decoding
        if (read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("Entered command line arguments are not in order\n");
            return e_failure;
        }

        // Print successful argument validation message
        printf("Entered command line arguments are in order\n");

        // Start the decoding process
        if (do_decoding(&decInfo) == e_failure)
        {
            printf("Decoding Failed\n");
            return e_failure;
        }

        // Print successful decoding message
        printf("Decoding Successful\n");
    }

    // Return success after completing the operation
    return e_success;
}

// Function to identify whether operation is encode or decode
OperationType check_operation_type(char *symbol)
{
    // Check whether command line option is -e
    if (strcmp(symbol, "-e") == 0)
    {
        printf("argv[1] is -e and checked successfully\n");

        // Return encode operation
        return e_encode;
    }

    // Check whether command line option is -d
    else if (strcmp(symbol, "-d") == 0)
    {
        printf("argv[1] is -d and checked successfully\n");

        // Return decode operation
        return e_decode;
    }

    // Return unsupported if option is neither -e nor -d
    else
    {
        return e_unsupported;
    }
}