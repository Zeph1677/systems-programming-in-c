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
#include <opencv2/imgcodecs/imgcodecs_c.h>
#include <opencv2/imgproc/imgproc_c.h>
#include <opencv2/objdetect/objdetect_c.h>
#include "protocol.h"

/* Exit codes */
#define EXIT_USAGE 7
#define EXIT_PORT_FAIL 5
#define EXIT_IMAGE_FILE 11
#define EXIT_CASCADE_FAIL 17

/* OpenCV parameters */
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

/* File paths */
static const char* const faceCascadeFilename = 
    "/local/courses/csse2310/resources/a4/haarcascade_frontalface_alt2.xml";
static const char* const eyesCascadeFilename = 
    "/local/courses/csse2310/resources/a4/haarcascade_eye_tree_eyeglasses.xml";
static const char* const tempImageFile = "/tmp/imagefile.jpg";
static const char* const responseFilename = 
    "/local/courses/csse2310/resources/a4/responsefile";

/* Server configuration */
typedef struct {
    unsigned int connectionLimit;
    uint32_t maxSize;
    char* portNumber;
} ServerConfig;

/* Statistics structure */
typedef struct {
    unsigned int clientsConnected;
    unsigned int clientsCompleted;
    unsigned int faceDetectRequests;
    unsigned int faceReplaceRequests;
    unsigned int invalidRequests;
} ServerStats;

/* Thread data structure */
typedef struct {
    int clientSocket;
    ServerConfig* config;
    CvHaarClassifierCascade* faceCascade;
    CvHaarClassifierCascade* eyesCascade;
} ThreadData;

/* Global variables for signal handling and synchronization */
static ServerStats stats;
static pthread_mutex_t statsMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t fileMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t cascadeMutex = PTHREAD_MUTEX_INITIALIZER;
static sem_t connectionSemaphore;
static volatile sig_atomic_t sighupReceived = 0;

/* Print usage and exit */
static void print_usage_and_exit(void) {
    fprintf(stderr, "Usage: ./uqfacedetect connectionlimit maxsize "
            "[portnumber]\n");
    exit(EXIT_USAGE);
}

/* Parse command line arguments */
static ServerConfig parse_arguments(int argc, char** argv) {
    ServerConfig config;
    memset(&config, 0, sizeof(config));
    
    if (argc < 3 || argc > 4) {
        print_usage_and_exit();
    }
    
    /* Parse connection limit */
    char* endptr;
    long limit = strtol(argv[1], &endptr, 10);
    if (*endptr != '\0' || limit < 0 || limit > 10000 || 
        strlen(argv[1]) == 0) {
        print_usage_and_exit();
    }
    config.connectionLimit = (unsigned int)limit;
    
    /* Parse max size */
    unsigned long maxSize = strtoul(argv[2], &endptr, 10);
    if (*endptr != '\0' || strlen(argv[2]) == 0) {
        print_usage_and_exit();
    }
    config.maxSize = (uint32_t)maxSize;
    if (config.maxSize == 0) {
        config.maxSize = UINT32_MAX;
    }
    
    /* Parse port number if provided */
    if (argc == 4) {
        if (strlen(argv[3]) == 0) {
            print_usage_and_exit();
        }
        config.portNumber = argv[3];
    }
    
    return config;
}

/* Check temporary image file */
static void check_temp_file(void) {
    FILE* file = fopen(tempImageFile, "wb");
    if (!file) {
        fprintf(stderr, "uqfacedetect: cannot open image file for writing\n");
        exit(EXIT_IMAGE_FILE);
    }
    fclose(file);
}

