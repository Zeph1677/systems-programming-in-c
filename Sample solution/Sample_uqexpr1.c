/* CSSE2310 2025 Semester One Assignment One
 *
 * Written by Peter Sutton
 * This version is personalised for s4910970 Zephyr JIANG
 */

#include <tinyexpr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <assert.h>

const char* const loopCommandPrefix = "@loop ";
const int loopCommandPrefixLen = 6; // length of the string above
const char* const rangeCommandPrefix = "@range ";
const int rangeCommandPrefixLen = 7; // length of the string above
const char* const printCommand = "@print";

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

// Variable name length limit
const int maxVarLength = 22;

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

// Enum definitions are below //////////////////////////////////////////////////

// This enum contains the program exit status codes
typedef enum {
    EXIT_OK_STATUS = 0,
    EXIT_USAGE_STATUS = 4,
    EXIT_INPUT_FILE_STATUS = 8,
    EXIT_INVALID_STATUS = 3,
    EXIT_DUPLICATE_STATUS = 14
} ExitStatus;

// This enum defines constants about the number of significant figure
typedef enum {
    MIN_SIG_FIGS = 2,
    MAX_SIG_FIGS = 8,
    DEFAULT_SIG_FIGS = 3
} SigFigsValues;

// Enumerated type for indexes into a loop range definition
typedef enum {
    VAR_INDEX = 0,
    START_INDEX = 1,
    INCREMENT_INDEX = 2,
    END_INDEX = 3,
    NUM_RANGE_DEFN_ELEMENTS = 4
} LoopVarIndex;

// Struct that holds information about a variable - either a "normal" or "loop"
// variable.
typedef struct {
    char* name;
    double value;
    bool isLoopVariable;
    // Fields below only matter for loop variables
    double start;
    double increment;
    double end;
} VariableInfo;

// Struct to hold arrays of variables - one as an array of VariableInfo
// structs (see above) and a corresponding array of tiny expression variables.
typedef struct {
    VariableInfo** vars;
    te_variable* teVars;
    int numVars;
} VariableList;

// Struct to hold the program parameters obtained from the command line
typedef struct {
    int sigFigs;
    char** vars;
    char** loopVars;
    int numVariables;
    int numLoopVariables;
    const char* inputFileName;
} CmdLineParameters;

//////////////////////////////////////////////////////////////////////////////
// Function prototypes
CmdLineParameters parse_command_line(int argc, char* argv[]);
FILE* determine_input_source(CmdLineParameters params);
void process_line(char* line, VariableList* list, int sigFigs);
void handle_loop(char* loopArgs, VariableList* list, int sigFigs);
bool handle_expression_or_assignment(
        const char* line, VariableList* list, int sigFigs, char* prefix);
void parse_range_str(char* rangeStr, VariableList* list, int sigFigs);
void print_loop_var(VariableInfo* var, int sigFigs);
void print_vars(VariableList* list, int sigFigs);
bool extract_var_values(char** varStrings, VariableList* list, int numVars);
bool extract_range(char* str, double* init, double* increment, double* end);
bool extract_loop_var_values(
        char** varStrings, VariableList* list, int numVars);
VariableInfo* find_var_in_list(
        VariableList* list, const char* name, int startAtIndex);
bool are_duplicate_variables_in_list(VariableList* list);
VariableInfo* new_var(const char* name, double value);
VariableInfo* new_loop_var(
        const char* name, double init, double inc, double end);
void add_var_to_list(VariableList* list, VariableInfo* var);
char** split_string(char* str, char splitChar, int* numFields);
void free_var_list(VariableList* list);
void free_param_vars(CmdLineParameters* params);
void free_variables(VariableInfo* vars, int numVars);
char* trim_spaces(char* str);
bool is_valid_variable_name(const char* str);
bool is_valid_number(const char* str, double* value);
void usage_error(void);
void invalid_input_error();

