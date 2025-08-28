# CSSE2310/CSSE7231 Assignment 2

## Project Overview

This project is the second assignment for the University of Queensland's CSSE2310/CSSE7231 course, Semester 2, 2025. The goal is to help students become familiar with C programming and using debuggers (such as gdb) to analyze and debug running programs. Through this assignment, you will develop essential debugging skills for future coursework and real-world development.

## Assignment Objective

You will receive an executable program called "bomb". Your task is to "defuse" each of the 10 phases by entering the correct defusing phrase (string) for each phase. Entering an incorrect string will cause the bomb to "explode" and affect your score.

## Main Tasks

- Analyze the bomb program and the provided source code to determine the correct defusing string for each phase.
- Use a debugger (recommended: 2310gdb) to set breakpoints, inspect variables, and analyze the logic for each phase.
- Each phase can only be defused once. The more explosions, the lower your score.
- Each student receives a unique bomb file and defusing strings.

## File Description

- `bomb`: The main executable, only runs on moss.labs.eait.uq.edu.au.
- Some `.c` and `.h` source files: Provided to help analyze the bomb's logic.
- `A2 spec.txt`: Detailed assignment specification.
- Other supporting files.

## How to Run

1. Log in to moss.labs.eait.uq.edu.au.
2. Use the `getbomb` command to obtain the bomb files and source code.
3. Enter the `csse2310a2` directory and run:
   ```bash
   ./bomb
   ```
4. Follow the prompts to enter the phase number and the defusing string.
5. It is recommended to use 2310gdb to debug the bomb and analyze each phase's logic.

## Notes

- Every run and defusing attempt is recorded by the system; no manual submission is required.
- The more explosions, the lower your score. Each phase is worth 5 marks; defusing on the first attempt gives full marks.
- Do not tamper with the bomb program or share defusing methods with others; this is considered academic misconduct.
- You may attempt demo1 and demo2 phases as many times as you like without affecting your score.

## Scoring Rules

- Each phase is worth 5 marks; more explosions mean lower marks.
- See `A2 spec.txt` for the detailed scoring formula.

## References & Help

- Course website: https://eecs.uq.edu.au/current-students/guidelines-and-policies-students/student-conduct
- If you encounter difficulties, contact course tutors or lecturers promptly.

## Acknowledgements

Thanks to the School of Electrical Engineering and Computer Science, University of Queensland, for providing the course and support.

---

For more details or debugging tips, refer to `A2 spec.txt` or contact the course team.
