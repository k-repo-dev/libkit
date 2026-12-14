target_sources(kit PRIVATE
    # ascii
    ascii/kit_isalpha.c
    ascii/kit_isdigit.c
    ascii/kit_isalnum.c
    ascii/kit_isascii.c
    ascii/kit_isprint.c
    ascii/kit_toupper.c
    ascii/kit_tolower.c
    ascii/kit_ctype_table.c

    #io
    io/kit_get_next_line.c
    io/kit_get_next_line_reset.c
    io/kit_gnl_internal.c

    #list
    list/kit_lstnew.c
    list/kit_lstadd_front.c
    list/kit_lstsize.c
    list/kit_lstlast.c
    list/kit_lstadd_back.c
    list/kit_lstdelone.c
    list/kit_lstclear.c
    list/kit_lstiter.c
    list/kit_lstmap.c

    #memory
    memory/kit_memset.c
    memory/kit_memcpy.c
    memory/kit_memmove.c
    memory/kit_memchr.c
    memory/kit_memcmp.c
    memory/kit_calloc.c

    #print
    print/kit_putchar_fd.c
    print/kit_putstr_fd.c
    print/kit_putendl_fd.c
    print/kit_putnbr_fd.c
    print/kit_vdprintf.c
    print/kit_dprintf.c
    print/kit_printf.c
    print/kit_pf_write.c
    print/kit_pf_parse.c
    print/kit_pf_convert.c
    print/kit_pf_number.c

    #string
    string/kit_strlen.c
    string/kit_strlcpy.c
    string/kit_strlcat.c
    string/kit_strchr.c
    string/kit_strrchr.c
    string/kit_strncmp.c
    string/kit_strnstr.c
    string/kit_atoi.c
    string/kit_strdup.c
    string/kit_substr.c
    string/kit_strjoin.c
    string/kit_strtrim.c
    string/kit_split.c
    string/kit_itoa.c
    string/kit_strmapi.c
    string/kit_striteri.c
    string/kit_strnlen.c
)
