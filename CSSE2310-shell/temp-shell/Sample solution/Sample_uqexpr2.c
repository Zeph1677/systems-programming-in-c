/* CSSE2310 2025 Semester One Assignment One
 *
 * Written by Eric Staykov
 * This version is personalised for s4910970 Zephyr JIANG
 */

// Header files to be included are below ///////////////////////////////////////

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tinyexpr.h>
#include <getopt.h> // Only needed if USE_GETOPT symbol is defined

// To build this program with the getopt version of command line processing,
// uncomment the following line (or add -DUSE_GETOPT to the gcc command line)
// #define USE_GETOPT

// Constant definitions are below //////////////////////////////////////////////

// Constant characters
const char fieldSeparator = ',';
const char equalsSign = '=';
const char commentSign = '#';
const char space = ' ';
const char nullTerminator = '\0';
const char newlineChar = '\n';

// Simple constant strings
const char* const newlineStr = "\n";
const char* const emptyString = "";
const char* const optionArgStart = "--";

// Commands that the user can execute
const char* const printCommand = "@print";
const char* const setLoopRangeCommand = "@range ";
const char* const executeLoopCommand = "@loop ";

// Print messages after evaluating expressions
const char* const resultMessage = "Result = ";
const char* const loopVarsMessage = " when ";

// Print messages of values with max significant figures format specifiers
const char* const varNameValue = "%s = %.*g";
const char* const justValue = "%.*g";
const char* const printCommandLoopVar = "%s = %.*g (%.*g, %.*g, %.*g)\n";

// Print messages to the user about variables
const char* const printCommandVarStart = "Variables:\n";
const char* const printCommandLoopStart = "Loop variables:\n";
const char* const noVarsMessage = "No variables were found.\n";
const char* const noLoopVarsMessage = "No loop variables were identified.\n";

// Startup message
const char* const welcomeMessage = "Welcome to uqexpr.\n"
                                   "This program was written by s4910970.\n";
const char* const welcomeLastLine = "Submit your expressions and assignment "
                                    "operations to be evaluated.\n";

// Invalid command, expression or assignment operation message
const char* const invalidMessage
        = "Error in command, expression or assignment operation\n";

// Command line option arguments
const char* const initArg = "--def";
const char* const loopArg = "--loopable";
const char* const sigFigsArg = "--sigfigs";

// Bounds of the --sigfigs argument and default value
const int minSigFigs = 2;
const int maxSigFigs = 8;
const int defaultSigFigs = 3;

// Variable name length bounds
const int minVarLength = 1;
const int maxVarLength = 22;

// Minimum possible length of an assignment operation string
const int assignOpMinLength = 3;

// Initial size of buffer when reading from input file or stdin
const int bufferLength = 32;

// Exit messages that result in program termination
const char* const okExitMessage = "Thank you for using uqexpr.\n";
const char* const usageErrorMessage
        = "Usage: ./uqexpr [--sigfigs 2..8] [--loopable string] [--def string] "
          "[inputfilename]\n";
const char* const fileErrorMessage
        = "uqexpr: unable to open file \"%s\" for reading\n";
const char* const invalidVariablesErrorMessage
        = "uqexpr: one or more variables are invalid\n";
const char* const duplicateVariablesErrorMessage
        = "uqexpr: one or more variables are duplicated\n";
const char* const exitUnknownStatusMessage = "uqexpr: unknown exit status\n";

// Enum definitions are below //////////////////////////////////////////////////

// This enum contains the program exit status codes
typedef enum {
    EXIT_OK_STATUS = 0,
    EXIT_USAGE_STATUS = 4,
    EXIT_INPUT_FILE_STATUS = 8,
    EXIT_INVALID_STATUS = 3,
    EXIT_DUPLICATE_STATUS = 14
} ExitStatus;

// This enum contains variable types
typedef enum { VAR_LOOP = 0, VAR_DEFINE = 1, VAR_UNKNOWN = 2 } VariableTypes;

// This enum contains loop variable fields
typedef enum {
    FIELD_VAR_NAME = 0,
    FIELD_START = 1,
    FIELD_INCREMENT = 2,
    FIELD_END = 3
} LoopFields;

#ifdef USE_GETOPT
// This enum contains our argument types - used for the getopt() version of
// command line argument parsing
typedef enum { INIT_ARG = 1, LOOP_ARG = 2, SIG_FIGS_ARG = 3 } ArgType;
#endif

// Struct definitions are below ////////////////////////////////////////////////

// This struct contains the parameters extracted from the command line
typedef struct {
    char** defineVars;
    int defineCount;
    char** loopVars;
    int loopCount;
    int sigFigs;
    char* inputFileName;
    FILE* inputFile;
} Arguments;

// This struct contains information about a variable
typedef struct Variable {
    char* name;
    double value;
    int type; // Can be a defined variable or loop variable or unknown
    double start;
    double end;
    double increment;
} Variable;

// This struct contains an array of variables and the number of variables
typedef struct {
    int numVars;
    Variable** variables;
} Variables;

// Function prototypes are below ///////////////////////////////////////////////

Arguments* init_arguments_struct(void);
Variable* init_variable_struct(VariableTypes type);
Variables* init_variables_struct(void);
Variables* duplicate_vars(Variables* vars);
Variables* add_var_to_vars_array(Variable* var, Variables* vars);
void free_variables_struct(Variables* vars);
void free_variable_struct(Variable* var);
void free_expr_and_left_right(te_expr* expr, char* exprLeft, char* exprRight);
Arguments* parse_command_line(int argc, char** argv);
void cleanup_and_exit(Variables* vars, Arguments* args, int exitStatus);
int increment_and_check_arg_count(
        int count, int argc, char** argv, Arguments* args);
void check_for_empty_string(char* toCheck, Arguments* args);
int validate_sig_figs(char* sigFigs, Arguments* args);
void open_expr_file(Arguments* args);
Variables* check_variables(Arguments* args);
char* get_substring(const char* string, int start, int end);
Variable* extract_loop_var_fields(char* loopFields);
Variable* extract_define_var_fields(char* defineFields);
bool validate_field(Variable* var, int fieldNum, double value);
bool check_repeated_var_names(Variables* vars);
void print_welcome_message(Variables* vars, Arguments* args);
void print_variables(Variables* vars, int varType, Arguments* args);
void print_loop_var(Variable* var, Arguments* args);
void get_check_exprs(Variables* vars, Arguments* args);
char* read_line(FILE* stream);
void set_loop_range(char* line, Variables* vars, Arguments* args);
void process_loop_command(char* line, Variables* vars, Arguments* args);
void process_expr(
        char* line, Variables* vars, Arguments* args, Variable* loopVar);
