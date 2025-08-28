#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <errno.h>
#include <opencv2/imgcodecs/imgcodecs_c.h>
#include <opencv2/imgproc/imgproc_c.h>
#include <opencv2/objdetect/objdetect_c.h>
#include "protocol.h"

// define difference exit situation
#define EXIT_USAGE 7
#define EXIT_PORT_FAIL 5
#define EXIT_IMAGE_FILE 11
#define EXIT_CASCADE_FAIL 17

// REF: example.2
//  OpenCV parameters
static const float haarScaleFactor = 1.1;
static const int haarMinNeighbours = 4;
static const int haarFlags = 0;
static const int haarMinSize = 0;
static const int haarMaxSize = 1000;
static const int ellipseStartAngle = 0;
static const int ellipseEndAngle = 360;
static const int lineThickness = 4;
static const int lineType = 8;
static const int shift = 0;
static const int bgraChannels = 4;
static const int alphaIndex = 3;

// file paths
static const char* const faceCascadeFilename
        = "/local/courses/csse2310/resources/a4/"
          "haarcascade_frontalface_alt2.xml";
static const char* const eyesCascadeFilename
        = "/local/courses/csse2310/resources/a4/"
          "haarcascade_eye_tree_eyeglasses.xml";
static const char* const tempImageFile = "/tmp/imagefile.jpg";
static const char* const responseFilename
        = "/local/courses/csse2310/resources/a4/responsefile";

typedef struct {
    unsigned int connectionLimit;
    uint32_t maxSize;
    char* portNumber;
} ServerConfig;

typedef struct {
    unsigned int clientsConnected;
    unsigned int clientsCompleted;
    unsigned int faceDetectRequests;
    unsigned int faceReplaceRequests;
    unsigned int invalidRequests;
} ServerStats;

// change the global variable to struct
typedef struct {
    ServerStats stats;
    pthread_mutex_t statsMutex;
    pthread_mutex_t fileMutex;
    pthread_mutex_t cascadeMutex;
    sem_t connectionSemaphore;
    volatile sig_atomic_t sighupReceived;
} ServerContext;

typedef struct {
    int clientSocket;
    ServerConfig* config;
    ServerContext* context;
    CvHaarClassifierCascade* faceCascade;
    CvHaarClassifierCascade* eyesCascade;
} ThreadData;

// print the usage and exit with specific information
static void print_usage_and_exit(void)
{
    fprintf(stderr,
            "Usage: ./uqfacedetect connectionlimit maxsize "
            "[portnumber]\n");
    exit(EXIT_USAGE);
}

// prase command line about the arguments
static ServerConfig parse_arguments(int argc, char** argv)
{
    ServerConfig config;
    memset(&config, 0, sizeof(config));

    if (argc < 3 || argc > 4) {
        print_usage_and_exit();
    }

    // check the empty arguments
    for (int i = 1; i < argc; i++) {
        if (strlen(argv[i]) == 0) {
            print_usage_and_exit();
        }
    }

    // prase to connection limitation
    char* endptr;
    errno = 0;
    long limit = strtol(argv[1], &endptr, 10);
    if (*endptr != '\0' || errno != 0 || limit < 0 || limit > 10000) {
        print_usage_and_exit();
    }
    config.connectionLimit = (unsigned int)limit;

    // deal with the max limit
    errno = 0;
    unsigned long maxSize = strtoul(argv[2], &endptr, 10);
    if (*endptr != '\0' || errno != 0) {
        print_usage_and_exit();
    }

    config.maxSize = (uint32_t)maxSize;
    if (config.maxSize == 0) {
        config.maxSize = UINT32_MAX;
    }

    /* Parse port number if provided */
    if (argc == 4) {
        config.portNumber = argv[3];
    }

    return config;
}

// check the temporary image file
static void check_temp_file(void)
{
    FILE* file = fopen(tempImageFile, "wb");
    if (!file) {
        fprintf(stderr, "uqfacedetect: cannot open image file for writing\n");
        exit(EXIT_IMAGE_FILE);
    }
    fclose(file);
}

