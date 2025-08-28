#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include "protocol.h"

/* Exit codes */
#define EXIT_USAGE 12
#define EXIT_CONNECT_FAIL 14
#define EXIT_SERVER_ERROR 15
#define EXIT_INPUT_FILE 18
#define EXIT_OUTPUT_FILE 10
#define EXIT_COMM_ERROR 8

/* Command line arguments structure */
typedef struct {
    char* port;
    char* detectFile;
    char* outputFile;
    char* replaceFile;
} ClientArgs;

/* Print usage message and exit */
static void print_usage_and_exit(void) {
    fprintf(stderr, "Usage: ./uqfaceclient port [--detectfile filename] "
            "[--output filename] [--replacefile filename]\n");
    exit(EXIT_USAGE);
}

/* Parse command line arguments */
static ClientArgs parse_arguments(int argc, char** argv) {
    ClientArgs args;
    memset(&args, 0, sizeof(args));
    
    if (argc < 2) {
        print_usage_and_exit();
    }
    
    /* First argument must be port */
    if (strlen(argv[1]) == 0) {
        print_usage_and_exit();
    }
    args.port = argv[1];
    
    /* Parse optional arguments */
    for (int i = 2; i < argc; i++) {
        if (strlen(argv[i]) == 0) {
            print_usage_and_exit();  /* Empty argument */
        }
        
        if (strcmp(argv[i], "--detectfile") == 0) {
            if (args.detectFile != NULL) {
                print_usage_and_exit();  /* Duplicate argument */
            }
            if (i + 1 >= argc || strlen(argv[i + 1]) == 0) {
                print_usage_and_exit();  /* Missing or empty value */
            }
            args.detectFile = argv[++i];
        } else if (strcmp(argv[i], "--output") == 0) {
            if (args.outputFile != NULL) {
                print_usage_and_exit();  /* Duplicate argument */
            }
            if (i + 1 >= argc || strlen(argv[i + 1]) == 0) {
                print_usage_and_exit();  /* Missing or empty value */
            }
            args.outputFile = argv[++i];
        } else if (strcmp(argv[i], "--replacefile") == 0) {
            if (args.replaceFile != NULL) {
                print_usage_and_exit();  /* Duplicate argument */
            }
            if (i + 1 >= argc || strlen(argv[i + 1]) == 0) {
                print_usage_and_exit();  /* Missing or empty value */
            }
            args.replaceFile = argv[++i];
        } else {
            print_usage_and_exit();  /* Unexpected argument */
        }
    }
    
    return args;
}

/* Check if files can be opened */
static void check_files(ClientArgs* args) {
    /* Check input files for reading */
    if (args->detectFile) {
        FILE* file = fopen(args->detectFile, "rb");
        if (!file) {
            fprintf(stderr, "uqfaceclient: unable to open the input file "
                    "\"%s\" for reading\n", args->detectFile);
            exit(EXIT_INPUT_FILE);
        }
        fclose(file);
    }
    
    if (args->replaceFile) {
        FILE* file = fopen(args->replaceFile, "rb");
        if (!file) {
            fprintf(stderr, "uqfaceclient: unable to open the input file "
                    "\"%s\" for reading\n", args->replaceFile);
            exit(EXIT_INPUT_FILE);
        }
        fclose(file);
    }
    
    /* Check output file for writing */
    if (args->outputFile) {
        FILE* file = fopen(args->outputFile, "wb");
        if (!file) {
            fprintf(stderr, "uqfaceclient: cannot open the output file "
                    "\"%s\" for writing\n", args->outputFile);
            exit(EXIT_OUTPUT_FILE);
        }
        fclose(file);
    }
}