int count_occurences_char(char* string, char charToFind);
int location_of_first_char(char* string, char charToFind);
Variable* check_assignment_lhs(Variables* vars, char* toCheck);
Variable* find_and_create_new_variable(
        Variables* vars, char* toCheck, int length);
void execute_loop(
        Arguments* args, te_expr* expr, Variable* loopVar, Variable* defineVar);
void evaluate_expr_print_result(Arguments* args, te_expr* expr,
        Variable* loopVar, Variable* defineVar, double loopValue);

// Function definitions are below //////////////////////////////////////////////

/* main()
 * ---------------
 * Main function of the program. Parse the command line, check the specified
 * file and variables, print the startup message, process expressions and
 * assignment operations, and cleanup and exit.
 *
 * argc: number of command line arguments (including program name)
 * argv: array of command line argument strings (including program name)
 *
 * Returns: an integer representing the exit status of the program
 * Global variables modified: none
 * Errors: if any errors occur, print the relevant error message and exit
 * with the relevant status; otherwise, print the exit OK message and exit
 * with status OK
 */
int main(int argc, char** argv)
{
    Arguments* args = parse_command_line(argc, argv);
    open_expr_file(args);
    Variables* vars = check_variables(args);
    print_welcome_message(vars, args);
    get_check_exprs(vars, args);
    cleanup_and_exit(vars, args, EXIT_OK_STATUS);
}

/* init_arguments_struct()
 * ---------------
 * Initialise an Arguments struct with default values.
 *
 * Returns: pointer to the malloc'd struct
 * Global variables modified: none
 * Errors: none
 */
Arguments* init_arguments_struct(void)
{
    Arguments* args = malloc(sizeof(Arguments));
    args->defineVars = NULL;
    args->defineCount = 0;
    args->loopVars = NULL;
    args->loopCount = 0;
    args->sigFigs = defaultSigFigs;
    args->inputFileName = NULL;
    args->inputFile = NULL;
    return args;
}

/* init_variable_struct()
 * ---------------
 * Initialise a Variable struct with default values.
 *
 * Returns: pointer to the malloc'd struct
 * Global variables modified: none
 * Errors: none
 */
Variable* init_variable_struct(VariableTypes type)
{
    Variable* var = malloc(sizeof(Variable));
    var->name = NULL;
    var->value = 0;
    var->start = 0;
    var->end = 0;
    var->increment = 0;
    var->type = type;
    return var;
}

/* init_variables_struct()
 * ---------------
 * Initialise a Variables struct with default values.
 *
 * Returns: pointer to the malloc'd struct
 * Global variables modified: none
 * Errors: none
 */
Variables* init_variables_struct(void)
{
    Variables* vars = malloc(sizeof(Variables));
    vars->numVars = 0;
    vars->variables = NULL;
    return vars;
}

/* duplicate_vars()
 * ---------------
 * Duplicate a Variables struct. Create a new struct and Variable array with
 * the same number of elements and copy across the pointers to the variables
 * in the original array.
 *
 * vars: pointer to a Variables struct
 *
 * Returns: a pointer to a Variables struct containing the duplicated
 * array of variables or NULL if the input pointer is NULL
 * Global variables modified: none
 * Errors: none
 */
Variables* duplicate_vars(Variables* vars)
{
    if (!vars) {
        return NULL;
    }
    Variables* dupVars = init_variables_struct();
    dupVars->numVars = vars->numVars;
    dupVars->variables
            = (Variable**)malloc(sizeof(Variable**) * (vars->numVars));
    for (int i = 0; i < vars->numVars; i++) {
        dupVars->variables[i] = vars->variables[i];
    }
    return dupVars;
}

/* add_var_to_vars_array()
 * ---------------
 * Add a Variable struct pointer to a Variables struct array. If both are NULL,
 * return a new empty Variables struct. If the variable is NULL, return the
 * input Variables struct without modifying it. If the input Variables struct is
 * NULL, create a new struct and array. Extend the Variables struct array by one
 * and add the input variable to the array.
 *
 * var: pointer to a Variable struct - can be NULL
 * vars: pointer to a Variables struct - can be NULL
 *
 * Returns: a pointer to a Variables struct containing an
 * array of variables
 * Global variables modified: none
 * Errors: none
 */
Variables* add_var_to_vars_array(Variable* var, Variables* vars)
{
    if ((!var) && (!vars)) {
        return init_variables_struct();
    }
    if (!var) {
        return vars;
    }
    if (!vars) {
        vars = init_variables_struct();
    }
    vars->numVars++;
    vars->variables = (Variable**)realloc(
            (void*)vars->variables, sizeof(Variable*) * vars->numVars);
    vars->variables[vars->numVars - 1] = var;
    return vars;
}

/* free_variables_struct()
 * ---------------
 * Frees a Variables struct by iterating through the array of variables
 * and free'ing each element.
 *
 * vars: pointer to the Variables struct to be free'd. It is assumed that
 * vars->variables contains the number of elements vars->numVars is set to
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void free_variables_struct(Variables* vars)
{
    if (!vars) {
        return;
    }
    for (int i = 0; i < vars->numVars; i++) {
        if (vars->variables[i]) {
            free_variable_struct(vars->variables[i]);
        }
    }
    free((void*)(vars->variables));
    free(vars);
}

/* free_variable_struct()
 * ---------------
 * Frees a Variable struct by free'ing the name then the struct itself.
 *
 * var: pointer to the Variable struct to be free'd.
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void free_variable_struct(Variable* var)
{
    if (!var) {
        return;
    }
    free(var->name);
    free(var);
}

/* free_expr_and_left_right()
 * ---------------
 * Frees a te_expr expression and LHS and RHS strings of an assignment
 * operation.
 *
 * expr: expression to be free'd
 * exprLeft: LHS string to be free'd
 * exprRight: RHS string to be free'd
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void free_expr_and_left_right(te_expr* expr, char* exprLeft, char* exprRight)
{
    te_free(expr);
    free(exprLeft);
    free(exprRight);
}

#ifdef USE_GETOPT
// getopt() version of command line argument processing. Compile with
// -DUSE_GETOPT argument to gcc to include this code. There is a non-getopt()
// version of parse_command_line() below.

/* parse_command_line()
 * ---------------
 * Iterate over the command line arguments and check for valid option strings
 * and save their associated values. Detect whether an input filename was
 * provided.
 *
 * argc: number of command line arguments
 * argv: array of command line argument strings
 *
 * Returns: pointer to an Arguments struct containing parsed command line
 * information
 * Global variables modified: none
 * Errors: print a usage error message and exit if any command line arguments
 * are incorrect or there are too many command line arguments or an option
 * is set more than once
 * REF: Code here is based on example in the getopt(3) man page.
 * Note the "+ 2"s in the initialisation of longOptions are to skip
 * over the "--" part of the argument string constants defined above.
 * If you were only using getopt_long() then you would define the string
 * constants differently, i.e. without the "--" prefix.
 */
