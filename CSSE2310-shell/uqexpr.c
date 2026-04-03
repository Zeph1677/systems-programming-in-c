#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <tinyexpr.h>
#include <math.h>

//define max
#define REGULAR_VAR 0
#define LOOP_VAR 1

//define exit code
#define EXIT_SUCCESS 0
#define EXIT_INVALID_VARIABLE 3
#define EXIT_USAGE_ERROR 4
#define EXIT_FILE_ERROR 8
#define EXIT_DUPLICATE_VARIABLE 14

#define DEFAULT_SIGFIGS 3
#define MAX_VAR_LENGTH 22

//difine struct
typedef struct
{
    char *name;
    double value;
    int is_loop;
    double start;
    double increment;
    double end;
} Var;

//define global variable
typedef struct
{
    Var *Vvar;
    int var_Count;
    int sigfigs;
    char *inptfileN;
    FILE *inptfile;
} GlobalInfo;

// REF: chatGPT provide the function name suggestion
void printUsageAndExit(void);
void check_openFile(GlobalInfo *state);
void checkVarValidity(char *varString, int type);

void checkVarDuplicates(GlobalInfo *state);
void freeMemory(GlobalInfo *state);
bool isValidVarName(char *name);
Var *findvar(GlobalInfo *state, char *name);
void add_var(GlobalInfo *state, char *name, double value, int is_loop,
            double start, double increment, double end);

void processDef(GlobalInfo *state, char *defString);
void processLoop(GlobalInfo *state, char *loopableString);

void prtStartup(GlobalInfo *state);
void readAndprocess(GlobalInfo *state);

void process_express(GlobalInfo *state, char *line);
void process_assign(GlobalInfo *state, char *line);
void processPrtComm(GlobalInfo *state);
void processRangeComm(GlobalInfo *state, char *command);
void processLoopComm(GlobalInfo *state, char *command);

bool isComm(char *line, char *command);
void bindVariables(GlobalInfo *state, te_variable *teVars);

//REF: chatGPT provides commite in main function
int main(int argc, char *argv[])
{
    GlobalInfo state;
    state.Vvar = NULL;
    state.var_Count = 0;
    state.sigfigs = DEFAULT_SIGFIGS;
    state.inptfileN = NULL;
    state.inptfile = NULL;

    argc--;
    argv++;

    for (int i = 0; i < argc; i++)
    {
        //REF:github copliot fix the '\0' problem 
        if (argv[i][0] == '\0') {
            // Handle empty argument case
            printUsageAndExit();
        }

        if (strcmp(argv[i], "--sigfigs") == 0)
        {
            if (state.sigfigs != DEFAULT_SIGFIGS)
            {
                printUsageAndExit();
            }

            if (i + 1 >= argc || argv[i + 1][0] == '\0')
            {
                printUsageAndExit();
            }

            char *sigfigsArg = argv[++i];
            if (strlen(sigfigsArg) != 1 || sigfigsArg[0] < '2' || sigfigsArg[0] > '8')
            {
                printUsageAndExit();
            }
            state.sigfigs = sigfigsArg[0] - '0';
        }
        else if (strcmp(argv[i], "--def") == 0)
        {
            if (i + 1 >= argc || argv[i + 1][0] == '\0')
            {
                printUsageAndExit();
            }
            processDef(&state, argv[++i]);
        }
        else if (strcmp(argv[i], "--loopable") == 0)
        {
            if (i + 1 >= argc || argv[i + 1][0] == '\0')
            {
                printUsageAndExit();
            }
            processLoop(&state, argv[++i]);
        }
        else if (state.inptfileN == NULL &&
                     (argv[i][0] != '-' || (argv[i][0] == '-' && argv[i][1] != '-')) ||
                 (argv[i][0] == '.' && argv[i][1] == '/' &&
                  argv[i][2] == '-' && argv[i][3] == '-'))
        {
            state.inptfileN = strdup(argv[i]);

            if (i != argc - 1)
            {
                printUsageAndExit();
            }
        }
        else
        {
            printUsageAndExit();
        }
    }

    //check file and var
    check_openFile(&state);
    checkVarDuplicates(&state);

    prtStartup(&state);
    readAndprocess(&state);

    freeMemory(&state);
    return EXIT_SUCCESS;
}