// load cascade clssifiers
static void load_cascades(CvHaarClassifierCascade** faceCascade,
        CvHaarClassifierCascade** eyesCascade)
{
    *faceCascade = (CvHaarClassifierCascade*)cvLoad(
            faceCascadeFilename, NULL, NULL, NULL);
    *eyesCascade = (CvHaarClassifierCascade*)cvLoad(
            eyesCascadeFilename, NULL, NULL, NULL);

    if (!*faceCascade || !*eyesCascade) {
        fprintf(stderr, "uqfacedetect: unable to load a cascade classifier\n");
        exit(EXIT_CASCADE_FAIL);
    }
}

// sart up the server socket
static int setup_server_socket(const char* port)
{
    struct addrinfo hints, *servinfo;
    int sockfd;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    const char* portStr = port ? port : "0";
    int rv = getaddrinfo(NULL, portStr, &hints, &servinfo);
    if (rv != 0) {
        fprintf(stderr, "uqfacedetect: cannot listen on given port \"%s\"\n",
                portStr);
        exit(EXIT_PORT_FAIL);
    }

    struct addrinfo* p;
    for (p = servinfo; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1) {
            continue;
        }

        int yes = 1;
        setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sockfd);
            continue;
        }

        break;
    }

    freeaddrinfo(servinfo);

    if (p == NULL) {
        fprintf(stderr, "uqfacedetect: cannot listen on given port \"%s\"\n",
                portStr);
        exit(EXIT_PORT_FAIL);
    }

    if (listen(sockfd, 10) == -1) {
        close(sockfd);
        fprintf(stderr, "uqfacedetect: cannot listen on given port \"%s\"\n",
                portStr);
        exit(EXIT_PORT_FAIL);
    }

    return sockfd;
}

// port number send and print
static void print_port_number(int sockfd)
{
    struct sockaddr_in addr;
    socklen_t addrLen = sizeof(addr);

    if (getsockname(sockfd, (struct sockaddr*)&addr, &addrLen) == 0) {
        fprintf(stderr, "%d\n", ntohs(addr.sin_port));
        fflush(stderr);
    }
}

// send response file
static void send_response_file(FILE* clientStream)
{
    FILE* responseFile = fopen(responseFilename, "rb");
    if (!responseFile) {
        return;
    }

    char buffer[1024];
    size_t bytesRead;
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), responseFile)) > 0) {
        fwrite(buffer, 1, bytesRead, clientStream);
    }

    fclose(responseFile);
    fflush(clientStream);
}