Arguments* parse_command_line(int argc, char** argv)
{
    struct option longOptions[]
            = {{initArg + 2, required_argument, NULL, INIT_ARG},
                    {loopArg + 2, required_argument, NULL, LOOP_ARG},
                    {sigFigsArg + 2, required_argument, NULL, SIG_FIGS_ARG},
                    {0, 0, 0, 0}}; // Last element should be all zeros
    int optionIndex = 0;
    Arguments* args = init_arguments_struct();
    bool sigFigSet = false;
    while (true) {
        // Get the next option argument. (":" prevents error message printing)
        // ("+" means we stop processing when we hit a non-option argument)
        int opt = getopt_long(argc, argv, "+:", longOptions, &optionIndex);
        if (opt == -1) { // Ran out of option arguments
            break;
        }
        if ((opt == INIT_ARG) && optarg) { // Got a def/init argument
            args->defineCount++;
            args->defineVars = (char**)realloc(
                    (void*)args->defineVars, sizeof(char*) * args->defineCount);
            args->defineVars[args->defineCount - 1] = optarg;
        } else if ((opt == LOOP_ARG) && optarg) { // Got a loop argument
            args->loopCount++;
            args->loopVars = (char**)realloc(
                    (void*)args->loopVars, sizeof(char*) * args->loopCount);
            args->loopVars[args->loopCount - 1] = optarg;
        } else if ((opt == SIG_FIGS_ARG) && optarg) { // Got a sigfigs argument
            if (sigFigSet) {
                cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
            }
            // Check the sigfigs argument is an integer and between bounds
            args->sigFigs = validate_sig_figs(optarg, args);
            sigFigSet = true;
        } else { // Unknown argument or no following option
            cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
        }
    }
    if ((argc - optind) < 1) { // If no command line arguments were provided
        return args; // Or no arguments left so return params struct pointer
    }
    if ((argc - optind) != 1) {
        // More than argument left - error because can only have one input file
        cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
    } else if (!strncmp(optionArgStart, argv[optind], strlen(optionArgStart))) {
        // Filename starts with "--" which is not allowed
        cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
    }
    args->inputFileName = argv[optind];
    return args;
}

#else
// Non getopt() version of command line argument processing

/* parse_command_line()
 * ---------------
 * Iterate over the command line arguments and check for valid option strings
 * and save their associated values. Detect whether an input filename was
 * provided.
 *
 * argc: number of command line arguments
 * argv: array of command line argument strings
 *
 * Returns: pointer to an Arguments struct containing parsed command line
 * information
 * Global variables modified: none
 * Errors: print a usage error message and exit if any command line arguments
 * are incorrect or there are too many command line arguments or an option
 * is set more than once
 */
Arguments* parse_command_line(int argc, char** argv)
{
    argv++; // get rid of the program name
    argc--; // decrement the number of arguments
    Arguments* args = init_arguments_struct();
    bool sigFigSet = false;
    for (int i = 0; i < argc; i++) { // Iterate over command line arguments
        check_for_empty_string(argv[i], args);
        if (!strcmp(argv[i], initArg)) { // Got the def/init argument
            i = increment_and_check_arg_count(i, argc, argv, args);
            args->defineCount++;
            args->defineVars = (char**)realloc(
                    (void*)args->defineVars, sizeof(char*) * args->defineCount);
            args->defineVars[args->defineCount - 1] = argv[i];
        } else if (!strcmp(argv[i], loopArg)) { // Got the loop argument
            i = increment_and_check_arg_count(i, argc, argv, args);
            args->loopCount++;
            args->loopVars = (char**)realloc(
                    (void*)args->loopVars, sizeof(char*) * args->loopCount);
            args->loopVars[args->loopCount - 1] = argv[i];
        } else if (!strcmp(argv[i], sigFigsArg)) { // Got the sigfigs argument
            if (sigFigSet) {
                cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
            }
            i = increment_and_check_arg_count(i, argc, argv, args);
            // Check the sigfigs argument is an integer and between bounds
            args->sigFigs = validate_sig_figs(argv[i], args);
            sigFigSet = true;
        } else { // We didn't get a matching string - could be the input file
            if (i != (argc - 1)
                    || !strncmp(
                            optionArgStart, argv[i], strlen(optionArgStart))) {
                // Error if not at the last argument or if it starts with "--"
                cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
            }
            // Must be the input file because we're at the last argument
            args->inputFileName = argv[i];
        }
    }
    return args;
}
#endif

/* cleanup_and_exit()
 * ---------------
 * Print a message to either stdout or stderr, free vars and args structs
 * if they exist, and exit with the given exit status.
 *
 * vars: pointer to a Variables struct containing variables
 * args: pointer to an Arguments struct containing command line information
 * exitStatus: exit status of the program
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: print the appropriate message and exit with the appropriate
 * exit status
 */
void cleanup_and_exit(Variables* vars, Arguments* args, int exitStatus)
{
    if (exitStatus == EXIT_OK_STATUS) {
        fprintf(stdout, okExitMessage);
    } else if (exitStatus == EXIT_USAGE_STATUS) {
        fprintf(stderr, usageErrorMessage);
    } else if (exitStatus == EXIT_INPUT_FILE_STATUS) {
        fprintf(stderr, fileErrorMessage, args->inputFileName);
    } else if (exitStatus == EXIT_INVALID_STATUS) {
        fprintf(stderr, invalidVariablesErrorMessage);
    } else if (exitStatus == EXIT_DUPLICATE_STATUS) {
        fprintf(stderr, duplicateVariablesErrorMessage);
    } else {
        fprintf(stderr, exitUnknownStatusMessage);
    }
    free_variables_struct(vars);
    if (args) {
        if (args->defineVars) {
            free((void*)(args->defineVars));
        }
        if (args->loopVars) {
            free((void*)(args->loopVars));
        }
        if (args->inputFile) {
            fclose(args->inputFile);
        }
        free(args);
    }
    exit(exitStatus);
}