void printUsageAndExit(void)
{
    fprintf(stderr, "Usage: ./uqexpr [--sigfigs 2..8] [--loopable string] "
                    "[--def string] [inputfilename]\n");
    exit(EXIT_USAGE_ERROR);
}

void check_openFile(GlobalInfo *state)
{
    if (state->inptfileN != NULL)
    {
        state->inptfile = fopen(state->inptfileN, "r");
        if (state->inptfile == NULL)
        {
            fprintf(stderr, "uqexpr: unable to open file \"%s\" for reading\n",
                    state->inptfileN);
            freeMemory(state);
            exit(EXIT_FILE_ERROR);
        }
    }
}


//REF: chatGPT remark this function
void checkVarValidity(char *varString, int type)
{
    if (varString == NULL || varString[0] == '\0')
    {
        fprintf(stderr, "uqexpr: one or more variables are invalid\n");
        exit(EXIT_INVALID_VARIABLE);
    }

    if (type == REGULAR_VAR)
    {
        char *equals = strchr(varString, '=');
        if (equals == NULL)
        {
            fprintf(stderr, "uqexpr: one or more variables are invalid\n");
            exit(EXIT_INVALID_VARIABLE);
        }

        char *name = strndup(varString, equals - varString);
        bool valid = isValidVarName(name);
        free(name);

        if (!valid)
        {
            fprintf(stderr, "uqexpr: one or more variables are invalid\n");
            exit(EXIT_INVALID_VARIABLE);
        }

        char *value = equals + 1;
        char *endptr;
        strtod(value, &endptr);
        if (*endptr != '\0')
        {
            fprintf(stderr, "uqexpr: one or more variables are invalid\n");
            exit(EXIT_INVALID_VARIABLE);
        }
    }
    else if (type == LOOP_VAR)
    {
        char *copy = strdup(varString);
        char *token = strtok(copy, ",");
        int count = 0;

        if (token == NULL || !isValidVarName(token))
        {
            free(copy);
            fprintf(stderr, "uqexpr: one or more variables are invalid\n");
            exit(EXIT_INVALID_VARIABLE);
        }

        double values[3];
        for (int i = 0; i < 3; i++)
        {
            token = strtok(NULL, ",");
            if (token == NULL)
            {
                free(copy);
                fprintf(stderr, "uqexpr: one or more variables are invalid\n");
                exit(EXIT_INVALID_VARIABLE);
            }

            char *endptr;
            values[i] = strtod(token, &endptr);
            if (*endptr != '\0')
            {
                free(copy);
                fprintf(stderr, "uqexpr: one or more variables are invalid\n");
                exit(EXIT_INVALID_VARIABLE);
            }
            count++;
        }

        if (strtok(NULL, ",") != NULL)
        {
            free(copy);
            fprintf(stderr, "uqexpr: one or more variables are invalid\n");
            exit(EXIT_INVALID_VARIABLE);
        }

        double start = values[0];
        double increment = values[1];
        double end = values[2];

        if (increment == 0)
        {
            free(copy);
            fprintf(stderr, "uqexpr: one or more variables are invalid\n");
            exit(EXIT_INVALID_VARIABLE);
        }

        if (start != end)
        {
            if ((start < end && increment < 0) || (start > end && increment > 0))
            {
                free(copy);
                fprintf(stderr, "uqexpr: one or more variables are invalid\n");
                exit(EXIT_INVALID_VARIABLE);
            }
        }

        free(copy);
    }
}

void checkVarDuplicates(GlobalInfo *state)
{
    for (int i = 0; i < state->var_Count; i++)
    {
        for (int j = i + 1; j < state->var_Count; j++)
        {
            if (strcmp(state->Vvar[i].name, state->Vvar[j].name) == 0)
            {
                fprintf(stderr, "uqexpr: one or more variables are duplicated\n");
                freeMemory(state);
                exit(EXIT_DUPLICATE_VARIABLE);
            }
        }
    }
}