//////////////////////////////////////////////////////////////////////////////
int main(int argc, char* argv[])
{
    CmdLineParameters params = parse_command_line(argc, argv);

    // Check where our input is coming from - if file, make sure we can open it
    FILE* inputStream = determine_input_source(params);

    // Check any variable strings on the command line
    VariableList* varList
            = calloc(1, sizeof(VariableList)); // initialises to zero also
    if (!extract_var_values(params.vars, varList, params.numVariables)
            || !extract_loop_var_values(
                    params.loopVars, varList, params.numLoopVariables)) {
        // error happened that will have been reported to stderr
        free_param_vars(&params);
        free_var_list(varList);
        fclose(inputStream);
        fprintf(stderr, invalidVariablesErrorMessage);
        exit(EXIT_INVALID_STATUS);
    }
    free_param_vars(&params);
    if (are_duplicate_variables_in_list(varList)) {
        free_var_list(varList);
        fclose(inputStream);
        fprintf(stderr, duplicateVariablesErrorMessage);
        exit(EXIT_DUPLICATE_STATUS);
    }
    printf(welcomeMessage);
    print_vars(varList, params.sigFigs);
    if (inputStream == stdin) {
        printf(welcomeLastLine);
    }
    char* line = NULL;
    size_t bufLen = 0;
    ssize_t lineLen;
    // Read input lines and process them
    while ((lineLen = getline(&line, &bufLen, inputStream)) != -1) {
        if (lineLen > 0 && line[lineLen - 1] == '\n') {
            line[lineLen - 1] = '\0'; // Strip newline (if present)
        }
        process_line(line, varList, params.sigFigs);
    }
    // Got EOF - release resources and exit
    free(line);
    free_var_list(varList);
    fclose(inputStream); // Does not matter if this is stdin
    printf(okExitMessage);
    return EXIT_OK_STATUS;
}

//////// Other Functions /////////////////////////////////////////////////////

// parse_command_line
//      Function that extracts and returns the command line parameters from
//      the program arguments (argc, argv). The function will not return if
//      a usage error is detected.
CmdLineParameters parse_command_line(int argc, char* argv[])
{
    CmdLineParameters params = {0}; // other fields init to zero
    // Skip over program name
    argc--;
    argv++;
    // Iterate over all the option arguments (those beginning with --)
    while (argv[0] && strncmp(argv[0], "--", 2) == 0) {
        if (strcmp(argv[0], initArg) == 0 && argv[1] && argv[1][0]) {
            // Got an initialise option argument with a non-empty following arg
            // - save details of the variable definition
            params.vars = (char**)realloc((void*)params.vars,
                    (1 + params.numVariables) * sizeof(char*));
            params.vars[params.numVariables++] = argv[1];
        } else if (strcmp(argv[0], loopArg) == 0 && argv[1] && argv[1][0]) {
            // Got a loop var option argument with a non-empty following arg
            // - save details of the variable definition
            params.loopVars = (char**)realloc((void*)params.loopVars,
                    (1 + params.numLoopVariables) * sizeof(char*));
            params.loopVars[params.numLoopVariables++] = argv[1];
        } else if (strcmp(argv[0], sigFigsArg) == 0 && !params.sigFigs
                && argv[1] && strlen(argv[1]) == 1) {
            // Got a sigfigs argument (for the first time) with a single
            // character following argument. Make sure we can extract a digit
            // in the appropriate range.
            params.sigFigs = atoi(argv[1]);
            if (params.sigFigs < MIN_SIG_FIGS
                    || params.sigFigs > MAX_SIG_FIGS) {
                free_param_vars(&params);
                usage_error();
            }
        } else {
            // Invalid option argument detected
            free_param_vars(&params);
            usage_error();
        }
        // Skip over the accepted arguments and look for next
        argc -= 2;
        argv += 2;
    }
    // Should have at most one argument left (input file name) - and if it
    // is present then the string must not be empty
    if (argc > 1 || (argc == 1 && !argv[0][0])) {
        free_param_vars(&params);
        usage_error();
    }
    params.inputFileName = *argv;
    if (params.sigFigs == 0) { // number of sig figs not set on command line
        params.sigFigs = DEFAULT_SIG_FIGS;
    }
    return params;
}

// determine_input_source
//      From the command line parameters (params) determine whether input
//      is coming from stdin or from a file and return the relevant file handle.
//      The function will not return if a file-opening error occurs.
FILE* determine_input_source(CmdLineParameters params)
{
    FILE* stream = stdin;
    if (params.inputFileName) {
        stream = fopen(params.inputFileName, "r");
        if (!stream) {
            free_param_vars(&params);
            fprintf(stderr, fileErrorMessage, params.inputFileName);
            exit(EXIT_INPUT_FILE_STATUS);
        }
    }
    return stream;
}