/* increment_and_check_arg_count()
 * ---------------
 * Increment the command line argument count and check whether the expected
 * command line arguments exceed the actual number of arguments.
 *
 * count: current count of command line arguments
 * argc: number of command line arguments
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: the updated command line argument count
 * Global variables modified: none
 * Errors: print an error message and exit if the number of expected command
 * line arguments exceed the actual number of arguments
 */
int increment_and_check_arg_count(
        int count, int argc, char** argv, Arguments* args)
{
    count++;
    if (count >= argc) {
        cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
    }
    check_for_empty_string(argv[count], args);
    return count;
}

/* check_for_empty_string()
 * ---------------
 * Check whether a given string is the empty string, i.e. "".
 *
 * toCheck: the string to check
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: print an error message and exit if the length of the string to
 * check is zero, i.e. an empty string
 */
void check_for_empty_string(char* toCheck, Arguments* args)
{
    if (strcmp(toCheck, emptyString) == 0) {
        cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
    }
}

/* validate_sig_figs()
 * ---------------
 * Check whether a given string is a valid sigfigs option argument.
 *
 * sigFigs: string to check
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: the integer form of the sigFigs string
 * Global variables modified: none
 * Errors: print an error message and exit if the string to check isn't a
 * single digit between minimum and maximum values
 */
int validate_sig_figs(char* sigFigs, Arguments* args)
{
    // it's ok to use atoi() here because 0 is not a valid value
    int value = atoi(sigFigs);
    if ((strlen(sigFigs) != 1) || (value > maxSigFigs)
            || (value < minSigFigs)) {
        cleanup_and_exit(NULL, args, EXIT_USAGE_STATUS);
    }
    return value;
}

/* open_expr_file()
 * ---------------
 * Attempt to open an input file in read mode and save the pointer to
 * the file.
 *
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: print an error message and exit if the input file does not exist
 * or cannot be opened in read mode
 */
void open_expr_file(Arguments* args)
{
    if (!(args->inputFileName)) {
        return;
    }
    FILE* file = fopen(args->inputFileName, "r");
    if (!file) {
        cleanup_and_exit(NULL, args, EXIT_INPUT_FILE_STATUS);
    }
    args->inputFile = file;
}

/* check_variables()
 * ---------------
 * Check define and loop variable strings (if they exist). Extract and store
 * variable information. Requirements:
 * 1. Variable names can only contain alphabetical characters i.e. a-z A-Z and
 * be between minVarLength and maxVarLength characters.
 * 2. A variable can be a loop or non-loop variable, but not both.
 * 3. Loop variables must be of the form "y,10,-0.25,5".
 * 4. Non-loop variables must be of the form "hello=3.14".
 * 5. Variable names cannot be repeated.
 *
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: a pointer to a Variables struct containing all extracted variables
 * Global variables modified: none
 * Errors: print an error message and exit if any of the variables are found
 * to be invalid or duplicated
 */
Variables* check_variables(Arguments* args)
{
    // Loop through all defined variables and validate them and add to array
    Variables* vars = init_variables_struct();
    for (int i = 0; i < args->defineCount; i++) {
        Variable* defineVar = extract_define_var_fields(args->defineVars[i]);
        if (!defineVar) {
            cleanup_and_exit(vars, args, EXIT_INVALID_STATUS);
        }
        vars = add_var_to_vars_array(defineVar, vars);
    }
    // Loop through all loop variables and validate them and add to array
    for (int i = 0; i < args->loopCount; i++) {
        Variable* loopVar = extract_loop_var_fields(args->loopVars[i]);
        if (!loopVar) {
            cleanup_and_exit(vars, args, EXIT_INVALID_STATUS);
        }
        vars = add_var_to_vars_array(loopVar, vars);
    }
    // Check for duplicate variable names
    if (!check_repeated_var_names(vars)) {
        cleanup_and_exit(vars, args, EXIT_DUPLICATE_STATUS);
    }
    return vars;
}

/* get_substring()
 * ---------------
 * Create a substring of a string and return it.
 *
 * string: entire string to extract a substring from
 * start: starting index of the substring
 * end: ending index of the substring
 *
 * Returns: a pointer to the first character of the new substring
 * Global variables modified: none
 * Errors: none
 */
char* get_substring(const char* string, int start, int end)
{
    // We do "+ 1 + 1" to be inclusive of start and end characters
    // and add space for the NULL terminator
    char* substring = malloc(sizeof(char) * (end - start + 1 + 1));
    int position = 0;
    for (int i = start; i <= end; i++) {
        substring[position++] = string[i];
    }
    substring[position] = nullTerminator;
    return substring;
}

/* extract_loop_var_fields()
 * ---------------
 * Validate a loop variable by checking each of the four fields that are
 * separated by fieldSeparator. Initialise a Variable struct called var.
 * The var struct is updated as each of the four fields is checked in turn.
 *
 * loopFields: the string containing information about the variable
 *
 * Returns: the newly created and validated loop variable or NULL if
 * an error occurred
 * Global variables modified: none
 * Errors: none
 */
