#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <tokens.h>
#include <main.h>

FILE *targetfile, *objfile;

int main(int argc, char const *argv[])
{
	if (argc < 2) {
		fprintf(stderr, "usage: %s input_file [output_file]\n", argv[0]);
		return EXIT_FAILURE;
	}

	char const *inputfname = argv[1];
	char const *outputfname = argc > 2 ? argv[2] : "a.out";

	targetfile = fopen(inputfname, "r");
	if (! targetfile) {
		fprintf(stderr, "%s: could not open input file '%s'.\n", argv[0], inputfname);
		return EXIT_FAILURE;
	}

	// generated code goes to a temporary file first: if the compilation ends
	// up with any syntax/semantic errors, outputfname is never created,
	// opened or truncated -- a pre-existing file at that path is left alone.
	objfile = tmpfile();
	if (! objfile) {
		fprintf(stderr, "%s: could not create a temporary file for code generation.\n", argv[0]);
		fclose(targetfile);
		return EXIT_FAILURE;
	}

	lookahead = gettoken(targetfile);

	program();

	fclose(targetfile);

	if (syn_errors + sem_errors > 0) {
		fprintf(stderr, "%s: compilation failed: %d syntax error(s), %d semantic error(s).\n",
				argv[0], syn_errors, sem_errors);
		fclose(objfile); // discards the temporary file
		return EXIT_FAILURE;
	}

	FILE *out = fopen(outputfname, "w");
	if (! out) {
		fprintf(stderr, "%s: could not open output file '%s'.\n", argv[0], outputfname);
		fclose(objfile);
		return EXIT_FAILURE;
	}

	rewind(objfile);
	char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof buf, objfile)) > 0) {
		fwrite(buf, 1, n, out);
	}
	fclose(objfile);

	if (fclose(out) != 0) {
		fprintf(stderr, "%s: error writing output file '%s'.\n", argv[0], outputfname);
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