// handle_loop
//      Handle an @loop command, the arguments of which are provided in the
//      loopArgs string. The loop variable should exist in the given list (as
//      a loop variable). The results of evaluation are printed with sigFigs
//      signnificant figures. Prints an error message and maintains the loop
//      variable original value if any error occurs.
void handle_loop(char* loopArgs, VariableList* list, int sigFigs)
{
    int numFields = 2;
    char** fields = split_string(loopArgs, ' ', &numFields);
    if (!fields || numFields < 2) {
        invalid_input_error();
    } else {
        // Check the first field is a loop variable
        VariableInfo* var = find_var_in_list(list, fields[0], 0);
        if (!var || !var->isLoopVariable) {
            invalid_input_error();
        } else {
            // Save original loop variable value so we can restore it on error
            double originalValue = var->value;

            // Iterate over the variable values and handle the
            // expression
            double d = var->start;
            do {
                var->value = d;
                // Declare a buffer big enough to hold our suffix string - the
                // string printed after our result, each time through the loop
                const int additionalBuffer = 32; // more then enough
                char suffix[maxVarLength + sigFigs + additionalBuffer];
                sprintf(suffix, " when %s = %.*g", fields[0], sigFigs, d);
                if (!handle_expression_or_assignment(
                            fields[1], list, sigFigs, suffix)) {
                    // Expression contained an error - print an error message,
                    // restore original loop variable value and exit the loop
                    var->value = originalValue;
                    invalid_input_error();
                    break;
                }
                d += var->increment;
            } while ((var->end > var->start && d <= var->end)
                    || (var->end < var->start && d >= var->end));
        }
    }
    // Free memory allocated by split_string
    free((void*)fields);
}

// process_line
//      Process a line of input (line) - updating/using our list of variables
//      (list) and printing results with the given number of significant figures
//      (sigFigs). Print an error message if the line is invalid.
void process_line(char* line, VariableList* list, int sigFigs)
{
    if (line[0] == '#') {
        // Comment line - skip it
        return;
    }
    if (strcmp(line, printCommand) == 0) {
        // Line is a print command - handle it
        print_vars(list, sigFigs);
    } else if (strncmp(line, loopCommandPrefix, loopCommandPrefixLen) == 0) {
        // Line begins with a loop command - handle it
        handle_loop(line + loopCommandPrefixLen, list, sigFigs);
    } else if (strncmp(line, rangeCommandPrefix, rangeCommandPrefixLen) == 0) {
        // Line begings with a range command - handle it
        parse_range_str(line + rangeCommandPrefixLen, list, sigFigs);
    } else if (!*line
            || !handle_expression_or_assignment(line, list, sigFigs, "")) {
        // Empty line or an error occurred when we tried to handle it as
        // an assignment or expression operation
        fprintf(stderr, invalidMessage);
    }
}

// handle_expression_or_assignment
//      The given line of input (line) is expected to be an expression or
//      assignment operation. Handle it using our set of variables (list) and
//      print results using sigFigs significant figures. The given suffix
//      is printed at the end of the line after the result. (This is used for
//      loop evaluations.)
//      Returns whether the expression/line was valid (parseable) or not.
bool handle_expression_or_assignment(
        const char* line, VariableList* list, int sigFigs, char* suffix)
{
    // Make a copy of the line to operate on.
    char* lineCopy = strdup(line);
    // By default, the whole line will be the expression for tiny expr to parse
    char* expressionToParse = lineCopy;
    // Try and split the line based on an equals sign
    int numFields = 2;
    char** fields = split_string(lineCopy, '=', &numFields);
    char* trimmedName; // to hold the name of our variable (without spaces)
    if (fields && numFields == 2) {
        // We have an assignment expression, check LHS is valid - after
        // trimming spaces from either side of the LHS
        trimmedName = trim_spaces(fields[0]);
        if (!trimmedName[0] || !is_valid_variable_name(trimmedName)) {
            free((void*)fields);
            free(lineCopy);
            return false;
        }
        // The RHS of the assignment is now the expression to parse
        expressionToParse = fields[1];
    }
    // Try to compile the expression
    te_expr* expr
            = te_compile(expressionToParse, list->teVars, list->numVars, NULL);
    if (!expr) {
        free((void*)fields);
        free(lineCopy);
        return false;
    }
    // Evaluate the expression
    double result = te_eval(expr);
    te_free(expr);
    if (fields && numFields == 2) { // Have to assign the result to a variable
        // Look for existing variable to assign result
        VariableInfo* var = find_var_in_list(list, trimmedName, 0);
        if (var) {
            var->value = result;
        } else { // didn't find existing variable - create new variable
            add_var_to_list(list, new_var(trimmedName, result));
        }
        // Print the assignment operation result
        printf("%s = %.*g%s\n", trimmedName, sigFigs, result, suffix);
    } else {
        // Just print the result
        printf("Result = %.*g%s\n", sigFigs, result, suffix);
    }
    free((void*)fields);
    free(lineCopy);
    return true;
}