Variable* extract_loop_var_fields(char* loopFields)
{
    // Get the position of the first comma - check that all the characters
    // before it are letters
    int index = 0;
    while (loopFields[index] && loopFields[index] != fieldSeparator) {
        // Current character is not null and not a comma - check for letter
        if (!isalpha(loopFields[index])) {
            return NULL;
        }
        index++;
    }
    if (index == 0 || loopFields[index] != fieldSeparator || !loopFields[index]
            || index > maxVarLength) {
        // If comma is first or we didn't find a comma or there is no character
        // after the comma or the variable name is too long, this is an error
        return NULL;
    }
    Variable* var = init_variable_struct(VAR_LOOP);
    var->name = get_substring(loopFields, 0, index - 1);
    bool error = false;
    char* cursor = loopFields + index; // Point to the comma
    // Now look for the numerical fields - each preceded by a comma
    for (int fieldNum = FIELD_START; fieldNum <= FIELD_END; fieldNum++) {
        if (*cursor != fieldSeparator || !cursor[1] || isspace(cursor[1])) {
            // If the character at the cursor is not the comma or the following
            // character is the null terminator or whitespace -> error
            error = true;
            break;
        }
        cursor++; // Skip over the comma
        char* oldCursor = cursor;
        double value = strtod(cursor, &cursor);
        if (cursor == oldCursor || !validate_field(var, fieldNum, value)) {
            // We didn't consume any characters OR there is a problem with
            // the value - this is an error
            error = true;
            break;
        }
        // Cursor should now point to the comma at the start of the next field
        // or the null terminator if this was the last field
    }
    if (error || *cursor) {
        // An error occurred above OR we didn't consume the whole string
        free(var->name);
        free(var);
        return NULL;
    }
    return var;
}

/* extract_define_var_fields()
 * ---------------
 * Validate a defined variable by checking the LHS and RHS of the equals sign.
 * First, initialise a Variable struct called var then validate the name and
 * value.
 *
 * defineFields: the string containing information about the variable
 *
 * Returns: the newly created and validated defined variable or NULL if
 * an error occurred
 * Global variables modified: none
 * Errors: none
 */
Variable* extract_define_var_fields(char* defineFields)
{
    int index = 0;
    // Iterate over characters until we hit the end of the string OR
    // an equals sign
    while (defineFields[index] && defineFields[index] != equalsSign) {
        if (!isalpha(defineFields[index])) {
            // Found a non-alpha character before the equals sign -> error
            return NULL;
        }
        index++;
    }
    if (index == 0 || !defineFields[index] || !defineFields[index + 1]
            || index > maxVarLength || isspace(defineFields[index + 1])) {
        // '=' is first OR didn't find '=' OR '=' is last character OR
        // '=' sign is too far into string (variable name too long) OR
        // character after equals sign is whitespace
        return NULL;
    }
    Variable* var = init_variable_struct(VAR_DEFINE);
    var->name = get_substring(defineFields, 0, index - 1);
    char* endPtr = NULL;
    var->value = strtod(defineFields + index + 1, &endPtr);
    if (*endPtr) {
        // We didn't finish up at the null terminator - this is an error
        free(var->name);
        free(var);
        return NULL;
    }
    return var;
}

/* validate_field()
 * ---------------
 * Validate a specific field (either FIELD_START, FIELD_INCREMENT or
 * FIELD_END) of a loop variable and set the value of the field.
 *
 * var: pointer to a Variable struct containing information about a
 * loop variable
 * fieldNum: the field number that we are checking
 * value: the value found for this field
 *
 * Returns: true if no errors occurred or false if an error occurred
 * Global variables modified: none
 * Errors: none
 */
bool validate_field(Variable* var, int fieldNum, double value)
{
    if (fieldNum == FIELD_START) {
        var->start = value;
        var->value = var->start; // Set to starting value
    } else if (fieldNum == FIELD_INCREMENT) {
        var->increment = value;
        // Increment value cannot be 0
        if (var->increment == 0) {
            return false;
        }
    } else if (fieldNum == FIELD_END) {
        var->end = value;
        // If end > start, then increment should be +ve
        if (((var->end - var->start) > 0) && (var->increment < 0)) {
            return false;
        }
        // If end < start, then increment should be -ve
        if (((var->end - var->start) < 0) && (var->increment > 0)) {
            return false;
        }
        // Don't need to check if the increment is larger than the range of
        // end - start
    } else {
        return false;
    }
    return true;
}

/* check_repeated_var_names()
 * ---------------
 * Check whether any variable names are repeated in a given Variables struct.
 *
 * vars: pointer to a Variables struct containing variables
 *
 * Returns: true if no variable names have been repeated, false otherwise
 * Global variables modified: none
 * Errors: will also return true if vars is NULL (error condition)
 */
bool check_repeated_var_names(Variables* vars)
{
    if (!vars) {
        return true;
    }
    // Iterate through all variables
    for (int i = 0; i < vars->numVars; i++) {
        for (int j = (i + 1); j < vars->numVars; j++) {
            // Compare current variable name to variables to the right
            // in the array. Don't need to check variables to the left
            if (!strcmp(vars->variables[i]->name, vars->variables[j]->name)) {
                return false;
            }
        }
    }
    return true;
}

/* print_welcome_message()
 * ---------------
 * Print the welcome message tailored to the validated defined and loop
 * variables that exist.
 *
 * vars: pointer to a Variables struct containing variables
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: will return if either vars or args is NULL
 */
void print_welcome_message(Variables* vars, Arguments* args)
{
    if (!vars || !args) {
        return;
    }
    printf(welcomeMessage);
    // First pass for printing defined variables
    print_variables(vars, VAR_DEFINE, args);
    // Second pass for printing loop variables
    print_variables(vars, VAR_LOOP, args);
    if (!(args->inputFile)) {
        printf(welcomeLastLine);
    }
}