//REF: chatGPT remark this function
void freeMemory(GlobalInfo *state)
{
    for (int i = 0; i < state->var_Count; i++)
    {
        free(state->Vvar[i].name);
    }
    free(state->Vvar);

    free(state->inptfileN);

    if (state->inptfile != NULL)
    {
        fclose(state->inptfile);
    }
}

bool isValidVarName(char *name)
{
    if (name == NULL || name[0] == '\0')
    {
        return false;
    }

    size_t len = strlen(name);
    if (len < 1 || len > MAX_VAR_LENGTH)
    {
        return false;
    }

    for (size_t i = 0; i < len; i++)
    {
        if (!isalpha(name[i]))
        {
            return false;
        }
    }

    return true;
}

Var *findvar(GlobalInfo *state, char *name)
{
    for (int i = 0; i < state->var_Count; i++)
    {
        if (strcmp(state->Vvar[i].name, name) == 0)
        {
            return &state->Vvar[i];
        }
    }
    return NULL;
}

void add_var(GlobalInfo *state, char *name, double value, int is_loop,
            double start, double increment, double end)
{
    Var *var = findvar(state, name);

    if (var != NULL)
    {
        var->value = value;
        if (is_loop == LOOP_VAR)
        {
            var->is_loop = LOOP_VAR;
            var->start = start;
            var->increment = increment;
            var->end = end;
        }
    }
    else
    {
        state->Vvar = realloc(state->Vvar,
                                   (state->var_Count + 1) * sizeof(Var));
        if (state->Vvar == NULL)
        {
            fprintf(stderr, "Memory allocation error\n");
            exit(EXIT_FAILURE);
        }

        state->Vvar[state->var_Count].name = strdup(name);
        state->Vvar[state->var_Count].value = value;
        state->Vvar[state->var_Count].is_loop = is_loop;

        if (is_loop == LOOP_VAR)
        {
            state->Vvar[state->var_Count].start = start;
            state->Vvar[state->var_Count].increment = increment;
            state->Vvar[state->var_Count].end = end;
        }

        state->var_Count++;
    }
}

void processDef(GlobalInfo *state, char *defString)
{
    checkVarValidity(defString, REGULAR_VAR);
    char *equalsPos = strchr(defString, '=');
    char *name = strndup(defString, equalsPos - defString);
    char *valueStr = equalsPos + 1;
    double value = strtod(valueStr, NULL);
    add_var(state, name, value, REGULAR_VAR, 0.0, 0.0, 0.0);
    free(name);
}

void processLoop(GlobalInfo *state, char *loopableString)
{
    checkVarValidity(loopableString, LOOP_VAR);
    char *copy = strdup(loopableString);
    char *token = strtok(copy, ",");
    char *name = strdup(token);
    token = strtok(NULL, ",");
    double start = strtod(token, NULL);
    token = strtok(NULL, ",");
    double increment = strtod(token, NULL);
    token = strtok(NULL, ",");
    double end = strtod(token, NULL);
    add_var(state, name, start, LOOP_VAR, start, increment, end);

    free(name);
    free(copy);
}

//REF: chatGPT remark this function
void prtStartup(GlobalInfo *state)
{
    printf("Welcome to uqexpr.\n");
    printf("This program was written by s4910970.\n");

    if (state->var_Count > 0)
    {
        int regularVarsFound = 0;

        for (int i = 0; i < state->var_Count; i++)
        {
            if (state->Vvar[i].is_loop == REGULAR_VAR)
            {
                regularVarsFound++;
            }
        }

        if (regularVarsFound > 0)
        {
            printf("Variables:\n");
            for (int i = 0; i < state->var_Count; i++)
            {
                if (state->Vvar[i].is_loop == REGULAR_VAR)
                {
                    printf("%s = %.*g\n", state->Vvar[i].name,
                           state->sigfigs, state->Vvar[i].value);
                }
            }
        }
        else
        {
            printf("No variables were found.\n");
        }

        int loopVarsFound = 0;
        for (int i = 0; i < state->var_Count; i++)
        {
            if (state->Vvar[i].is_loop == LOOP_VAR)
            {
                loopVarsFound++;
            }
        }
        if (loopVarsFound > 0)
        {
            printf("Loop variables:\n");
            for (int i = 0; i < state->var_Count; i++)
            {
                if (state->Vvar[i].is_loop == LOOP_VAR)
                {
                    printf("%s = %.*g (%.*g, %.*g, %.*g)\n", state->Vvar[i].name,
                           state->sigfigs, state->Vvar[i].value,
                           state->sigfigs, state->Vvar[i].start,
                           state->sigfigs, state->Vvar[i].increment,
                           state->sigfigs, state->Vvar[i].end);
                }
            }
        }
        else
        {
            printf("No loop variables were identified.\n");
        }
    }
    else
    {
        printf("No variables were found.\n");
        printf("No loop variables were identified.\n");
    }
    if (state->inptfileN == NULL)
    {
        printf("Submit your expressions and assignment operations to be evaluated.\n");
    }
}