/* Connect to server */
static FILE* connect_to_server(const char* port) {
    struct addrinfo hints, *servinfo;
    int sockfd;
    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    
    int rv = getaddrinfo("localhost", port, &hints, &servinfo);
    if (rv != 0) {
        fprintf(stderr, "uqfaceclient: cannot connect to the server "
                "on port \"%s\"\n", port);
        exit(EXIT_CONNECT_FAIL);
    }
    
    /* Try to connect */
    struct addrinfo* p;
    for (p = servinfo; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1) {
            continue;
        }
        
        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sockfd);
            continue;
        }
        
        break;  /* Successfully connected */
    }
    
    freeaddrinfo(servinfo);
    
    if (p == NULL) {
        fprintf(stderr, "uqfaceclient: cannot connect to the server "
                "on port \"%s\"\n", port);
        exit(EXIT_CONNECT_FAIL);
    }
    
    /* Convert socket to FILE* */
    FILE* stream = fdopen(sockfd, "r+b");
    if (!stream) {
        close(sockfd);
        fprintf(stderr, "uqfaceclient: cannot connect to the server "
                "on port \"%s\"\n", port);
        exit(EXIT_CONNECT_FAIL);
    }
    
    return stream;
}

/* Handle communication with server */
static void communicate_with_server(FILE* stream, ClientArgs* args) {
    ProtocolMessage request;
    memset(&request, 0, sizeof(request));
    
    /* Set up request */
    request.prefix = PROTOCOL_PREFIX;
    
    /* Read detect image */
    if (args->detectFile) {
        request.image1Data = read_file_data(args->detectFile, 
                                            &request.image1Size);
    } else {
        request.image1Data = read_stdin_data(&request.image1Size);
    }
    
    if (!request.image1Data) {
        fclose(stream);
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_COMM_ERROR);
    }
    
    /* Check if this is a replacement request */
    if (args->replaceFile) {
        request.operation = OP_FACE_REPLACE;
        request.image2Data = read_file_data(args->replaceFile, 
                                            &request.image2Size);
        if (!request.image2Data) {
            free_message(&request);
            fclose(stream);
            fprintf(stderr, "uqfaceclient: unexpected communication error\n");
            exit(EXIT_COMM_ERROR);
        }
    } else {
        request.operation = OP_FACE_DETECT;
    }
    
    /* Send request */
    if (send_message(stream, &request) != 0) {
        free_message(&request);
        fclose(stream);
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_COMM_ERROR);
    }
    
    free_message(&request);
    
    /* Receive response */
    ProtocolMessage response;
    if (receive_message(stream, &response) != 0) {
        fclose(stream);
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_COMM_ERROR);
    }
    
    /* Check response prefix */
    if (response.prefix != PROTOCOL_PREFIX) {
        free_message(&response);
        fclose(stream);
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_COMM_ERROR);
    }
    
    /* Handle response based on operation type */
    if (response.operation == OP_OUTPUT_IMAGE) {
        /* Save output image */
        if (args->outputFile) {
            if (write_file_data(args->outputFile, response.image1Data, 
                                response.image1Size) != 0) {
                free_message(&response);
                fclose(stream);
                fprintf(stderr, "uqfaceclient: unexpected communication error\n");
                exit(EXIT_COMM_ERROR);
            }
        } else {
            if (write_stdout_data(response.image1Data, 
                                  response.image1Size) != 0) {
                free_message(&response);
                fclose(stream);
                fprintf(stderr, "uqfaceclient: unexpected communication error\n");
                exit(EXIT_COMM_ERROR);
            }
        }
        free_message(&response);
        fclose(stream);
        exit(0);
    } else if (response.operation == OP_ERROR_MESSAGE) {
        /* Print error message */
        char* errorMsg = malloc(response.image1Size + 1);
        if (errorMsg) {
            memcpy(errorMsg, response.image1Data, response.image1Size);
            errorMsg[response.image1Size] = '\0';
            fprintf(stderr, "uqfaceclient: received the following error "
                    "message: \"%s\"\n", errorMsg);
            free(errorMsg);
        }
        free_message(&response);
        fclose(stream);
        exit(EXIT_SERVER_ERROR);
    } else {
        /* Invalid response */
        free_message(&response);
        fclose(stream);
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_COMM_ERROR);
    }
}

int main(int argc, char** argv) {
    /* Parse command line arguments */
    ClientArgs args = parse_arguments(argc, argv);
    
    /* Check file access */
    check_files(&args);
    
    /* Connect to server */
    FILE* stream = connect_to_server(args.port);
    
    /* Communicate with server */
    communicate_with_server(stream, &args);
    
    return 0;
}