/* print_variables()
 * ---------------
 * Print the variables that exist of a specified type (either defined or loop
 * variables) within a Variables struct array.
 *
 * vars: pointer to a Variables struct containing variables array
 * (cannot be NULL)
 * varType: the variable type that we want to print (can be VAR_DEFINE or
 * VAR_LOOP)
 * args: pointer to an Arguments struct containing command line information
 * (cannot be NULL), specifically the max number of significant figures
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void print_variables(Variables* vars, int varType, Arguments* args)
{
    int varCount = 0;
    // First count how many variables there are of the given type
    for (int i = 0; i < vars->numVars; i++) {
        Variable* var = vars->variables[i];
        if (var->type == varType) {
            varCount++;
        }
    }
    if (!varCount) {
        // If there are no variables of the given type
        if (varType == VAR_DEFINE) {
            printf(noVarsMessage);
        } else if (varType == VAR_LOOP) {
            printf(noLoopVarsMessage);
        }
        return;
    }
    // Print the relevant message before the variables
    if (varType == VAR_DEFINE) {
        printf(printCommandVarStart);
    } else if (varType == VAR_LOOP) {
        printf(printCommandLoopStart);
    }
    // Iterate through each variable and print it if is the specified type
    for (int i = 0; i < vars->numVars; i++) {
        Variable* var = vars->variables[i];
        if ((var->type == varType) && (varType == VAR_DEFINE)) {
            printf(varNameValue, var->name, args->sigFigs, var->value);
            printf(newlineStr);
        } else if ((var->type == varType) && (varType == VAR_LOOP)) {
            print_loop_var(var, args);
        }
    }
}

/* print_loop_var()
 * ---------------
 * Print the name, value, start, increment and end values of a single loop
 * variable. Format the values printed based on the maximum number of
 * significant figures.
 *
 * vars: pointer to a Variable struct containing information about a loop
 * variable (cannot be NULL)
 * args: pointer to an Arguments struct containing command line information
 * (cannot be NULL), specifically the max number of significant figures
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void print_loop_var(Variable* var, Arguments* args)
{
    printf(printCommandLoopVar, var->name, args->sigFigs, var->value,
            args->sigFigs, var->start, args->sigFigs, var->increment,
            args->sigFigs, var->end);
}

/* get_check_exprs()
 * ---------------
 * Read lines from stdin or the input file and check and evaluate the
 * expressions/assignment operations.
 *
 * vars: pointer to a Variables struct containing variables
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void get_check_exprs(Variables* vars, Arguments* args)
{
    // Read from the input file if it was specified, or stdin if not
    FILE* readFrom = (args->inputFile) ? args->inputFile : stdin;
    char* line = NULL;
    // Will keep reading a line until we get EOF or a read error
    while ((line = read_line(readFrom))) {
        if (*line == commentSign) {
            // Ignore lines beginning with # because they are comments
        } else if (!strcmp(printCommand, line)) {
            // Check if we got the @print command
            // First pass for printing defined variables
            print_variables(vars, VAR_DEFINE, args);
            // Second pass for printing loop variables
            print_variables(vars, VAR_LOOP, args);
        } else if (!strncmp(setLoopRangeCommand, line,
                           strlen(setLoopRangeCommand))) {
            // Check if we got the @range command
            set_loop_range(line, vars, args);
        } else if (!strncmp(executeLoopCommand, line,
                           strlen(executeLoopCommand))) {
            // Check if we got the @loop command
            process_loop_command(line, vars, args);
        } else {
            // We didn't get a command so evaluate the expression
            process_expr(line, vars, args, NULL);
        }
        free(line);
    }
}

/* read_line()
 * ---------------
 * Read the next line from an open file stream into a buffer.
 *
 * stream: the file stream to read from
 *
 * Returns: the line read or NULL if unable to read the line due to EOF or
 * another error
 * Global variables modified: none
 * Errors: none
 * REF: from the Ed Lessons Week 3.2 - file handling (Basic file handling)
 */
char* read_line(FILE* stream)
{
    int bufferSize = bufferLength;
    char* buffer = malloc(sizeof(char) * bufferSize);
    int numRead = 0;
    int next;
    // Return if the stream is EOF
    if (feof(stream)) {
        return NULL;
    }
    while (true) {
        // Get the next char in the stream
        next = fgetc(stream);
        // Return NULL if the stream is EOF and we didn't read anything
        if (next == EOF && numRead == 0) {
            free(buffer);
            return NULL;
        }
        // Check if we hit the current buffer limit
        if (numRead == (bufferSize - 1)) {
            // Increase the buffer size and allocate more memory for the buffer
            bufferSize *= 2;
            buffer = realloc(buffer, sizeof(char) * bufferSize);
        }
        // Return what we have if we hit a newline or EOF
        if (next == newlineChar || next == EOF) {
            buffer[numRead] = nullTerminator;
            break;
        }
        // Add the char to the buffer
        buffer[numRead++] = next;
    }
    return buffer;
}

/* set_loop_range()
 * ---------------
 * This function will attempt to extract a loop variable from a given string.
 * It is assumed that the first part of the string is "@range ". If unable to
 * extract, an error message will be printed and the function will return.
 * If successful, it will check if the extracted loop variable has the same
 * name as an existing variable. If so, then the existing variable will be
 * updated to have the same properties as the extract loop variable. If a match
 * was not found, then the new loop variable will be added to the given array
 * of variables.
 *
 * line: input string to extract the loop variable
 * vars: pointer to a Variables struct containing variables
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: print an error message and return if unable to extract a loop
 * variable
 */
void set_loop_range(char* line, Variables* vars, Arguments* args)
{
    // Skip over "@range "
    line += strlen(setLoopRangeCommand);
    // Validate the loop variable string
    Variable* loopVar = extract_loop_var_fields(line);
    if (!loopVar) {
        fprintf(stderr, invalidMessage);
        return;
    }
    // Print the loop variable detailed
    print_loop_var(loopVar, args);
    // Check if a variable has the same name and update it if so
    for (int i = 0; i < vars->numVars; i++) {
        Variable* var = vars->variables[i];
        if (!strcmp(var->name, loopVar->name)) {
            // Change the variable type in case the variable isn't a loop
            // variable
            var->type = VAR_LOOP;
            // Update range and value
            var->start = loopVar->start;
            var->end = loopVar->end;
            var->increment = loopVar->increment;
            var->value = loopVar->start;
            free_variable_struct(loopVar);
            return;
        }
    }
    // Add new variable to the Variables struct
    vars = add_var_to_vars_array(loopVar, vars);
}

/* set_loop_range()
 * ---------------
 * This function will attempt to extract a loop variable name and expression
 * from a given string and execute a loop. It is assumed that the first part
 * of the string is "@loop ". The function will check if the variable name
 * exists as a variable within the given variable array.
 *
 * line: input string to extract the loop variable name and expression
 * vars: pointer to a Variables struct containing variables
 * args: pointer to an Arguments struct containing command line information
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: The function will print an error message and return if there isn't
 * a space between the variable name and expression, or if the variable
 * was not found in the given array of variables
 */
void process_loop_command(char* line, Variables* vars, Arguments* args)
{
    // Skip over "@loop "
    line += strlen(executeLoopCommand);
    // There should be one space between the var name and expression
    // The expression can contain any number of spaces
    int numSpaces = count_occurences_char(line, space);
    if (!numSpaces) {
        fprintf(stderr, invalidMessage);
        return;
    }
    int spaceLoc = location_of_first_char(line, space);
    // Extract the loop var name
    char* loopString = get_substring(line, 0, spaceLoc - 1);
    // Extract the expression
    char* expr = get_substring(line, spaceLoc + 1, strlen(line));
    // Iterate through all vars and check if any have the same name
    // as the given variable name in the command
    for (int i = 0; i < vars->numVars; i++) {
        Variable* var = vars->variables[i];
        if ((var->type == VAR_LOOP) && !strcmp(var->name, loopString)) {
            process_expr(expr, vars, args, var);
            free(loopString);
            free(expr);
            return;
        }
    }
    fprintf(stderr, invalidMessage); // Couldn't find the variable
    free(loopString);
    free(expr);
}

