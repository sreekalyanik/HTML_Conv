
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "s2html_event.h"

/* Parser states */

typedef enum
{
    PSTATE_IDLE,
    PSTATE_PREPROCESSOR_DIRECTIVE,
    PSTATE_HEADER_FILE,
    PSTATE_RESERVE_KEYWORD,
    PSTATE_NUMERIC_CONSTANT,
    PSTATE_STRING,
    PSTATE_SINGLE_LINE_COMMENT,
    PSTATE_MULTI_LINE_COMMENT,
    PSTATE_ASCII_CHAR
} pstate_e;

/* Global parser variables */

static pstate_e state = PSTATE_IDLE;

static pevent_t pevent_data;

static int include_expected = 0;
static int line_start = 1;
static int pending_char = EOF;
static int eof_sent = 0;


/* Reserved keywords */

static char *res_kwords_data[] =
{
    "const", "volatile", "extern", "auto", "register",
    "static", "signed", "unsigned", "short", "long",
    "double", "char", "int", "float", "struct",
    "union", "enum", "void", "typedef",
    NULL
};

static char *res_kwords_non_data[] =
{
    "goto", "return", "continue", "break",
    "if", "else", "for", "while", "do",
    "switch", "case", "default", "sizeof",
    NULL
};

/* Read next character */

static int read_char(FILE *fp)
{
    int ch;

    if (pending_char != EOF)
    {
        ch = pending_char;
        pending_char = EOF;
        return ch;
    }

    return fgetc(fp);
}

/* Push character back */

static void unread_char(int ch)
{
    pending_char = ch;
}

/* Store character in event buffer */

static void store_char(int ch)
{
    if (pevent_data.length < PEVENT_DATA_SIZE - 1)
    {
        pevent_data.data[pevent_data.length++] = ch;
    }
}

/* Finish parser event */

static pevent_t *set_parser_event(pevent_e event, int property)
{
    pevent_data.data[pevent_data.length] = '\0';

    pevent_data.type = event;
    pevent_data.property = property;

    state = PSTATE_IDLE;

    return &pevent_data;
}

/* Check reserved keyword */

static int is_reserved_keyword(char *word)
{
    int i = 0;

    while (res_kwords_data[i] != NULL)
    {
        if (strcmp(res_kwords_data[i], word) == 0)
        {
            return RES_KEYWORD_DATA;
        }

        i++;
    }

    i = 0;

    while (res_kwords_non_data[i] != NULL)
    {
        if (strcmp(res_kwords_non_data[i], word) == 0)
        {
            return RES_KEYWORD_NON_DATA;
        }

        i++;
    }

    return 0;
}

/* Update line position */

static void update_line_position(int ch)
{
    if (ch == '\n')
    {
        line_start = 1;
    }
    else if (!isspace((unsigned char)ch))
    {
        line_start = 0;
    }
}

/* Read identifier */

static pevent_t *read_identifier(FILE *fp, int first)
{
    char word[PEVENT_DATA_SIZE];
    int i = 0;
    int ch;
    int keyword;

    state = PSTATE_RESERVE_KEYWORD;

    word[i++] = first;

    while ((ch = read_char(fp)) != EOF)
    {
        if (isalnum((unsigned char)ch) || ch == '_')
        {
            if (i < PEVENT_DATA_SIZE - 1)
            {
                word[i++] = ch;
            }
        }
        else
        {
            unread_char(ch);
            break;
        }
    }

    word[i] = '\0';

    keyword = is_reserved_keyword(word);

    pevent_data.length = 0;

    for (i = 0; word[i] != '\0'; i++)
    {
        store_char(word[i]);
    }

    if (keyword)
    {
        return set_parser_event(PEVENT_RESERVE_KEYWORD, keyword);
    }

    return set_parser_event(PEVENT_REGULAR_EXP, 0);
}

/* Read numeric constant */

static pevent_t *read_number(FILE *fp, int first)
{
    int ch;

    state = PSTATE_NUMERIC_CONSTANT;

    pevent_data.length = 0;

    store_char(first);

    while ((ch = read_char(fp)) != EOF)
    {
        if (isalnum((unsigned char)ch) ||
            ch == '.' || ch == '_')
        {
            store_char(ch);
        }
        else
        {
            unread_char(ch);
            break;
        }
    }

    return set_parser_event(PEVENT_NUMERIC_CONSTANT, 0);
}

/* Read string or ASCII character */

static pevent_t *read_literal(FILE *fp, int first)
{
    int ch;
    int escaped = 0;
    pevent_e event;

    if (first == '"')
    {
        state = PSTATE_STRING;
        event = PEVENT_STRING;
    }
    else
    {
        state = PSTATE_ASCII_CHAR;
        event = PEVENT_ASCII_CHAR;
    }

    pevent_data.length = 0;

    store_char(first);

    while ((ch = read_char(fp)) != EOF)
    {
        store_char(ch);

        if (ch == '\n' && !escaped)
        {
            break;
        }

        if (ch == first && !escaped)
        {
            break;
        }

        if (ch == '\\' && !escaped)
        {
            escaped = 1;
        }
        else
        {
            escaped = 0;
        }
    }

    return set_parser_event(event, 0);
}

