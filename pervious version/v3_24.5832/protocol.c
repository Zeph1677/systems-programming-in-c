#include "protocol.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Convert 32-bit integer to little-endian bytes */
static void uint32_to_bytes(uint32_t value, unsigned char* bytes) {
    bytes[0] = value & 0xFF;
    bytes[1] = (value >> 8) & 0xFF;
    bytes[2] = (value >> 16) & 0xFF;
    bytes[3] = (value >> 24) & 0xFF;
}

/* Convert little-endian bytes to 32-bit integer */
static uint32_t bytes_to_uint32(const unsigned char* bytes) {
    return (uint32_t)bytes[0] | 
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

/* Send a protocol message */
int send_message(FILE* stream, ProtocolMessage* message) {
    unsigned char buffer[9];  /* prefix(4) + operation(1) + size(4) */
    
    /* Send prefix */
    uint32_to_bytes(message->prefix, buffer);
    if (fwrite(buffer, 1, 4, stream) != 4) {
        return -1;
    }
    
    /* Send operation */
    buffer[0] = message->operation;
    if (fwrite(buffer, 1, 1, stream) != 1) {
        return -1;
    }
    
    /* Send image1 size */
    uint32_to_bytes(message->image1Size, buffer);
    if (fwrite(buffer, 1, 4, stream) != 4) {
        return -1;
    }
    
    /* Send image1 data */
    if (message->image1Size > 0 && message->image1Data) {
        if (fwrite(message->image1Data, 1, message->image1Size, stream) 
            != message->image1Size) {
            return -1;
        }
    }
    
    /* Send image2 for face replacement requests */
    if (message->operation == OP_FACE_REPLACE) {
        uint32_to_bytes(message->image2Size, buffer);
        if (fwrite(buffer, 1, 4, stream) != 4) {
            return -1;
        }
        
        if (message->image2Size > 0 && message->image2Data) {
            if (fwrite(message->image2Data, 1, message->image2Size, stream)
                != message->image2Size) {
                return -1;
            }
        }
    }
    
    fflush(stream);
    return 0;
}

/* Receive a protocol message */
int receive_message(FILE* stream, ProtocolMessage* message) {
    unsigned char buffer[9];
    
    /* Initialize message */
    memset(message, 0, sizeof(ProtocolMessage));
    
    /* Read prefix */
    if (fread(buffer, 1, 4, stream) != 4) {
        return -1;
    }
    message->prefix = bytes_to_uint32(buffer);
    
    /* Read operation */
    if (fread(buffer, 1, 1, stream) != 1) {
        return -1;
    }
    message->operation = buffer[0];
    
    /* Read image1 size */
    if (fread(buffer, 1, 4, stream) != 4) {
        return -1;
    }
    message->image1Size = bytes_to_uint32(buffer);
    
    /* Read image1 data */
    if (message->image1Size > 0) {
        message->image1Data = malloc(message->image1Size);
        if (!message->image1Data) {
            return -1;
        }
        if (fread(message->image1Data, 1, message->image1Size, stream)
            != message->image1Size) {
            free(message->image1Data);
            message->image1Data = NULL;
            return -1;
        }
    }
    
    /* Read image2 for face replacement requests */
    if (message->operation == OP_FACE_REPLACE) {
        if (fread(buffer, 1, 4, stream) != 4) {
            free_message(message);
            return -1;
        }
        message->image2Size = bytes_to_uint32(buffer);
        
        if (message->image2Size > 0) {
            message->image2Data = malloc(message->image2Size);
            if (!message->image2Data) {
                free_message(message);
                return -1;
            }
            if (fread(message->image2Data, 1, message->image2Size, stream)
                != message->image2Size) {
                free_message(message);
                return -1;
            }
        }
    }
    
    return 0;
}

/* Free message data */
void free_message(ProtocolMessage* message) {
    if (message->image1Data) {
        free(message->image1Data);
        message->image1Data = NULL;
    }
    if (message->image2Data) {
        free(message->image2Data);
        message->image2Data = NULL;
    }
    message->image1Size = 0;
    message->image2Size = 0;
}

/* Read file into memory */
unsigned char* read_file_data(const char* filename, uint32_t* size) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return NULL;
    }
    
    /* Get file size */
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    
    long fileSize = ftell(file);
    if (fileSize < 0 || fileSize > UINT32_MAX) {
        fclose(file);
        return NULL;
    }
    
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    
    /* Allocate and read data */
    unsigned char* data = malloc(fileSize);
    if (!data) {
        fclose(file);
        return NULL;
    }
    
    if (fread(data, 1, fileSize, file) != (size_t)fileSize) {
        free(data);
        fclose(file);
        return NULL;
    }
    
    fclose(file);
    *size = (uint32_t)fileSize;
    return data;
}

/* Read stdin into memory */
unsigned char* read_stdin_data(uint32_t* size) {
    unsigned char* data = NULL;
    uint32_t capacity = 1024;
    uint32_t totalSize = 0;
    
    data = malloc(capacity);
    if (!data) {
        return NULL;
    }
    
    size_t bytesRead;
    while ((bytesRead = fread(data + totalSize, 1, capacity - totalSize, 
                              stdin)) > 0) {
        totalSize += bytesRead;
        
        if (totalSize == capacity) {
            capacity *= 2;
            unsigned char* newData = realloc(data, capacity);
            if (!newData) {
                free(data);
                return NULL;
            }
            data = newData;
        }
    }
    
    if (totalSize == 0) {
        free(data);
        return NULL;
    }
    
    *size = totalSize;
    return data;
}

/* Write data to file */
int write_file_data(const char* filename, unsigned char* data, uint32_t size) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        return -1;
    }
    
    if (fwrite(data, 1, size, file) != size) {
        fclose(file);
        return -1;
    }
    
    fclose(file);
    return 0;
}

/* Write data to stdout */
int write_stdout_data(unsigned char* data, uint32_t size) {
    if (fwrite(data, 1, size, stdout) != size) {
        return -1;
    }
    fflush(stdout);
    return 0;
}