/* process_expr()
 * ---------------
 * Check and evaluate a given expression or assignment operation string.
 * Check for either 0 or 1 occurrence of the ‘=‘ character. Zero occurrences
 * is an expression. One occurrence is an assignment operation. Anything
 * else is invalid. If have one ‘=‘ char, create 2 substrings (LHS and RHS
 * of '=' sign). Everything to right of '=' is the expression to be compiled.
 * The LHS of the expression should be a single variable and should also
 * compile. If compilation fails then report the error. If compilation succeeds,
 * check the LHS of '=' is a valid defined variable. Then, compile the RHS of
 * assignment operations (or entire expression if there are zero '=' char).
 * Report the error if compilation fails. Evaluate the expression or assignment
 * operation after all checks pass.
 *
 * line: the current line read from the user or input file
 * vars: pointer to a Variables struct containing variables
 * args: pointer to an Arguments struct containing command line information
 * loopVar: the loop variable to loop over - can be NULL
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: print an error message and return if any errors occur
 */
void process_expr(
        char* line, Variables* vars, Arguments* args, Variable* loopVar)
{
    int length = strlen(line);
    char exprCopy[length + 1]; // Copy the line to a local array
    for (int i = 0; i < length; i++) { // so that we don't have to free() it
        exprCopy[i] = line[i];
    }
    exprCopy[length] = nullTerminator;
    int numEquals = count_occurences_char(exprCopy, equalsSign);
    char *exprLHS = NULL, *exprRHS = NULL;
    if ((numEquals != 0) && (numEquals != 1)) {
        fprintf(stderr, invalidMessage); // There must be either 0 or 1 equals
        return;
    }
    if (numEquals == 1) { // Assignment operation - extract LHS and RHS
        if ((int)strlen(exprCopy) < assignOpMinLength) {
            fprintf(stderr, invalidMessage);
            return;
        }
        int equalsLoc = location_of_first_char(exprCopy, equalsSign);
        exprLHS = get_substring(exprCopy, 0, equalsLoc - 1);
        exprRHS = get_substring(exprCopy, equalsLoc + 1, strlen(exprCopy));
    } else { // Just an expression, not assignment operation
        exprRHS = strdup(exprCopy); // To make free'ing easier later
    }
    te_variable teVars[vars->numVars]; // Create te_variable array
    for (int i = 0; i < vars->numVars; i++) { // Fill in array with all vars
        te_variable var = {.name = vars->variables[i]->name,
                .address = &(vars->variables[i]->value),
                .type = TE_VARIABLE,
                .context = NULL};
        teVars[i] = var;
    }
    int err; // Try to compile the expression or RHS of assignment operation
    te_expr* expr = te_compile(exprRHS, teVars, vars->numVars, &err);
    Variable* defineVar
            = (expr && exprLHS) ? check_assignment_lhs(vars, exprLHS) : NULL;
    if (!expr || (exprLHS && !defineVar)) { // Error if couldn't compile
        fprintf(stderr, invalidMessage); // Also error if LHS is invalid
        free_expr_and_left_right(expr, exprLHS, exprRHS);
        return;
    }
    if (loopVar) { // Execute a loop if a loop var was provided
        execute_loop(args, expr, loopVar, defineVar);
    } else { // Otherwise, just evaluate the expression or assignment op once
        evaluate_expr_print_result(args, expr, NULL, defineVar, 0);
    }
    free_expr_and_left_right(expr, exprLHS, exprRHS);
}

/* count_occurences_char()
 * ---------------
 * Count the number of occurrences of a given character in a given string.
 *
 * string: input string to iterate over
 * charToFind: character to find
 *
 * Returns: the number of occurrences of the character in the string
 * Global variables modified: none
 * Errors: none
 */
int count_occurences_char(char* string, char charToFind)
{
    int length = strlen(string);
    int count = 0;
    for (int i = 0; i < length; i++) {
        count = (string[i] == charToFind) ? (count + 1) : count;
    }
    return count;
}

/* location_of_first_char()
 * ---------------
 * Find the index of the first occurrence of a given character in a
 * given string.
 *
 * string: input string to iterate over
 * charToFind: character to find
 *
 * Returns: index of the first character in the string or -1 if unable
 * to find the character
 * Global variables modified: none
 * Errors: none
 */
int location_of_first_char(char* string, char charToFind)
{
    int length = strlen(string);
    for (int i = 0; i < length; i++) {
        if (string[i] == charToFind) {
            return i;
        }
    }
    return -1;
}

/* check_assignment_lhs()
 * ---------------
 * Check a given assignment operation string for validity. We
 * assume the string is the LHS of an assignment operation and we are
 * checking that there is a single variable only (additional
 * whitespace is ok). Iterate through all variable names and call strstr().
 * If get a match, then everything after the match should either be the NULL
 * terminator or whitespace; anything before the match should be whitespace.
 * Can stop iterating once we find a match because we are confident there is
 * only one match. If no match was found but all other checks succeed, create
 * a new variable and return it.
 *
 * vars: pointer to a Variables struct containing variables
 * toCheck: LHS of assignment operation to check as a string
 *
 * Returns: the variable at the LHS of the equals sign or NULL if any errors
 * were detected
 * Global variables modified: none
 * Errors: none
 */