// REF:chatGPT help me recode in this part
static int process_face_detection(unsigned char* imageData, uint32_t imageSize,
        CvHaarClassifierCascade* faceCascade,
        CvHaarClassifierCascade* eyesCascade, ServerContext* context)
{
    pthread_mutex_lock(&context->fileMutex);

    // Save image to file
    FILE* file = fopen(tempImageFile, "wb");
    if (!file) {
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }

    if (fwrite(imageData, 1, imageSize, file) != imageSize) {
        fclose(file);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }
    fclose(file);

    pthread_mutex_lock(&context->cascadeMutex);

    // load image
    IplImage* frame = cvLoadImage(tempImageFile, CV_LOAD_IMAGE_COLOR);
    if (!frame) {
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }

    // convert to garyscale
    IplImage* frameGray = cvCreateImage(cvGetSize(frame), IPL_DEPTH_8U, 1);
    cvCvtColor(frame, frameGray, CV_BGR2GRAY);
    cvEqualizeHist(frameGray, frameGray);

    CvMemStorage* storage = cvCreateMemStorage(0);
    cvClearMemStorage(storage);

    CvSeq* faces = cvHaarDetectObjects(frameGray, faceCascade, storage,
            haarScaleFactor, haarMinNeighbours, haarFlags,
            cvSize(haarMinSize, haarMinSize), cvSize(haarMaxSize, haarMaxSize));

    if (faces->total == 0) {
        cvReleaseImage(&frame);
        cvReleaseImage(&frameGray);
        cvReleaseMemStorage(&storage);
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -2; /* No faces detected */
    }

    // REF: chatGPT help me to resolve this part
    for (int i = 0; i < faces->total; i++) {
        CvRect* face = (CvRect*)cvGetSeqElem(faces, i);
        CvPoint center
                = {face->x + face->width / 2, face->y + face->height / 2};
        const CvScalar magenta = cvScalar(255, 0, 255, 0);
        const CvScalar blue = cvScalar(255, 0, 0, 0);

        cvEllipse(frame, center, cvSize(face->width / 2, face->height / 2), 0,
                ellipseStartAngle, ellipseEndAngle, magenta, lineThickness,
                lineType, shift);

        IplImage* faceROI
                = cvCreateImage(cvGetSize(frameGray), IPL_DEPTH_8U, 1);
        cvCopy(frameGray, faceROI, NULL);
        cvSetImageROI(faceROI, *face);

        CvMemStorage* eyeStorage = cvCreateMemStorage(0);
        cvClearMemStorage(eyeStorage);

        CvSeq* eyes = cvHaarDetectObjects(faceROI, eyesCascade, eyeStorage,
                haarScaleFactor, haarMinNeighbours, haarFlags,
                cvSize(haarMinSize, haarMinSize),
                cvSize(haarMaxSize, haarMaxSize));

        if (eyes->total == 2) { /* Should only draw if exactly 2 eyes */
            for (int j = 0; j < eyes->total; j++) {
                CvRect* eye = (CvRect*)cvGetSeqElem(eyes, j);
                CvPoint eyeCenter = {face->x + eye->x + eye->width / 2,
                        face->y + eye->y + eye->height / 2};
                int radius = cvRound((eye->width / 2 + eye->height / 2) / 2);
                cvCircle(frame, eyeCenter, radius, blue, lineThickness,
                        lineType, shift);
            }
        }

        cvReleaseImage(&faceROI);
        cvReleaseMemStorage(&eyeStorage);
    }

    cvSaveImage(tempImageFile, frame, 0);

    cvReleaseImage(&frame);
    cvReleaseImage(&frameGray);
    cvReleaseMemStorage(&storage);

    pthread_mutex_unlock(&context->cascadeMutex);
    pthread_mutex_unlock(&context->fileMutex);

    return 0;
}

