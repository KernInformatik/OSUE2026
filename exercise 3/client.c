/**
 * @file client.c
 * @author CS
 * @brief Client
 * @version 0.1
 * @date 2026-12-23
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "common.h"
#include <bits/getopt_core.h>
#include <err.h>
#include <limits.h>
#include <linux/limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void usage(void)
{
    fprintf(stderr, "client [-p PORT] [ -o FILE | -d DIR ] URL\n");
}

typedef struct arguments
{

    uint port;
    char *dir_ask;
    char *file;
    char *url;
} args;

typedef struct url
{
    char *url;
    uint port;
    char *directory;
    char *file;
} url;

char *p_out = NULL;
FILE *file;

uint stringToUint(char *s)
{
    errno = 0;
    if (s == NULL)
    {
        usage();
        error_exit("Input was NULL");
    }
    char *endptr;
    long rv = strtol(s, &endptr, 10);

    if (errno != 0 || *endptr != '\0' || endptr == s || rv <= 0 || rv >= UINT_MAX || rv > 65535)
    {
        usage();
        error_exit("Invalid input ");
    }

    return (uint)rv;
}

/**
 * @brief Checks whether a string contains "http://".
 *
 * The match is case-sensitive and can be at any position in @p s, not only at
 * the start. The rest of the URL is not validated.
 *
 * @param[in] s Null-terminated string to check.
 *
 * @return true if @p s contains "http://", false otherwise.
 *
 * @note If @p s is NULL, prints the usage and an error message to stderr and
 *       calls error_exit().
 */