Variable* check_assignment_lhs(Variables* vars, char* toCheck)
{
    int length = strlen(toCheck);
    for (int i = 0; i < vars->numVars; i++) { // Iterate through all variables
        Variable* var = vars->variables[i];
        int varLen = strlen(var->name);
        char* startLocation = strstr(toCheck, var->name);
        if (!startLocation) { // If the variable name isn't in the string
            continue;
        }
        // Extract the substring of the variable name to check and if
        // strcmp() returns 0 then we know it's the name of the current
        // variable all chars before and after the variable name (if they
        // exist) should be whitespace. If this is true, return the variable
        // from this function
        bool nowAtVar = false, error = false;
        char* varName = NULL;
        for (int j = 0; j < length; j++) { // Iterate through each character
            if (!nowAtVar && ((toCheck + j) == startLocation)) {
                nowAtVar = true;
                j += varLen;
                varName = get_substring(toCheck, j - varLen, j - 1);
                if (strcmp(varName, var->name)) {
                    error = true; // The variable names don't match
                    break;
                }
            }
            if ((j < length) && !isspace(toCheck[j])) {
                error = true; // All characters other than the variable
                              // should be whitespace
                break;
            }
        }
        if (error) {
            if (varName) {
                free(varName);
            }
            continue; // Move on to the next variable to check
        }
        free(varName); // Don't need this anymore
        if ((var->type != VAR_DEFINE) && (var->type != VAR_LOOP)) {
            return NULL; // Can only have defined and loop variables on LHS
        }
        return var;
    }
    return find_and_create_new_variable(vars, toCheck, length);
}

/* find_and_create_new_variable()
 * ---------------
 * Iterate through each character in the given assignment operation LHS and
 * create a new variable based on the name of the variable. All chars before and
 * after the variable name (if they exist) should be whitespace. The variable
 * name should be letters only and be between minVarLength and maxVarLength
 * characters. If these conditions are satisfied, then create a new non-loop
 * variable and return it and also add it to the input array of variables.
 *
 * vars: pointer to a Variables struct containing variables
 * toCheck: LHS of assignment operation to check as a string
 * length: length of the assignment operation LHS
 *
 * Returns: the newly defined variable or NULL if any errors were detected
 * Global variables modified: none
 * Errors: none
 */
Variable* find_and_create_new_variable(
        Variables* vars, char* toCheck, int length)
{
    bool nowAtVar = false;
    bool finishedVar = false;
    int startLocation = 0;
    char* varName = NULL;
    bool error = false;
    int j = 0;
    for (; j < length; j++) { // Loop through each character in the string
        if (nowAtVar && !finishedVar) {
            if (isspace(toCheck[j])) {
                varName = get_substring(toCheck, startLocation, j - 1);
                finishedVar = true; // We got the variable
            } else if (!isalpha(toCheck[j])) {
                error = true; // Error if a non-letter was detected in the name
                break;
            }
        } else if (!nowAtVar && isalpha(toCheck[j])) { // Start of the variable
            startLocation = j;
            nowAtVar = true;
            // Error if there is something other than whitespace around the
            // variable name
        } else if (!isspace(toCheck[j])) {
            error = true;
            break;
        }
    }
    if (error || !nowAtVar) {
        if (varName) { // If an error occurred or never got to the var
            free(varName);
        }
        return NULL;
    }
    if (!finishedVar) { // Never got to set this to true, therefore have var
                        // of length 1 or the variable finished on the last
                        // char of assignment operation
        varName = get_substring(toCheck, startLocation, j - 1);
    }
    int nameLength = strlen(varName);
    if ((nameLength > maxVarLength) || (nameLength < minVarLength)) {
        free(varName);
        return NULL;
    }
    // Create new var and add to array and set its value to 0 initially
    Variable* var = init_variable_struct(VAR_DEFINE);
    var->name = varName;
    vars->numVars++;
    vars->variables = (Variable**)realloc(
            (void*)vars->variables, sizeof(Variable*) * vars->numVars);
    vars->variables[vars->numVars - 1] = var;
    return var;
}

/* execute_loop()
 * ---------------
 * Loop through a given loop variable from the start value to the end value.
 * For each loop iteration, evaluate the expression or RHS of assignment
 * operation based on the current value of the loop variable then increment
 * the current value.
 *
 * args: pointer to an Arguments struct containing command line information
 * expr: expression to evaluate
 * loopVar: the loop variable to loop over - must be valid and cannot be NULL
 * defineVar: the non-loop variable to assign the result of the expression to
 * for each loop iteration - can be NULL
 *
 * Returns: nothing
 * Global variables modified: none
 * Errors: none
 */
void execute_loop(
        Arguments* args, te_expr* expr, Variable* loopVar, Variable* defineVar)
{
    double currentVal = loopVar->start;
    while (true) {
        loopVar->value = currentVal; // Update the loop value
        evaluate_expr_print_result(args, expr, loopVar, defineVar, currentVal);
        currentVal += loopVar->increment;
        // If loop is 0,3,9 then value will be evaluated at 0, 3, 6, 9
        // If loop is 0,3.5,9 then value will be evaluated at 0, 3.5, 7,
        // and not 10.5 which exceeds the end value
        if (((loopVar->increment > 0) && (currentVal > loopVar->end))
                || ((loopVar->increment < 0) && (currentVal < loopVar->end))) {
            // The loop has finished when the loop end is exceeded
            break;
        }
    }
}

/* evaluate_expr_print_result()
 * ---------------
 * Evaluate an expression or RHS of an assignment operation and print the
 * result to stdout with correct maximum significant figures formatting. For
 * assignment operations, set the defined variable on the LHS to be the
 * result. For expression and assignment operations with loop variables,
 * print the values of the loop variable/s for this iteration.
 *
 * args: pointer to an Arguments struct containing command line information
 * expr: expression to evaluate
 * loopVar: the loop variable to loop over - can be NULL
 * defineVar: the non-loop variable to assign the result of the expression to
 * for each loop iteration - can be NULL
 *
 * Returns: nothing
 * loop variables to loop through, false otherwise
 * Global variables modified: none
 * Errors: none
 */
void evaluate_expr_print_result(Arguments* args, te_expr* expr,
        Variable* loopVar, Variable* defineVar, double loopValue)
{
    const double result = te_eval(expr); // Evaluate the expression
    // If it was an assignment expression, then set the variable to
    // the left of the equals sign to the result of the expression
    if (defineVar) {
        defineVar->value = result;
        printf(varNameValue, defineVar->name, args->sigFigs, result);
        // Just print the result of the expression
    } else {
        printf(resultMessage);
        printf(justValue, args->sigFigs, result);
    }
    if (!loopVar) {
        printf(newlineStr);
        return; // This is an expression with no loop var
    }
    // Print out the loop variable name and current value
    printf(loopVarsMessage);
    printf(varNameValue, loopVar->name, args->sigFigs, loopValue);
    printf(newlineStr);
}
