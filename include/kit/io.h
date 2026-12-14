#ifndef KIT_IO_H
#define KIT_IO_H

#ifdef __cplusplus
extern "C" {
#endif

// Returns the next line read from fd, '\n' included (the last line of a file
// without a final newline has none). The caller frees it. Returns NULL at EOF
// or on error: set errno = 0 before the call to tell them apart. Bytes are
// copied as-is, including '\0', so a line holding '\0' looks shorter to
// strlen. Not thread-safe. Unread bytes are kept per fd: on an fd that wasn't
// read to EOF, call kit_get_next_line_reset(fd) before close(fd).
char *kit_get_next_line(int fd);
// Drops the bytes saved for fd (for every fd if fd < 0); the next
// kit_get_next_line(fd) continues where read() stopped. No-op for an fd
// with nothing saved.
void kit_get_next_line_reset(int fd);

#ifdef __cplusplus
}
#endif

#endif