bool checkURL(char *s)
{
    if (s == NULL)
    {

        usage();
        fprintf(stderr, "string is null, checkURL!");
        error_exit("");
    }

    char *check = "http://";

    char *pos = strstr(s, check);

    if (pos)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/**
 * @brief Splits an HTTP URL into host, directory and file.
 *
 * Skips the first 7 characters of @p s (the "http://" prefix) and splits the
 * rest at the first delimiter out of ";/? @=&":
 * - No delimiter: url is the whole remainder, directory and file are "".
 * - Only a trailing "/": directory is "", file is "index.html".
 * - Otherwise: directory runs from the delimiter up to and including the
 *   last '/', file is everything after it (including any query string).
 *
 * The parsed parts are printed to stderr, except in the trailing "/" case.
 *
 * @param[in]  s    Null-terminated URL to parse, validated with checkURL().
 * @param[out] data Struct that receives url, directory and file. The port
 *                  field is only read for the output, never set.
 *
 * @return 0 on success, -1 if @p s is NULL, checkURL() rejects it, or
 *         memory allocation fails.
 *
 * @pre @p data is not NULL and data->port is initialized.
 * @pre If a delimiter follows the host, the rest of the URL from that
 *      delimiter on contains at least one '/'.
 *
 * @note Depending on the case, the fields are heap-allocated (strndup),
 *       point into @p s, or point to string literals:
 *       - url: heap if a delimiter was found, otherwise points into @p s.
 *       - directory: heap if a path was parsed, otherwise a literal.
 *       - file: never heap, points into @p s or to a literal.
 *       The caller must free only the heap-allocated fields, and @p s must
 *       stay valid as long as @p data is used.
 */
int extractURL(char *s, url *data)
{
    if (s == NULL)
    {
        usage();
        fprintf(stderr, "Invalid input, error in extractURL");
        return -1;
    }

    if (checkURL(s))
    {
        char *tmp = s + 7;
        char *accept = ";/? @=& ";
        char *end = strpbrk(tmp, accept);
        if (end != NULL)
        {
            if (end[0] == '/' && strlen(end) == 1)
            {
                if ((data->url = strndup(tmp, strlen(tmp) - strlen(end))) == NULL)
                {
                    usage();
                    fprintf(stderr, "last path couldnt be found, correct url?\n");
                    return -1;
                }
                data->directory = "";
                data->file = "index.html";
                return 0;
            }

            printf("End:%s\n", end);

            if ((data->url = strndup(tmp, strlen(tmp) - strlen(end))) == NULL)
            {
                usage();
                fprintf(stderr, "last path couldnt be found, correct url?\n");
                return -1;
            }

            if ((data->directory = strndup(end, strrchr(end, '/') + 1 - end)) == NULL)
            {
                usage();
                fprintf(stderr, "last path couldnt be found, correct url?\n");
                return -1;
            }
            fprintf(stderr, "dd:%s\n", data->directory);

            if ((data->file = strrchr(end, '/')) == NULL)
            {
                usage();
                fprintf(stderr, "last path couldnt be found, correct url?\n");
                return -1;
            }
            data->file++;

            fprintf(stderr, "\nFILE:%s\nDIR:%s\nPORT:%d\nURL:%s\n", data->file, data->directory, data->port, data->url);

            return 0;
        }
        else if (end == NULL)
        {
            data->url = tmp;
            data->file = "";
            data->directory = "";
            fprintf(stderr, "\nFILE:%s\nDIR:%s\nPORT:%d\nURL:%s\n", data->file, data->directory, data->port, data->url);
            return 0;
        }
    }
    else
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Parses the command line options and the URL argument.
 *
 * Expected form: [-p PORT] [-o FILE | -d DIR] URL
 * - -p PORT: port, stored in data->port (default 80).
 * - -o FILE: output file name, stored in the global p_out. The file is not
 *            opened here.
 * - -d DIR:  output directory, stored in arguments->dir_ask. If the URL
 *            yields a non-empty file name, DIR/<file name> is opened for
 *            writing (truncated if it exists) and stored in the global file.
 *            DIR itself is not created.
 *
 * The URL is split into its parts by extractURL(). The result is printed to
 * stderr.
 *
 * @param[in]  argc      Argument count from main().
 * @param[in]  argv      Argument vector from main().
 * @param[out] arguments Receives dir_ask if -d is given. Its port field is
 *                       set to 80 only if -p is not given, otherwise it is
 *                       left unchanged.
 * @param[out] data      Receives port, url, directory and file.
 *
 * @pre @p arguments and @p data are not NULL.
 * @pre The combined path of DIR and file name fits into PATH_MAX bytes,
 *      including the null terminator.
 *
 * @note Calls error_exit() on an unknown option, a missing option argument,
 *       a repeated option, -o combined with -d, a missing or invalid URL,
 *       more than one positional argument, or if the output file cannot be
 *       opened.
 * @note Modifies the globals p_out (reset to NULL at the start) and file, as
 *       well as the getopt() state (optind, optarg).
 * @note p_out and arguments->dir_ask point into @p argv and must not be
 *       freed. For ownership of the @p data fields, see extractURL().
 * @note If opened, the stream in file must be closed by the caller.
 */
void parseArguments(int argc, char **argv, args *arguments, url *data)
{
    bool port_specified = false, file_specified = false, dir_specified = false;
    int option;
    p_out = NULL;
    data->port = 80;
    while ((option = getopt(argc, argv, ":p:o:d:")) != -1)
    {
        switch (option)
        {
        case 'p':

            if (port_specified)
            {
                usage();
                error_exit("you already specified the port");
            }
            port_specified = true;
            if (optarg != NULL)
            {
                data->port = stringToUint(optarg);
            }
            break;

        case 'o':
            if (file_specified)
            {
                usage();
                error_exit("you already specified the output");
            }
            file_specified = true;
            if (optarg != NULL)
            {
                p_out = optarg;
            }
            break;

        case 'd':
            if (dir_specified)
            {
                usage();
                error_exit("you already specified the output");
            }
            dir_specified = true;

            if (optarg != NULL)
            {
                arguments->dir_ask = optarg;
            }

            break;
        case '?':
            error_exit("Invalid input!");
            break;
        case ':':
            error_exit("Invalid input!");
            break;
        default:
            error_exit("Invalid input!");
            break;
        }
    }
    if ((argc - optind) > 1)
    {
        usage();
        error_exit("Invlid number of input");
    }
    if (argc < optind)
    {
        usage();
        error_exit("Invlid number of input");
    }

    if (!port_specified)
    {
        arguments->port = 80;
    }

    if (file_specified && dir_specified)
    {
        usage();
        error_exit("See usage");
    }

    if (extractURL(argv[optind], data) != 0)
    {
        usage();
        fprintf(stderr, "Invlaid URL please specify a valid URL!\n");
        error_exit("invalid URL");
    }

    // If dir specified, then create a file according to after the / if only slash then index.html
    if (dir_specified)
    {
        char pathfile[PATH_MAX];
        if (strcmp(data->file, "") > 0)
        {
            sprintf(pathfile, "%s/%s", arguments->dir_ask, data->file);
            file = fopen(pathfile, "w");

            if (file == NULL)
            {
                fprintf(stderr, "Error opening file!\n");
                error_exit("");
            }
        }
    }

    fprintf(stderr, "\nFILE:%s\nDIR:%s\nPORT:%d\nURL:%s\n", data->file, data->directory, data->port, data->url);
}

int main(int argc, char **argv)
{
    errno = 0;
    if (argc < 2)
    {
        usage();
        fprintf(stderr, "Invalid number of args\n");
        exit(EXIT_FAILURE);
    }

    args arg = {0};
    url data = {0};
    parseArguments(argc, argv, &arg, &data);

    exit(EXIT_SUCCESS);
}