/* Read comments */

static pevent_t *read_comment(FILE *fp, int first)
{
    int ch;
    int next;
    pevent_e event;

    pevent_data.length = 0;

    store_char(first);

    ch = read_char(fp);

    if (ch == '/')
    {
        state = PSTATE_SINGLE_LINE_COMMENT;
        event = PEVENT_SINGLE_LINE_COMMENT;

        store_char(ch);

        while ((ch = read_char(fp)) != EOF)
        {
            store_char(ch);

            if (ch == '\n')
            {
                break;
            }
        }
    }
    else if (ch == '*')
    {
        state = PSTATE_MULTI_LINE_COMMENT;
        event = PEVENT_MULTI_LINE_COMMENT;

        store_char(ch);

        while ((ch = read_char(fp)) != EOF)
        {
            store_char(ch);

            if (ch == '*')
            {
                next = read_char(fp);

                if (next == '/')
                {
                    store_char(next);
                    break;
                }

                if (next != EOF)
                {
                    unread_char(next);
                }
            }
        }
    }
    else
    {
        if (ch != EOF)
        {
            unread_char(ch);
        }

        return set_parser_event(PEVENT_REGULAR_EXP, 0);
    }

    return set_parser_event(event, 0);
}

/* Read preprocessor directive */

static pevent_t *read_preprocessor(FILE *fp)
{
    int ch;
    int i = 0;
    char directive[PEVENT_DATA_SIZE];

    state = PSTATE_PREPROCESSOR_DIRECTIVE;

    pevent_data.length = 0;

    store_char('#');

    while ((ch = read_char(fp)) != EOF && isspace((unsigned char)ch))
    {
        if (ch == '\n')
        {
            store_char(ch);
            return set_parser_event(PEVENT_PREPROCESSOR_DIRECTIVE, 0);
        }

        store_char(ch);
    }

    while (ch != EOF &&
           (isalnum((unsigned char)ch) || ch == '_'))
    {
        if (i < PEVENT_DATA_SIZE - 1)
        {
            directive[i++] = ch;
        }

        store_char(ch);
        ch = read_char(fp);
    }

    directive[i] = '\0';

    if (ch != EOF)
    {
        unread_char(ch);
    }

    include_expected = (strcmp(directive, "include") == 0);

    return set_parser_event(PEVENT_PREPROCESSOR_DIRECTIVE, 0);
}

/* Read header file */

static pevent_t *read_header(FILE *fp, int first)
{
    int ch;
    int end;
    int property;

    state = PSTATE_HEADER_FILE;

    pevent_data.length = 0;

    store_char(first);

    if (first == '<')
    {
        end = '>';
        property = STD_HEADER_FILE;
    }
    else
    {
        end = '"';
        property = USER_HEADER_FILE;
    }

    while ((ch = read_char(fp)) != EOF)
    {
        store_char(ch);

        if (ch == end)
        {
            break;
        }

        if (ch == '\n')
        {
            break;
        }
    }

    include_expected = 0;

    return set_parser_event(PEVENT_HEADER_FILE, property);
}

/* Main parser event function */

pevent_t *get_parser_event(FILE *fp)
{
    int ch;
    int next;

    if (eof_sent)
    {
        pevent_data.length = 0;
        return set_parser_event(PEVENT_EOF, 0);
    }

    pevent_data.length = 0;
    pevent_data.property = 0;

    ch = read_char(fp);

    if (ch == EOF)
    {
        eof_sent = 1;
        return set_parser_event(PEVENT_EOF, 0);
    }

    /* Preprocessor directive */

    if (ch == '#' && line_start)
    {
        update_line_position(ch);
        return read_preprocessor(fp);
    }

    /* Header file */

    if (include_expected && (ch == '<' || ch == '"'))
    {
        update_line_position(ch);
        return read_header(fp, ch);
    }

    /* Comments */

    if (ch == '/')
    {
        next = read_char(fp);

        if (next == '/' || next == '*')
        {
            update_line_position(ch);
            update_line_position(next);
            return read_comment(fp, ch);
        }

        if (next != EOF)
        {
            unread_char(next);
        }
    }

    /* String literal */

    if (ch == '"')
    {
        update_line_position(ch);
        return read_literal(fp, ch);
    }

    /* ASCII character */

    if (ch == '\'')
    {
        update_line_position(ch);
        return read_literal(fp, ch);
    }

    /* Identifier or keyword */

    if (isalpha((unsigned char)ch) || ch == '_')
    {
        update_line_position(ch);
        return read_identifier(fp, ch);
    }

    /* Numeric constant */

    if (isdigit((unsigned char)ch))
    {
        update_line_position(ch);
        return read_number(fp, ch);
    }

    /* Regular expression / whitespace / operators */

    store_char(ch);

    update_line_position(ch);

    return set_parser_event(PEVENT_REGULAR_EXP, 0);
}
