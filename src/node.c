#include "node.h"
#include <stdlib.h>

node_t *new_node(int data, node_t *next) {
  node_t *node = (node_t *)malloc(sizeof(node_t));
  node->data = data;
  node->next = next;

  return node;
}

employee_t *new_employee(int id, char *name, department_t *department) {
  employee_t *employee = (employee_t *)malloc(sizeof(employee_t));
  employee->id = id;
  employee->name = name;
  employee->department = department;

  return employee;
}

department_t *new_department(char *name, employee_t *manager) {
  department_t *department = (department_t *)malloc(sizeof(department_t));
  department->name = name;
  department->manager = manager;

  return department;
}
