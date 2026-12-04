
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s2html_event.h"
#include "s2html_conv.h"

/* Main function */

int main(int argc, char *argv[])
{
    FILE *sfp;
    FILE *dfp;

    pevent_t *event;

    char dest_file[256];
    char *source_file;
    char *output_file = NULL;

    int show_lines = 0;
    int i;

    /* Check command line arguments */

    if (argc < 2)
    {
        printf("\nError! Please enter source file name\n");

        printf("Usage: ./s2html [-n] <source_file> [output_file]\n");

        return 1;
    }

    /* Read command line arguments */

    source_file = argv[1];

    for (i = 2; i < argc; i++)
    {
        if (strcmp(argv[i], "-n") == 0)
        {
            show_lines = 1;
        }
        else
        {
            output_file = argv[i];
        }
    }

    /* Open source file */

    sfp = fopen(source_file, "r");

    if (sfp == NULL)
    {
        printf("Error! File %s could not be opened\n",
               source_file);

        return 2;
    }

    /* Prepare destination filename */

    if (output_file != NULL)
    {
        if (strlen(output_file) >= 5 &&
            strcmp(output_file + strlen(output_file) - 5,
                   ".html") == 0)
        {
            snprintf(dest_file, sizeof(dest_file),
                     "%s", output_file);
        }
        else
        {
            snprintf(dest_file, sizeof(dest_file),
                     "%s.html", output_file);
        }
    }
    else
    {
        snprintf(dest_file, sizeof(dest_file),
                 "%s.html", source_file);
    }

    /* Open destination file */

    dfp = fopen(dest_file, "w");

    if (dfp == NULL)
    {
        printf("Error! Could not create output file %s\n",
               dest_file);

        fclose(sfp);

        return 3;
    }

    /* Enable line numbers if requested */

    enable_line_numbers(show_lines);

    /* Write HTML beginning tags */

    html_begin(dfp, HTML_OPEN);

    /* Parse source file and generate HTML */

    do
    {
        event = get_parser_event(sfp);

        source_to_html(dfp, event);

    } while (event->type != PEVENT_EOF);

    /* Write HTML ending tags */

    html_end(dfp, HTML_CLOSE);

    /* Close files */

    fclose(sfp);
    fclose(dfp);

    printf("\nOutput file %s generated successfully\n",
           dest_file);

    return 0;
}