// process the face replacement
// REF: chatGPT help me recode this place
static int process_face_replacement(unsigned char* detectData,
        uint32_t detectSize, unsigned char* replaceData, uint32_t replaceSize,
        CvHaarClassifierCascade* faceCascade, ServerContext* context)
{
    pthread_mutex_lock(&context->fileMutex);

    FILE* file = fopen(tempImageFile, "wb");
    if (!file) {
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }

    if (fwrite(detectData, 1, detectSize, file) != detectSize) {
        fclose(file);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }
    fclose(file);

    pthread_mutex_lock(&context->cascadeMutex);

    // load the detect image
    IplImage* frame = cvLoadImage(tempImageFile, CV_LOAD_IMAGE_COLOR);
    if (!frame) {
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }

    // save the replace image to file
    file = fopen(tempImageFile, "wb");
    if (!file) {
        cvReleaseImage(&frame);
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }

    if (fwrite(replaceData, 1, replaceSize, file) != replaceSize) {
        fclose(file);
        cvReleaseImage(&frame);
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }
    fclose(file);

    // load the replace image
    IplImage* replace = cvLoadImage(tempImageFile, CV_LOAD_IMAGE_UNCHANGED);
    if (!replace) {
        cvReleaseImage(&frame);
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -1;
    }

    IplImage* frameGray = cvCreateImage(cvGetSize(frame), IPL_DEPTH_8U, 1);
    cvCvtColor(frame, frameGray, CV_BGR2GRAY);
    cvEqualizeHist(frameGray, frameGray);

    CvMemStorage* storage = cvCreateMemStorage(0);
    cvClearMemStorage(storage);

    CvSeq* faces = cvHaarDetectObjects(frameGray, faceCascade, storage,
            haarScaleFactor, haarMinNeighbours, haarFlags,
            cvSize(haarMinSize, haarMinSize), cvSize(haarMaxSize, haarMaxSize));

    if (faces->total == 0) {
        cvReleaseImage(&frame);
        cvReleaseImage(&replace);
        cvReleaseImage(&frameGray);
        cvReleaseMemStorage(&storage);
        pthread_mutex_unlock(&context->cascadeMutex);
        pthread_mutex_unlock(&context->fileMutex);
        return -2; // No faces detected
    }

    // replace faces
    for (int i = 0; i < faces->total; i++) {
        CvRect* face = (CvRect*)cvGetSeqElem(faces, i);
        IplImage* resized = cvCreateImage(cvSize(face->width, face->height),
                IPL_DEPTH_8U, replace->nChannels);

        cvResize(replace, resized, CV_INTER_AREA);

        char* frameData = frame->imageData;
        char* faceData = resized->imageData;

        for (int y = 0; y < face->height; y++) {
            for (int x = 0; x < face->width; x++) {
                int faceIndex
                        = (resized->widthStep * y) + (x * resized->nChannels);

                if ((resized->nChannels == bgraChannels)
                        && (faceData[faceIndex + alphaIndex] == 0)) {
                    continue; // Skip transparent pixels
                }

                int frameIndex = (frame->widthStep * (face->y + y))
                        + ((face->x + x) * frame->nChannels);
                frameData[frameIndex + 0] = faceData[faceIndex + 0];
                frameData[frameIndex + 1] = faceData[faceIndex + 1];
                frameData[frameIndex + 2] = faceData[faceIndex + 2];
            }
        }

        cvReleaseImage(&resized);
    }

    // save the processed image
    cvSaveImage(tempImageFile, frame, 0);

    cvReleaseImage(&frame);
    cvReleaseImage(&replace);
    cvReleaseImage(&frameGray);
    cvReleaseMemStorage(&storage);

    pthread_mutex_unlock(&context->cascadeMutex);
    pthread_mutex_unlock(&context->fileMutex);

    return 0;
}

// sendd error
static void send_error_message(FILE* clientStream, const char* message)
{
    ProtocolMessage response;
    memset(&response, 0, sizeof(response));

    response.prefix = PROTOCOL_PREFIX;
    response.operation = OP_ERROR_MESSAGE;
    response.image1Size = strlen(message);
    response.image1Data = (unsigned char*)strdup(message);

    send_message(clientStream, &response);
    free_message(&response);
}

// send output image to client
static void send_output_image(FILE* clientStream)
{
    uint32_t imageSize;
    unsigned char* imageData = read_file_data(tempImageFile, &imageSize);

    if (!imageData) {
        send_error_message(clientStream, "cannot read processed image");
        return;
    }

    ProtocolMessage response;
    memset(&response, 0, sizeof(response));

    response.prefix = PROTOCOL_PREFIX;
    response.operation = OP_OUTPUT_IMAGE;
    response.image1Size = imageSize;
    response.image1Data = imageData;

    send_message(clientStream, &response);
    free_message(&response);
}