void readAndprocess(GlobalInfo *state)
{
    FILE *input = (state->inptfile != NULL) ? state->inptfile : stdin;
    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    while ((read = getline(&line, &len, input)) != -1)
    {
        if (read > 0 && line[read - 1] == '\n')
        {
            line[read - 1] = '\0';
        }

        if (line[0] == '\0' || line[0] == '#')
        {
            continue;
        }

        if (isComm(line, "@print"))
        {
            processPrtComm(state);
        }
        else if (strncmp(line, "@range ", 7) == 0)
        {
            processRangeComm(state, line + 7);
        }
        else if (strncmp(line, "@loop ", 6) == 0)
        {
            processLoopComm(state, line + 6);
        }
        else
        {
            char *equals = strchr(line, '=');
            if (equals != NULL)
            {
                process_assign(state, line);
            }
            else
            {
                process_express(state, line);
            }
        }
    }

    free(line);

    
        printf("Thank you for using uqexpr.\n");
    
}

void process_express(GlobalInfo *state, char *line)
{
    te_variable *teVars = malloc(state->var_Count * sizeof(te_variable));
    bindVariables(state, teVars);

    int errPos;
    te_expr *expr = te_compile(line, teVars, state->var_Count, &errPos);

    if (expr)
    {
        double result = te_eval(expr);
        printf("Result = %.*g\n", state->sigfigs, result);

        te_free(expr);
    }
    else
    {
        fprintf(stderr, "Error in command, expression or assignment operation\n");
    }

    free(teVars);
}

void process_assign(GlobalInfo *state, char *line)
{
    char *equals = strchr(line, '=');
    if (equals == NULL)
    {
        fprintf(stderr, "Error in command, expression or assignment operation\n");
        return;
    }

    char *lhs = strndup(line, equals - line);
    char *rhs = equals + 1;

    char *trimmed = lhs;
    while (*trimmed && isspace(*trimmed))
    {
        trimmed++;
    }

    char *end = trimmed + strlen(trimmed) - 1;
    while (end > trimmed && isspace(*end))
    {
        *end = '\0';
        end--;
    }

    if (!isValidVarName(trimmed))
    {
        fprintf(stderr, "Error in command, expression or assignment operation\n");
        free(lhs);
        return;
    }

    te_variable *teVars = malloc(state->var_Count * sizeof(te_variable));
    bindVariables(state, teVars);

    int errPos;
    te_expr *expr = te_compile(rhs, teVars, state->var_Count, &errPos);

    if (expr)
    {
        double result = te_eval(expr);

        add_var(state, trimmed, result, REGULAR_VAR, 0.0, 0.0, 0.0);

        printf("%s = %.*g\n", trimmed, state->sigfigs, result);

        te_free(expr);
    }
    else
    {
        fprintf(stderr, "Error in command, expression or assignment operation\n");
    }

    free(lhs);
    free(teVars);
}

