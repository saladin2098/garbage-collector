#include "my_strings.h"
#include <string.h>

//append src to dest only as much as fits in the 64 byte buffer.
//returns 0 if everything fit, 1 if truncated or input is null
int smart_append(TextBuffer *dest, const char *src) {
  if (dest == NULL || src == NULL) {
    return 1;
  }

  const int MAX_BUFFER_SIZE = 64;
  int src_length = strlen(src);
  int remaining_space = sizeof(dest->buffer) - dest->length - 1;

  if (src_length > remaining_space) {
    strncat(dest->buffer, src, remaining_space);
    dest->length = MAX_BUFFER_SIZE - 1;
    return 1;
  }

  strcat(dest->buffer, src);
  dest->length += src_length;
  return 0;
}