/* Load cascade classifiers */
static void load_cascades(CvHaarClassifierCascade** faceCascade,
                          CvHaarClassifierCascade** eyesCascade) {
    *faceCascade = (CvHaarClassifierCascade*)cvLoad(faceCascadeFilename, 
                                                    NULL, NULL, NULL);
    *eyesCascade = (CvHaarClassifierCascade*)cvLoad(eyesCascadeFilename, 
                                                    NULL, NULL, NULL);
    
    if (!*faceCascade || !*eyesCascade) {
        fprintf(stderr, "uqfacedetect: unable to load a cascade classifier\n");
        exit(EXIT_CASCADE_FAIL);
    }
}

/* Set up server socket */
static int setup_server_socket(const char* port) {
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
    
    /* Try to bind */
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

/* Get and print port number */
static void print_port_number(int sockfd) {
    struct sockaddr_in addr;
    socklen_t addrLen = sizeof(addr);
    
    if (getsockname(sockfd, (struct sockaddr*)&addr, &addrLen) == 0) {
        fprintf(stderr, "%d\n", ntohs(addr.sin_port));
        fflush(stderr);
    }
}

/* Send response file for bad requests */
static void send_response_file(FILE* clientStream) {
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

/* Process face detection */
static int process_face_detection(unsigned char* imageData, uint32_t imageSize,
                                  CvHaarClassifierCascade* faceCascade,
                                  CvHaarClassifierCascade* eyesCascade) {
    pthread_mutex_lock(&fileMutex);
    
    /* Save image to file */
    FILE* file = fopen(tempImageFile, "wb");
    if (!file) {
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    
    if (fwrite(imageData, 1, imageSize, file) != imageSize) {
        fclose(file);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    fclose(file);
    
    pthread_mutex_lock(&cascadeMutex);
    
    /* Load image */
    IplImage* frame = cvLoadImage(tempImageFile, CV_LOAD_IMAGE_COLOR);
    if (!frame) {
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    
    /* Convert to grayscale */
    IplImage* frameGray = cvCreateImage(cvGetSize(frame), IPL_DEPTH_8U, 1);
    cvCvtColor(frame, frameGray, CV_BGR2GRAY);
    cvEqualizeHist(frameGray, frameGray);
    
    /* Create memory storage */
    CvMemStorage* storage = cvCreateMemStorage(0);
    cvClearMemStorage(storage);
    
    /* Detect faces */
    CvSeq* faces = cvHaarDetectObjects(frameGray, faceCascade, storage,
                                       haarScaleFactor, haarMinNeighbours, 
                                       haarFlags,
                                       cvSize(haarMinSize, haarMinSize),
                                       cvSize(haarMaxSize, haarMaxSize));
    
    if (faces->total == 0) {
        cvReleaseImage(&frame);
        cvReleaseImage(&frameGray);
        cvReleaseMemStorage(&storage);
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -2;  /* No faces detected */
    }
    
    /* Draw ellipses around faces and circles around eyes */
    for (int i = 0; i < faces->total; i++) {
        CvRect* face = (CvRect*)cvGetSeqElem(faces, i);
        CvPoint center = {face->x + face->width / 2, 
                          face->y + face->height / 2};
        const CvScalar magenta = cvScalar(255, 0, 255, 0);
        const CvScalar blue = cvScalar(255, 0, 0, 0);
        
        cvEllipse(frame, center, cvSize(face->width / 2, face->height / 2), 0,
                  ellipseStartAngle, ellipseEndAngle, magenta, lineThickness,
                  lineType, shift);
        
        /* Create ROI for eye detection */
        IplImage* faceROI = cvCreateImage(cvGetSize(frameGray), 
                                          IPL_DEPTH_8U, 1);
        cvCopy(frameGray, faceROI, NULL);
        cvSetImageROI(faceROI, *face);
        
        CvMemStorage* eyeStorage = cvCreateMemStorage(0);
        cvClearMemStorage(eyeStorage);
        
        CvSeq* eyes = cvHaarDetectObjects(faceROI, eyesCascade, eyeStorage,
                                          haarScaleFactor, haarMinNeighbours,
                                          haarFlags,
                                          cvSize(haarMinSize, haarMinSize),
                                          cvSize(haarMaxSize, haarMaxSize));
        
        if (eyes->total == 2) {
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
    
    /* Save processed image */
    cvSaveImage(tempImageFile, frame, 0);
    
    cvReleaseImage(&frame);
    cvReleaseImage(&frameGray);
    cvReleaseMemStorage(&storage);
    
    pthread_mutex_unlock(&cascadeMutex);
    pthread_mutex_unlock(&fileMutex);
    
    return 0;
}

/* Process face replacement */
static int process_face_replacement(unsigned char* detectData, 
                                    uint32_t detectSize,
                                    unsigned char* replaceData,
                                    uint32_t replaceSize,
                                    CvHaarClassifierCascade* faceCascade) {
    pthread_mutex_lock(&fileMutex);
    
    /* Save detect image to file */
    FILE* file = fopen(tempImageFile, "wb");
    if (!file) {
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    
    if (fwrite(detectData, 1, detectSize, file) != detectSize) {
        fclose(file);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    fclose(file);
    
    pthread_mutex_lock(&cascadeMutex);
    
    /* Load detect image */
    IplImage* frame = cvLoadImage(tempImageFile, CV_LOAD_IMAGE_COLOR);
    if (!frame) {
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    
    /* Save replace image to file */
    file = fopen(tempImageFile, "wb");
    if (!file) {
        cvReleaseImage(&frame);
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    
    if (fwrite(replaceData, 1, replaceSize, file) != replaceSize) {
        fclose(file);
        cvReleaseImage(&frame);
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    fclose(file);
    
    /* Load replace image */
    IplImage* replace = cvLoadImage(tempImageFile, CV_LOAD_IMAGE_UNCHANGED);
    if (!replace) {
        cvReleaseImage(&frame);
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -1;
    }
    
    /* Convert frame to grayscale for face detection */
    IplImage* frameGray = cvCreateImage(cvGetSize(frame), IPL_DEPTH_8U, 1);
    cvCvtColor(frame, frameGray, CV_BGR2GRAY);
    cvEqualizeHist(frameGray, frameGray);
    
    /* Create memory storage */
    CvMemStorage* storage = cvCreateMemStorage(0);
    cvClearMemStorage(storage);
    
    /* Detect faces */
    CvSeq* faces = cvHaarDetectObjects(frameGray, faceCascade, storage,
                                       haarScaleFactor, haarMinNeighbours,
                                       haarFlags,
                                       cvSize(haarMinSize, haarMinSize),
                                       cvSize(haarMaxSize, haarMaxSize));
    
    if (faces->total == 0) {
        cvReleaseImage(&frame);
        cvReleaseImage(&replace);
        cvReleaseImage(&frameGray);
        cvReleaseMemStorage(&storage);
        pthread_mutex_unlock(&cascadeMutex);
        pthread_mutex_unlock(&fileMutex);
        return -2;  /* No faces detected */
    }
    
    /* Replace faces */
    for (int i = 0; i < faces->total; i++) {
        CvRect* face = (CvRect*)cvGetSeqElem(faces, i);
        IplImage* resized = cvCreateImage(cvSize(face->width, face->height),
                                          IPL_DEPTH_8U, replace->nChannels);
        
        cvResize(replace, resized, CV_INTER_AREA);
        
        char* frameData = frame->imageData;
        char* faceData = resized->imageData;
        
        /* Replace pixels */
        for (int y = 0; y < face->height; y++) {
            for (int x = 0; x < face->width; x++) {
                int faceIndex = (resized->widthStep * y) + 
                                (x * resized->nChannels);
                
                if ((resized->nChannels == bgraChannels) &&
                    (faceData[faceIndex + alphaIndex] == 0)) {
                    continue;  /* Skip transparent pixels */
                }
                
                int frameIndex = (frame->widthStep * (face->y + y)) +
                                 ((face->x + x) * frame->nChannels);
                frameData[frameIndex + 0] = faceData[faceIndex + 0];
                frameData[frameIndex + 1] = faceData[faceIndex + 1];
                frameData[frameIndex + 2] = faceData[faceIndex + 2];
            }
        }
        
        cvReleaseImage(&resized);
    }
    
    /* Save processed image */
    cvSaveImage(tempImageFile, frame, 0);
    
    cvReleaseImage(&frame);
    cvReleaseImage(&replace);
    cvReleaseImage(&frameGray);
    cvReleaseMemStorage(&storage);
    
    pthread_mutex_unlock(&cascadeMutex);
    pthread_mutex_unlock(&fileMutex);
    
    return 0;
}

/* Send error message to client */
static void send_error_message(FILE* clientStream, const char* message) {
    ProtocolMessage response;
    memset(&response, 0, sizeof(response));
    
    response.prefix = PROTOCOL_PREFIX;
    response.operation = OP_ERROR_MESSAGE;
    response.image1Size = strlen(message);
    response.image1Data = (unsigned char*)strdup(message);
    
    send_message(clientStream, &response);
    free_message(&response);
}

/* Send output image to client */
static void send_output_image(FILE* clientStream) {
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

/* Handle client connection */
static void* handle_client(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    FILE* clientStream = fdopen(data->clientSocket, "r+b");
    
    if (!clientStream) {
        close(data->clientSocket);
        if (data->config->connectionLimit > 0) {
            sem_post(&connectionSemaphore);
        }
        pthread_mutex_lock(&statsMutex);
        stats.clientsConnected--;
        pthread_mutex_unlock(&statsMutex);
        free(data);
        return NULL;
    }
    
    while (1) {
        ProtocolMessage request;
        if (receive_message(clientStream, &request) != 0) {
            break;  /* Communication error or client disconnected */
        }
        
        /* Check prefix */
        if (request.prefix != PROTOCOL_PREFIX) {
            send_response_file(clientStream);
            pthread_mutex_lock(&statsMutex);
            stats.invalidRequests++;
            pthread_mutex_unlock(&statsMutex);
            free_message(&request);
            break;
        }
        
        /* Validate operation */
        if (request.operation != OP_FACE_DETECT && 
            request.operation != OP_FACE_REPLACE) {
            send_error_message(clientStream, "invalid operation type");
            free_message(&request);
            break;
        }
        
        /* Check image size limits */
        if (request.image1Size == 0) {
            send_error_message(clientStream, "image is 0 bytes");
            free_message(&request);
            break;
        }
        
        if (request.image1Size > data->config->maxSize ||
            (request.operation == OP_FACE_REPLACE && 
             request.image2Size > data->config->maxSize)) {
            send_error_message(clientStream, "image too large");
            free_message(&request);
            break;
        }
        
        /* Process request */
        int result;
        if (request.operation == OP_FACE_DETECT) {
            result = process_face_detection(request.image1Data, 
                                            request.image1Size,
                                            data->faceCascade, 
                                            data->eyesCascade);
            if (result == 0) {
                send_output_image(clientStream);
                pthread_mutex_lock(&statsMutex);
                stats.faceDetectRequests++;
                pthread_mutex_unlock(&statsMutex);
            } else if (result == -2) {
                send_error_message(clientStream, "no faces detected in image");
                free_message(&request);
                break;
            } else {
                send_error_message(clientStream, "invalid image");
                free_message(&request);
                break;
            }
        } else {  /* OP_FACE_REPLACE */
            if (request.image2Size == 0) {
                send_error_message(clientStream, "image is 0 bytes");
                free_message(&request);
                break;
            }
            
            result = process_face_replacement(request.image1Data,
                                              request.image1Size,
                                              request.image2Data,
                                              request.image2Size,
                                              data->faceCascade);
            if (result == 0) {
                send_output_image(clientStream);
                pthread_mutex_lock(&statsMutex);
                stats.faceReplaceRequests++;
                pthread_mutex_unlock(&statsMutex);
            } else if (result == -2) {
                send_error_message(clientStream, "no faces detected in image");
                free_message(&request);
                break;
            } else {
                send_error_message(clientStream, "invalid image");
                free_message(&request);
                break;
            }
        }
        
        free_message(&request);
    }
    
    fclose(clientStream);
    
    /* Update statistics */
    pthread_mutex_lock(&statsMutex);
    stats.clientsConnected--;
    stats.clientsCompleted++;
    pthread_mutex_unlock(&statsMutex);
    
    /* Release connection semaphore if limiting is enabled */
    if (data->config->connectionLimit > 0) {
        sem_post(&connectionSemaphore);
    }
    
    free(data);
    return NULL;
}

/* Signal handler thread */
static void* signal_handler_thread(void* arg) {
    (void)arg;  /* Suppress unused parameter warning */
    
    int sig;
    sigset_t set;
    
    sigemptyset(&set);
    sigaddset(&set, SIGHUP);
    
    while (1) {
        sigwait(&set, &sig);
        if (sig == SIGHUP) {
            pthread_mutex_lock(&statsMutex);
            fprintf(stderr, "Clients connected: %u\n", stats.clientsConnected);
            fprintf(stderr, "Clients completed: %u\n", stats.clientsCompleted);
            fprintf(stderr, "Face detect requests: %u\n", 
                    stats.faceDetectRequests);
            fprintf(stderr, "Face replacement requests: %u\n", 
                    stats.faceReplaceRequests);
            fprintf(stderr, "Invalid requests: %u\n", stats.invalidRequests);
            fflush(stderr);
            pthread_mutex_unlock(&statsMutex);
        }
    }
    
    return NULL;
}

int main(int argc, char** argv) {
    /* Parse arguments */
    ServerConfig config = parse_arguments(argc, argv);
    
    /* Check temporary file */
    check_temp_file();
    
    /* Load cascade classifiers */
    CvHaarClassifierCascade* faceCascade;
    CvHaarClassifierCascade* eyesCascade;
    load_cascades(&faceCascade, &eyesCascade);
    
    /* Set up server socket */
    int serverSocket = setup_server_socket(config.portNumber);
    print_port_number(serverSocket);
    
    /* Initialize connection semaphore if limiting is enabled */
    if (config.connectionLimit > 0) {
        sem_init(&connectionSemaphore, 0, config.connectionLimit);
    }
    
    /* Initialize statistics */
    memset(&stats, 0, sizeof(stats));
    
    /* Set up signal handling */
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGHUP);
    pthread_sigmask(SIG_BLOCK, &set, NULL);
    
    pthread_t signalThread;
    pthread_create(&signalThread, NULL, signal_handler_thread, NULL);
    pthread_detach(signalThread);
    
    /* Main server loop */
    while (1) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);
        
        /* Wait for connection semaphore if limiting is enabled */
        if (config.connectionLimit > 0) {
            sem_wait(&connectionSemaphore);
        }
        
        int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr,
                                  &clientAddrLen);
        if (clientSocket == -1) {
            if (config.connectionLimit > 0) {
                sem_post(&connectionSemaphore);
            }
            continue;
        }
        
        /* Update statistics */
        pthread_mutex_lock(&statsMutex);
        stats.clientsConnected++;
        pthread_mutex_unlock(&statsMutex);
        
        /* Create thread data */
        ThreadData* data = malloc(sizeof(ThreadData));
        data->clientSocket = clientSocket;
        data->config = &config;
        data->faceCascade = faceCascade;
        data->eyesCascade = eyesCascade;
        
        /* Create client thread */
        pthread_t clientThread;
        pthread_create(&clientThread, NULL, handle_client, data);
        pthread_detach(clientThread);
    }
    
    return 0;
}