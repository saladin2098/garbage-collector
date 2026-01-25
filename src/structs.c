#include "main.h"
#include "string.h"

struct Coordinate new_coordinate(int x, int y, int z) {
  return (struct Coordinate){
      .x = x,
      .y = y,
      .z = z,
  };
}

//multiply all coords by factor
struct Coordinate scale_coordinate(struct Coordinate c, int factor) {
  return (struct Coordinate){
      .x = c.x * factor,
      .y = c.y * factor,
      .z = c.z * factor,
  };
}

human_t new_human(char *name, int age, int is_alive) {
  return (human_t){
      .name = name,
      .age = age,
      .is_alive = is_alive,
  };
}

//c is a copy so caller doesnt see this
void update_coordinate_x(struct Coordinate c, int x) {
  (void)c; //silence unused warning

  c.x = x;
}

//same but return the copy
struct Coordinate update_and_return_coordinate_x(struct Coordinate c, int x) {
  c.x = x;

  return c;
}

//pointer, so the original changes
void update_coordinate_y_by_reference(struct Coordinate *c, int y) { c->y = y; }

//copy *c, change z on the copy
struct Coordinate update_coordinate_z_by_dereference(struct Coordinate *c,
                                                     int z) {
  struct Coordinate new_c = *c;
  new_c.z = z;

  return new_c;
}

//set type and line count in the header
void update_file(int filedata[200], int new_file_type, int new_num_lines) {
  filedata[1] = new_file_type;
  filedata[2] = new_num_lines;
  filedata[199] = 0;
}

//concat with strcat
void concat_strings_strcat(char *dst, char *src) { strcat(dst, src); }

//same thing by hand
void concat_strings_roots(char *dst, char *src) {
  //go to end of dst
  while (*dst != '\0') {
    dst++;
  }

  //copy src over
  while (1) {
    //copy one char
    *dst = *src;
    dst++;
    src++;

    if (*src == '\0') {
      break;
    }
  }
}
