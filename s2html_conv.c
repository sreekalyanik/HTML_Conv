
#include <stdio.h>
#include "s2html_event.h"
#include "s2html_conv.h"

static int line_numbers = 0;
static int line_count = 1;
static int beginning_of_line = 1;

/* Write HTML text and insert line numbers */
static void write_html_text(FILE *fp, const char *text)
{
    int i = 0;

    while (text[i] != '\0')
    {
        if (beginning_of_line && line_numbers)
        {
            fprintf(fp, "<span class=\"line-number\">%4d</span> ",
                    line_count);
            beginning_of_line = 0;
        }

        if (text[i] == '<')
            fputs("&lt;", fp);
        else if (text[i] == '>')
            fputs("&gt;", fp);
        else if (text[i] == '&')
            fputs("&amp;", fp);
        else
            fputc(text[i], fp);

        if (text[i] == '\n')
        {
            line_count++;
            beginning_of_line = 1;
        }

        i++;
    }
}

/* Enable or disable line numbers */
void enable_line_numbers(int enable)
{
    line_numbers = enable;
    line_count = 1;
    beginning_of_line = 1;
}

/* HTML opening tags */
void html_begin(FILE *dest_fp, int type)
{
    fprintf(dest_fp, "<!DOCTYPE html>\n");
    fprintf(dest_fp, "<html lang=\"en-US\">\n");
    fprintf(dest_fp, "<head>\n");
    fprintf(dest_fp, "<title>source2html</title>\n");
    fprintf(dest_fp, "<meta charset=\"UTF-8\">\n");
    fprintf(dest_fp, "<link rel=\"stylesheet\" href=\"styles.css\">\n");
    fprintf(dest_fp, "</head>\n");
    fprintf(dest_fp, "<body>\n");
    fprintf(dest_fp, "<pre>\n");
}

/* HTML closing tags */
void html_end(FILE *dest_fp, int type)
{
    fprintf(dest_fp, "</pre>\n");
    fprintf(dest_fp, "</body>\n");
    fprintf(dest_fp, "</html>\n");
}

/* Convert parser events into HTML */
void source_to_html(FILE *fp, pevent_t *event)
{
    switch (event->type)
    {
        case PEVENT_PREPROCESSOR_DIRECTIVE:
            fprintf(fp, "<span class=\"preprocess_dir\">");
            write_html_text(fp, event->data);
            fprintf(fp, "</span>");
            break;

        case PEVENT_MULTI_LINE_COMMENT:
        case PEVENT_SINGLE_LINE_COMMENT:
            fprintf(fp, "<span class=\"comment\">");
            write_html_text(fp, event->data);
            fprintf(fp, "</span>");
            break;

        case PEVENT_STRING:
            fprintf(fp, "<span class=\"string\">");
            write_html_text(fp, event->data);
            fprintf(fp, "</span>");
            break;

        case PEVENT_HEADER_FILE:
            fprintf(fp, "<span class=\"header_file\">");

            if (event->property != USER_HEADER_FILE)
                fputs("&lt;", fp);

            write_html_text(fp, event->data);

            if (event->property != USER_HEADER_FILE)
                fputs("&gt;", fp);

            fprintf(fp, "</span>");
            break;

        case PEVENT_REGULAR_EXP:
        case PEVENT_EOF:
            write_html_text(fp, event->data);
            break;

        case PEVENT_NUMERIC_CONSTANT:
            fprintf(fp, "<span class=\"numeric_constant\">");
            write_html_text(fp, event->data);
            fprintf(fp, "</span>");
            break;

        case PEVENT_RESERVE_KEYWORD:
            if (event->property == RES_KEYWORD_DATA)
                fprintf(fp, "<span class=\"reserved_key1\">");
            else
                fprintf(fp, "<span class=\"reserved_key2\">");

            write_html_text(fp, event->data);
            fprintf(fp, "</span>");
            break;

        case PEVENT_ASCII_CHAR:
            fprintf(fp, "<span class=\"ascii_char\">");
            write_html_text(fp, event->data);
            fprintf(fp, "</span>");
            break;

        default:
            printf("Unknown event\n");
            break;
    }
}