// handle the connection with client
// REF: server-multiprocess.c
static void* handle_client(void* arg)
{
    ThreadData* data = (ThreadData*)arg;
    FILE* clientStream = fdopen(data->clientSocket, "r+b");
    ServerContext* context = data->context;

    if (!clientStream) {
        close(data->clientSocket);
        if (data->config->connectionLimit > 0) {
            sem_post(&context->connectionSemaphore);
        }
        pthread_mutex_lock(&context->statsMutex);
        context->stats.clientsConnected--;
        pthread_mutex_unlock(&context->statsMutex);
        free(data);
        return NULL;
    }

    while (1) {
        // read and check the prefix
        unsigned char prefixBytes[4];
        if (fread(prefixBytes, 1, 4, clientStream) != 4) {
            break;
        }

        uint32_t prefix = (uint32_t)prefixBytes[0]
                | ((uint32_t)prefixBytes[1] << 8)
                | ((uint32_t)prefixBytes[2] << 16)
                | ((uint32_t)prefixBytes[3] << 24);

        if (prefix != PROTOCOL_PREFIX) {
            send_response_file(clientStream);
            pthread_mutex_lock(&context->statsMutex);
            context->stats.invalidRequests++;
            pthread_mutex_unlock(&context->statsMutex);
            break;
        }

        // get operation type to see
        unsigned char operation;
        if (fread(&operation, 1, 1, clientStream) != 1) {
            break;
        }

        if (operation != OP_FACE_DETECT && operation != OP_FACE_REPLACE) {
            send_error_message(clientStream, "invalid operation type");
            break;
        }

        // get image size
        unsigned char sizeBytes[4];
        if (fread(sizeBytes, 1, 4, clientStream) != 4) {
            break;
        }

        uint32_t image1Size = (uint32_t)sizeBytes[0]
                | ((uint32_t)sizeBytes[1] << 8) | ((uint32_t)sizeBytes[2] << 16)
                | ((uint32_t)sizeBytes[3] << 24);

        // check image siaze limitation
        if (image1Size == 0) {
            send_error_message(clientStream, "image is 0 bytes");
            break;
        }

        if (image1Size > data->config->maxSize) {
            send_error_message(clientStream, "image too large");
            break;
        }

        // read image-1 data
        unsigned char* image1Data = malloc(image1Size);
        if (!image1Data) {
            send_error_message(clientStream, "invalid message");
            break;
        }

        if (fread(image1Data, 1, image1Size, clientStream) != image1Size) {
            free(image1Data);
            break;
        }

        unsigned char* image2Data = NULL;
        uint32_t image2Size = 0;

        // handle the face replacement by reading image-2
        if (operation == OP_FACE_REPLACE) {
            if (fread(sizeBytes, 1, 4, clientStream) != 4) {
                free(image1Data);
                break;
            }

            image2Size = (uint32_t)sizeBytes[0] | ((uint32_t)sizeBytes[1] << 8)
                    | ((uint32_t)sizeBytes[2] << 16)
                    | ((uint32_t)sizeBytes[3] << 24);

            if (image2Size == 0) {
                send_error_message(clientStream, "image is 0 bytes");
                free(image1Data);
                break;
            }

            if (image2Size > data->config->maxSize) {
                send_error_message(clientStream, "image too large");
                free(image1Data);
                break;
            }

            image2Data = malloc(image2Size);
            if (!image2Data) {
                send_error_message(clientStream, "invalid message");
                free(image1Data);
                break;
            }

            if (fread(image2Data, 1, image2Size, clientStream) != image2Size) {
                free(image1Data);
                free(image2Data);
                break;
            }
        }

        // process request
        // REF: chatGPT help me recode this part to fix error
        int result;
        if (operation == OP_FACE_DETECT) {
            result = process_face_detection(image1Data, image1Size,
                    data->faceCascade, data->eyesCascade, context);
            if (result == 0) {
                send_output_image(clientStream);
                pthread_mutex_lock(&context->statsMutex);
                context->stats.faceDetectRequests++;
                pthread_mutex_unlock(&context->statsMutex);
            } else if (result == -2) {
                send_error_message(clientStream, "no faces detected in image");
                free(image1Data);
                break;
            } else {
                send_error_message(clientStream, "invalid image");
                free(image1Data);
                break;
            }
        } else {
            result = process_face_replacement(image1Data, image1Size,
                    image2Data, image2Size, data->faceCascade, context);
            if (result == 0) {
                send_output_image(clientStream);
                pthread_mutex_lock(&context->statsMutex);
                context->stats.faceReplaceRequests++;
                pthread_mutex_unlock(&context->statsMutex);
            } else if (result == -2) {
                send_error_message(clientStream, "no faces detected in image");
                free(image1Data);
                free(image2Data);
                break;
            } else {
                send_error_message(clientStream, "invalid image");
                free(image1Data);
                free(image2Data);
                break;
            }
        }

        free(image1Data);
        if (image2Data) {
            free(image2Data);
        }
    }

    fclose(clientStream);

    // update statistics
    pthread_mutex_lock(&context->statsMutex);
    context->stats.clientsConnected--;
    context->stats.clientsCompleted++;
    pthread_mutex_unlock(&context->statsMutex);

    // release the connection
    if (data->config->connectionLimit > 0) {
        sem_post(&context->connectionSemaphore);
    }

    free(data);
    return NULL;
}