// parse_range_str
//      Parse the string rangeStr which was the argument to an @range operation
//      and should define a loop variable range (a variable name and three
//      values separated by commas). We update the given set of variables
//      (list) and print the loop variable details with the specified number
//      of significant figures (sigFigs).
//      An error message will be printed if the definition is invalid.
void parse_range_str(char* rangeStr, VariableList* list, int sigFigs)
{
    double start, increment, end;
    // Try to extract the four fields and check their validity
    if (!extract_range(rangeStr, &start, &increment, &end)) {
        invalid_input_error();
    } else {
        // rangeStr is now the first part, i.e. the variable name. Check if
        // the variable already exists
        VariableInfo* var = find_var_in_list(list, rangeStr, 0);
        if (var) {
            // Found an existing variable - make it a loop variable (it may
            // not have been one) and update the range values
            var->isLoopVariable = true;
            var->value = var->start = start;
            var->increment = increment;
            var->end = end;
        } else {
            // Not an existing variable - make a new one and add it to our list
            var = new_loop_var(rangeStr, start, increment, end);
            add_var_to_list(list, var);
        }
        print_loop_var(var, sigFigs);
    }
}

// print_loop_var
//      Print out details of the given loop variable (var) using the given
//      number of significant figures (sigFigs).
void print_loop_var(VariableInfo* var, int sigFigs)
{
    assert(var && var->isLoopVariable);
    printf("%s = %.*g (%.*g, %.*g, %.*g)\n", var->name, sigFigs, var->value,
            sigFigs, var->start, sigFigs, var->increment, sigFigs, var->end);
}

// print_vars
//      Print out all of the variables (list) using the given number of
//      significant figures (sigFigs)
void print_vars(VariableList* list, int sigFigs)
{
    // Keep track of whether there are any regular variables or not (so when
    // we find one, we can print out the header).
    bool foundFirst = false;
    for (int i = 0; i < list->numVars; i++) {
        VariableInfo* info = list->vars[i];
        if (!info->isLoopVariable) {
            // Found a regular variable. If this is the first, print our header
            if (!foundFirst) {
                printf("Variables:\n");
                foundFirst = true;
            }
            printf("%s = %.*g\n", info->name, sigFigs, info->value);
        }
    }

    if (!foundFirst) {
        // We didn't find any regular variables
        printf(noVarsMessage);
    }

    foundFirst = false;
    for (int i = 0; i < list->numVars; i++) {
        VariableInfo* info = list->vars[i];
        if (info->isLoopVariable) {
            // Found a loop variable. If this is the first, print our header
            if (!foundFirst) {
                printf("Loop variables:\n");
                foundFirst = true;
            }
            print_loop_var(info, sigFigs);
        }
    }
    if (!foundFirst) {
        // We didn't find any loop variables
        printf(noLoopVarsMessage);
    }
}

// extract_var_values()
//      Create new variables based on the variable definition strings obtained
//      from the command line (varStrings). The number of strings will be given
//      in numVars. We add them to our list (list). We return true if all
//      definitions were valid, otherwise false.
bool extract_var_values(char** varStrings, VariableList* list, int numVars)
{
    for (int i = 0; i < numVars; i++) {
        int numFields = 2;
        // Try to split the string based on the equals sign
        char** fields = split_string(varStrings[i], '=', &numFields);
        double value;
        if (!fields || numFields != 2 || !is_valid_variable_name(fields[0])
                || !is_valid_number(fields[1], &value)) {
            // Variable definition is invalid
            free((void*)fields);
            return false;
        }
        // Variable definition is valid
        add_var_to_list(list, new_var(fields[0], value));
        free((void*)fields);
    }
    return true;
}