void processPrtComm(GlobalInfo *state)
{
    int regularVarsFound = 0;

    for (int i = 0; i < state->var_Count; i++)
    {
        if (state->Vvar[i].is_loop == REGULAR_VAR)
        {
            regularVarsFound++;
        }
    }

    if (regularVarsFound > 0)
    {
        printf("Variables:\n");
        for (int i = 0; i < state->var_Count; i++)
        {
            if (state->Vvar[i].is_loop == REGULAR_VAR)
            {
                printf("%s = %.*g\n", state->Vvar[i].name,
                       state->sigfigs, state->Vvar[i].value);
            }
        }
    }
    else
    {
        printf("No variables were found.\n");
    }

    int loopVarsFound = 0;

    for (int i = 0; i < state->var_Count; i++)
    {
        if (state->Vvar[i].is_loop == LOOP_VAR)
        {
            loopVarsFound++;
        }
    }

    if (loopVarsFound > 0)
    {
        printf("Loop variables:\n");
        for (int i = 0; i < state->var_Count; i++)
        {
            if (state->Vvar[i].is_loop == LOOP_VAR)
            {
                printf("%s = %.*g (%.*g, %.*g, %.*g)\n", state->Vvar[i].name,
                       state->sigfigs, state->Vvar[i].value,
                       state->sigfigs, state->Vvar[i].start,
                       state->sigfigs, state->Vvar[i].increment,
                       state->sigfigs, state->Vvar[i].end);
            }
        }
    }
    else
    {
        printf("No loop variables were identified.\n");
    }
}

//REF: chatGPT remark this function
void processRangeComm(GlobalInfo *state, char *command)
{
    checkVarValidity(command, LOOP_VAR);

    char *copy = strdup(command);
    char *token = strtok(copy, ",");
    char *name = strdup(token);

    token = strtok(NULL, ",");
    double start = strtod(token, NULL);

    token = strtok(NULL, ",");
    double increment = strtod(token, NULL);

    token = strtok(NULL, ",");
    double end = strtod(token, NULL);

    add_var(state, name, start, LOOP_VAR, start, increment, end);

    printf("%s = %.*g (%.*g, %.*g, %.*g)\n", name,
           state->sigfigs, start,
           state->sigfigs, start,
           state->sigfigs, increment,
           state->sigfigs, end);

    free(name);
    free(copy);
}

void processLoopComm(GlobalInfo *state, char *command)
{
    char *space = strchr(command, ' ');
    if (space == NULL)
    {
        fprintf(stderr, "Error in command, expression or assignment operation\n");
        return;
    }

    char *varName = strndup(command, space - command);
    char *expr = space + 1;

    Var *loopVar = findvar(state, varName);
    if (loopVar == NULL || loopVar->is_loop != LOOP_VAR)
    {
        fprintf(stderr, "Error in command, expression or assignment operation\n");
        free(varName);
        return;
    }

    double currentValue = loopVar->start;
    loopVar->value = currentValue;

    bool increasing = loopVar->increment > 0;

    while ((increasing && currentValue <= loopVar->end) ||
           (!increasing && currentValue >= loopVar->end))
    {
        char *equals = strchr(expr, '=');
        if (equals != NULL)
        {
            char *assignCopy = strdup(expr);
            process_assign(state, assignCopy);
            free(assignCopy);

            printf(" when %s = %.*g\n", varName, state->sigfigs, currentValue);
        }
        else
        {
            te_variable *teVars = malloc(state->var_Count * sizeof(te_variable));
            bindVariables(state, teVars);

            int errPos;
            te_expr *expression = te_compile(expr, teVars, state->var_Count, &errPos);

            if (expression)
            {
                double result = te_eval(expression);
                printf("Result = %.*g when %s = %.*g\n",
                       state->sigfigs, result,
                       varName, state->sigfigs, currentValue);

                te_free(expression);
            }
            else
            {
                fprintf(stderr, "Error in command, expression or assignment operation\n");
                free(varName);
                free(teVars);
                return;
            }

            free(teVars);
        }

        currentValue += loopVar->increment;
        loopVar->value = currentValue;

        //REF: Github copilot fix the task11.5
        // Ensure the loop stops correctly for backward counting
        if ((!increasing && currentValue < loopVar->end) ||
            (increasing && currentValue > loopVar->end))
        {
            break;
        }
    }

    free(varName);
}

bool isComm(char *line, char *command)
{
    return strcmp(line, command) == 0;
}

void bindVariables(GlobalInfo *state, te_variable *teVars)
{
    for (int i = 0; i < state->var_Count; i++)
    {
        teVars[i].name = state->Vvar[i].name;
        teVars[i].address = &(state->Vvar[i].value);
        teVars[i].type = TE_VARIABLE;
        teVars[i].context = NULL;
    }
}
