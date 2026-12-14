#ifndef KIT_IO_H
#define KIT_IO_H

#ifdef __cplusplus
extern "C" {
#endif

// Returns the next line read from fd, '\n' included (the last line of a file
// without a final newline has none). The caller frees it. Returns NULL at EOF
// or on error: set errno = 0 before the call to tell them apart. Bytes are
// copied as-is, including '\0', so a line holding '\0' looks shorter to
// strlen. Not thread-safe.
char *kit_get_next_line(int fd);

#ifdef __cplusplus
}
#endif

#endif
