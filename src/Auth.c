#include "Auth.h"
#include "Database.h"
#include <stdlib.h>
#include <string.h>

static UserRole curRole = ROLE_NONE;

void setRole(UserRole role) { curRole = role; }
UserRole getRole(void) { return curRole; }
int isAuthed(void) { return curRole == ROLE_STAFF || curRole == ROLE_ADMIN; }

void encodePass(const char *plain, char out[PASS_LEN]) {
  int len = (int)strlen(plain);
  for (int i = 0; i < PASS_LEN; i++) {
    unsigned char ch = (i < len) ? (unsigned char)plain[i] : (unsigned char)(i + len + 1);
    out[i] = (char)(ch ^ (i + 73));
  }
}

UserRole authUser(const char *user, const char *pass, char *nameOut) {
  // Accounts base statics mga pre
  if (strcmp(user, "superstaff") == 0 && strcmp(pass, "iamthesuperstaff123") == 0) {
    strcpy(nameOut, "Super Staff");
    return ROLE_ADMIN;
  }
  if (strcmp(user, "staff") == 0 && strcmp(pass, "letmein") == 0) {
    strcpy(nameOut, "Default Staff");
    return ROLE_STAFF;
  }

  Staff *list = NULL;
  int count = 0;
  char enc[PASS_LEN];
  encodePass(pass, enc);
  loadStaff(&list, &count);
  UserRole found = ROLE_NONE;
  for (int i = 0; i < count; i++)
    if (strcmp(user, list[i].user) == 0 && memcmp(enc, list[i].pass, PASS_LEN) == 0) {
      strcpy(nameOut, list[i].name);
      found = list[i].role;
      break;
    }
  free(list);
  return found;
}

int addStaff(const char *name, const char *user, const char *pass) {
  if (curRole != ROLE_ADMIN || !name[0] || !user[0] || !pass[0])
    return 0;
  if (strlen(name) >= 30 || strlen(user) >= 15)
    return 0;
  if (strcmp(user, "superstaff") == 0 || strcmp(user, "staff") == 0)
    return 0;

  Staff *list = NULL;
  int count = 0;
  loadStaff(&list, &count);
  for (int i = 0; i < count; i++)
    if (strcmp(list[i].user, user) == 0) {
      free(list);
      return 0;
    }

  Staff *next = realloc(list, (size_t)(count + 1) * sizeof(Staff));
  if (!next) {
    free(list);
    return 0;
  }

  list = next;
  list[count].role = ROLE_STAFF;
  strcpy(list[count].name, name);
  strcpy(list[count].user, user);
  encodePass(pass, list[count].pass);

  int res = saveStaff(list, count + 1);
  free(list);
  return res;
}

int delStaff(int idx) {
  if (curRole != ROLE_ADMIN)
    return 0;
  Staff *list = NULL;
  int count = 0;
  loadStaff(&list, &count);
  if (idx < 0 || idx >= count) {
    free(list);
    return 0;
  }
  for (int i = idx; i < count - 1; i++)
    list[i] = list[i + 1];
  int res = saveStaff(list, count - 1);
  free(list);
  return res;
}