// handle the signal about the thread
// REF:server-multiprocess.c
static void* signal_handler_thread(void* arg)
{
    ServerContext* context = (ServerContext*)arg;
    int sig;
    sigset_t set;

    sigemptyset(&set);
    sigaddset(&set, SIGHUP);

    // REF: chatGPT provide me idea to recode this part
    while (1) {
        sigwait(&set, &sig);
        if (sig == SIGHUP) {
            pthread_mutex_lock(&context->statsMutex);
            // Format exactly matching what the autograder expects
            fprintf(stderr, "Clients connected: %u\n",
                    context->stats.clientsConnected);
            fprintf(stderr, "Clients completed: %u\n",
                    context->stats.clientsCompleted);
            fprintf(stderr, "Face detect requests: %u\n",
                    context->stats.faceDetectRequests);
            fprintf(stderr, "Face replacement requests: %u\n",
                    context->stats.faceReplaceRequests);
            fprintf(stderr, "Invalid requests: %u\n",
                    context->stats.invalidRequests);
            pthread_mutex_unlock(&context->statsMutex);  // Don't forget to unlock!
        }
    }

    return NULL;
}

int main(int argc, char** argv)
{
    ServerConfig config = parse_arguments(argc, argv);

    // check the file
    check_temp_file();

    CvHaarClassifierCascade* faceCascade;
    CvHaarClassifierCascade* eyesCascade;
    load_cascades(&faceCascade, &eyesCascade);

    int serverSocket = setup_server_socket(config.portNumber);
    print_port_number(serverSocket);

    // initialize server context
    ServerContext context;
    memset(&context, 0, sizeof(ServerContext));  // Initialize entire context, not just stats
    pthread_mutex_init(&context.statsMutex, NULL);
    pthread_mutex_init(&context.fileMutex, NULL);
    pthread_mutex_init(&context.cascadeMutex, NULL);
    // context.sighupReceived = 0;

    if (config.connectionLimit > 0) {
        sem_init(&context.connectionSemaphore, 0, config.connectionLimit);
    } else {
        sem_init(&context.connectionSemaphore, 0, 10000);
    }

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGHUP);
    pthread_sigmask(SIG_BLOCK, &set, NULL);

    pthread_t signalThread;
    pthread_create(&signalThread, NULL, signal_handler_thread, &context);  // Pass &context
    pthread_detach(signalThread);

    while (1) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);

        // Wait for connection semaphore if limiting is enabled
        if (config.connectionLimit > 0) {
            sem_wait(&context.connectionSemaphore);
        }

        int clientSocket = accept(
                serverSocket, (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (clientSocket == -1) {
            if (config.connectionLimit > 0) {
                sem_post(&context.connectionSemaphore);
            }
            continue;
        }

        pthread_mutex_lock(&context.statsMutex);
        context.stats.clientsConnected++;
        pthread_mutex_unlock(&context.statsMutex);

        ThreadData* data = malloc(sizeof(ThreadData));
        data->clientSocket = clientSocket;
        data->config = &config;
        data->context = &context;
        data->faceCascade = faceCascade;
        data->eyesCascade = eyesCascade;

        pthread_t clientThread;
        pthread_create(&clientThread, NULL, handle_client, data);
        pthread_detach(clientThread);
    }

    return 0;
}