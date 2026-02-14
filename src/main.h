//pragma once so this isnt included twice

#pragma once

struct Coordinate {
  int x;
  int y;
  int z;
};

typedef struct Human {
  char *name;
  int age;
  int is_alive;
} human_t;

//bad field order, compiler adds lots of padding
typedef struct {
  char a;
  double b;
  char c;
  char d;
  long e;
  char f;
} poorly_aligned_t;

//biggest fields first, less padding
typedef struct {
  double b;
  long e;
  char a;
  char c;
  char d;
  char f;
} better_aligned_t;

char *get_language();

struct Coordinate new_coordinate(int x, int y, int z);

struct Coordinate scale_coordinate(struct Coordinate c, int scale);

human_t new_human(char *name, int age, int is_alive);

void update_coordinate_x(struct Coordinate c, int x);

struct Coordinate update_and_return_coordinate_x(struct Coordinate c, int x);

void update_coordinate_y_by_reference(struct Coordinate *c, int y);

struct Coordinate update_coordinate_z_by_dereference(struct Coordinate *c,
                                                     int z);

//filedata[1] is file type, [2] is line count, [199] stays 0
void update_file(int filedata[200], int new_file_type, int new_num_lines);

void concat_strings_strcat(char *dst, char *src);

void concat_strings_roots(char *dst, char *src);