// extract_range()
//      Extract a range definition from the given string (str) which should have
//      the format varname,value,value,value. The string will be update to
//      be null terminated after the variable name and the numerical values
//      will be returned in the doubles pointed to by init, increment and end
//      respectively.
//      We return true if the definition was parsed successfully, false
//      otherwise.
bool extract_range(char* str, double* init, double* increment, double* end)
{
    int numFields = NUM_RANGE_DEFN_ELEMENTS;
    char** fields = split_string(str, ',', &numFields);
    bool rangeValid = true;
    // Check if we got valid fields in the definition
    if (!fields || numFields != NUM_RANGE_DEFN_ELEMENTS
            || !is_valid_variable_name(fields[VAR_INDEX])
            || !is_valid_number(fields[START_INDEX], init)
            || !is_valid_number(fields[INCREMENT_INDEX], increment)
            || !is_valid_number(fields[END_INDEX], end) || *increment == 0
            || (*increment > 0 && *end < *init)
            || (*increment < 0 && *end > *init)) {
        rangeValid = false;
    }
    free((void*)fields);
    return rangeValid;
}

// extract_loop_var_values()
//      Attempt to extract a loop variable definition from the set of loop
//      definition strings given on the command line (varStrings). We add new
//      loop variables to our set (list). The number of loop variable
//      definitions is given by numVars. We return true if all the definitions
//      were valid, false otherwise.
bool extract_loop_var_values(char** varStrings, VariableList* list, int numVars)
{
    for (int i = 0; i < numVars; i++) {
        double init, inc, end;
        if (!extract_range(varStrings[i], &init, &inc, &end)) {
            return false;
        }
        // Have four valid fields
        add_var_to_list(list, new_loop_var(varStrings[i], init, inc, end));
    }
    return true;
}

// find_var_in_list
//      Search our set of variables (list) - starting at position startAtIndex -
//      for the variable with the given name. Return a pointer to it, if we
//      find it, otherwise return NULL.
VariableInfo* find_var_in_list(
        VariableList* list, const char* name, int startAtIndex)
{
    for (int i = startAtIndex; i < list->numVars; i++) {
        if (!strcmp(list->vars[i]->name, name)) {
            return list->vars[i];
        }
    }
    return NULL;
}

// are_duplicate_variables_in_list()
//      Return true if any variables in the given set of variables (list)
//      have duplicate names, otherwise return false.
bool are_duplicate_variables_in_list(VariableList* list)
{
    // For each variable - check the remaining variables
    for (int i = 0; i < list->numVars; i++) {
        // Search the list of variables - starting from the position after
        // the current position.
        if (find_var_in_list(list, list->vars[i]->name, i + 1)) {
            return true;
        }
    }
    return false;
}

// new_var()
//      Create a new variable that is initialised with the given name an value.
//      We return a pointer to the allocated variable information.
VariableInfo* new_var(const char* name, double value)
{
    // We use calloc() here so all fields are initialised to zero/false
    VariableInfo* var = calloc(1, sizeof(VariableInfo));
    var->name = strdup(name);
    var->value = value;
    return var;
}

// new_loop_var()
//      Create a new loop variable that is initialised with the given name,
//      initial value (init), increment value (inc) and end value (end).
//      We return a pointer to the allocated variable information.
VariableInfo* new_loop_var(
        const char* name, double init, double inc, double end)
{
    VariableInfo* var = new_var(name, init);
    var->isLoopVariable = true;
    var->start = init;
    var->increment = inc;
    var->end = end;
    return var;
}

// add_var_to_list()
//      Add the given variable (var) to our set of variables (list)
void add_var_to_list(VariableList* list, VariableInfo* var)
{
    // Make array of vars large enough, then append var to the list
    int newArraySize = list->numVars + 1;
    list->vars = (VariableInfo**)realloc(
            (void*)(list->vars), sizeof(VariableInfo*) * newArraySize);
    list->vars[list->numVars] = var;
    // Add this variable to our set of tiny expression variables also
    list->teVars = realloc(list->teVars, sizeof(te_variable) * newArraySize);
    list->teVars[list->numVars].name = var->name;
    list->teVars[list->numVars].address = &(var->value);
    list->teVars[list->numVars].type = TE_VARIABLE;
    list->teVars[list->numVars].context = NULL;
    // Increment count of number of variables
    list->numVars++;
}

