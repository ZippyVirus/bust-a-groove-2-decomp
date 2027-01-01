/*
 * program_start.c -- the last function before the program's entry point (Main Executable 80038268).
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra over MCP and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (unit in tools/main_exe_units/program_start.py).
 *
 * GCC puts a call of __main at the start of every main(). In C++ programs it runs the constructors of global objects; a C program
 * has none, so here it is empty. That is why Game_Main begins with a call that does nothing. Right behind it, at 80038270, is
 * PsyQ's start code, which clears the empty variables and calls Game_Main.
 */

/* 80038268  __main, Confirmed: the first function of the SDK's start object 2MBYTE.OBJ, whose bytes are here (library_ledger.csv) */
void __main(void)
{
}