// split_string()
//      Split the given non-empty string (str) into a number of fields based on
//      the separator character (splitChar). The maximum number of fields to
//      create is given by *numFields and the separators between these fields
//      will be replaced by null characters.
//      We will update *numFields with the number of fields in the string (the
//      number of separators plus one) even if we don't split at all of these
//      locations.
//      We return NULL if any of the fields is empty (zero length) otherwise
//      we allocate memory for an array of pointers to the starting character
//      of each field and return this set of pointers
char** split_string(char* str, char splitChar, int* numFields)
{
    assert(str && str[0]); // Should always be true - string given and not empty
    if (str[0] == splitChar) {
        return NULL; // Have separator character with empty string before it
    }
    char** fields = (char**)malloc(sizeof(char*) * *numFields);
    fields[0] = str; // The first field starts at the beginning of the string
    int fieldsFound = 1;
    char* cursor = str;
    while (*cursor) {
        if (*cursor == splitChar) {
            // We found the separator character. If we haven't exceeded the
            // maximum number of fields then split at this location and
            // record the starting point of the field in our return array.
            if (fieldsFound < *numFields) {
                // Make sure field following is not empty - this is an error
                if (!*(cursor + 1)) {
                    free((void*)fields);
                    return NULL;
                }
                // Replace the separator with a null character
                *cursor = '\0';
                // Add the new field to our array of fields
                fields[fieldsFound] = cursor + 1;
            }
            fieldsFound++; // We count the number of fields, whether we split
                           // here or not
        }
        cursor++;
    }
    *numFields = fieldsFound;
    return fields;
}

// free_var_list()
//      Free all memory associated with the given set of variables (list)
void free_var_list(VariableList* list)
{
    for (int i = 0; i < list->numVars; i++) {
        free(list->vars[i]->name);
        free(list->vars[i]);
    }
    free((void*)list->vars);
    free(list->teVars);
    free(list);
}

// free_param_vars()
//      Free all memory associated with command line parameters (params)
void free_param_vars(CmdLineParameters* params)
{
    free((void*)params->vars);
    free((void*)params->loopVars);
}

// trim_spaces()
//      Return a pointer to a substring of the string str that starts at the
//      first non-whitespace character with a null terminator just after the
//      last non-whitespace characters.
char* trim_spaces(char* str)
{
    assert(str && str[0]);
    while (*str && isspace(*str)) {
        str++;
    }
    // str now points to first non-whitespace (or null terminator)
    int len = strlen(str);
    if (len) { // at least one character (which must be non-whitespace)
        char* cursor = str + len; // points to null terminator
        // Iterate backwards from the end of the string while we have whitespace
        // characters
        while (isspace(*(cursor - 1))) {
            cursor--;
        }
        // cursor now points to character after last non-space character.
        // Put a null terminator in this place.
        *cursor = '\0';
    }
    return str;
}

// is_valid_variable_name()
//      Returns true if the given string (str) is a valid variable name, i.e.
//      consists only of letters and is no longer than the permitted max length.
//      Return false otherwise.
bool is_valid_variable_name(const char* str)
{
    assert(str && str[0]);
    int len = 0;
    while (str[len]) {
        if (!isalpha(str[len]) || len >= maxVarLength) {
            return false;
        }
        len++;
    }
    return true;
}

// is_valid_number()
//      Returns true if the given string (str) contains (only) a valid double
//      precision floating point number. The value of that number is placed
//      in the double pointed to by the value argument.
//      Returns false if str does not contain a valid number.
bool is_valid_number(const char* str, double* value)
{
    if (!str[0] || isspace(str[0])) {
        // String is empty or starts with a whitespace character
        return false;
    }
    char* endptr = NULL;
    *value = strtod(str, &endptr);
    if (endptr[0]) {
        // characters left in string after trying to extract a double
        return false;
    }
    // We got a valid number
    return true;
}

// usage_error()
//      Print a usage error message and exit with the appropriate exit status
void usage_error(void)
{
    fprintf(stderr, usageErrorMessage);
    exit(EXIT_USAGE_STATUS);
}

// invalid_input_error()
//      Print an error message about invalid input
void invalid_input_error(void)
{
    fprintf(stderr, invalidMessage);
}
